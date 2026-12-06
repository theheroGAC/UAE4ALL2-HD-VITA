#include "vita_updater.h"
#include "uae_gui_vita.h"

#include <psp2/ctrl.h>
#include <psp2/io/fcntl.h>
#include <psp2/io/stat.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/net/net.h>
#include <psp2/net/netctl.h>
#include <psp2/sysmodule.h>

#include <curl/curl.h>
#include <openssl/crypto.h>

#include <ctype.h>
#include <malloc.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define UPDATER_GITHUB_API "https://api.github.com/repos/theheroGAC/UAE4ALL2-HD-VITA/releases/latest"
#define UPDATER_SEEN_PATH "ux0:/data/uae4all/update_seen.txt"
#define UPDATER_CACERT_PATH "app0:/data/cacert.pem"
#define UPDATER_USER_AGENT "UAE4ALL2-HD-VITA/" UAE4ALL_VITA_VERSION

typedef struct {
	char *data;
	size_t size;
	size_t cap;
} UpdMemBuf;

typedef struct {
	SceUID fd;
	curl_off_t total;
	curl_off_t written;
	int cancelled;
	int write_error;
	unsigned int last_tick_ms;
} UpdDlState;

static pthread_mutex_t s_net_mutex = PTHREAD_MUTEX_INITIALIZER;
static int s_net_ready = 0;
static void *s_net_pool = NULL;

static pthread_mutex_t s_upd_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t *s_ssl_locks = NULL;
static int s_ssl_lock_count = 0;
static int s_curl_ready = 0;

static int s_boot_started = 0;
static int s_boot_notified = 0;
static int s_upd_status = VITA_UPD_IDLE;
static int s_has_update = 0;
static char s_latest_ver[32] = "";
static char s_tag_name[64] = "";
static char s_release_notes[4096] = "";
static char s_download_url[512] = "";
static char s_last_error[256] = "";

static void ssl_lock_callback(int mode, int type, const char *file, int line)
{
	(void)file;
	(void)line;
	if (!s_ssl_locks || type < 0 || type >= s_ssl_lock_count)
		return;
	if (mode & CRYPTO_LOCK)
		pthread_mutex_lock(&s_ssl_locks[type]);
	else
		pthread_mutex_unlock(&s_ssl_locks[type]);
}

static void ssl_threadid_callback(CRYPTO_THREADID *tid)
{
	CRYPTO_THREADID_set_numeric(tid, (unsigned long)sceKernelGetThreadId());
}

static void updater_crypto_init(void)
{
	pthread_mutex_lock(&s_net_mutex);
	if (!s_ssl_locks) {
		int count = CRYPTO_num_locks();
		if (count > 0) {
			s_ssl_locks = (pthread_mutex_t *)calloc((size_t)count, sizeof(pthread_mutex_t));
			if (s_ssl_locks) {
				for (int i = 0; i < count; i++)
					pthread_mutex_init(&s_ssl_locks[i], NULL);
				s_ssl_lock_count = count;
				CRYPTO_THREADID_set_callback(ssl_threadid_callback);
				CRYPTO_set_locking_callback(ssl_lock_callback);
			}
		}
	}
	if (!s_curl_ready) {
		curl_global_init(CURL_GLOBAL_DEFAULT);
		s_curl_ready = 1;
	}
	pthread_mutex_unlock(&s_net_mutex);
}

int vita_net_ensure_init(void)
{
	pthread_mutex_lock(&s_net_mutex);
	if (s_net_ready) {
		pthread_mutex_unlock(&s_net_mutex);
		return 0;
	}

	sceSysmoduleLoadModule(SCE_SYSMODULE_NET);
	sceSysmoduleLoadModule(SCE_SYSMODULE_HTTP);
	sceSysmoduleLoadModule(SCE_SYSMODULE_SSL);

	if (!s_net_pool) {
		s_net_pool = memalign(64, 0x100000);
		if (!s_net_pool)
			s_net_pool = malloc(0x100000);
	}
	if (!s_net_pool) {
		pthread_mutex_unlock(&s_net_mutex);
		return -1;
	}

	SceNetInitParam param;
	memset(&param, 0, sizeof(param));
	param.memory = s_net_pool;
	param.size = 0x100000;
	param.flags = 0;

	int nr = sceNetInit(&param);
	if (nr < 0) {
		int probe = 0;
		if (sceNetCtlInetGetState(&probe) < 0) {
			sceNetCtlInit();
			if (sceNetCtlInetGetState(&probe) < 0) {
				pthread_mutex_unlock(&s_net_mutex);
				return -1;
			}
		}
		s_net_ready = 1;
		pthread_mutex_unlock(&s_net_mutex);
		return 0;
	}

	int cr = sceNetCtlInit();
	if (cr < 0) {
		int probe = 0;
		if (sceNetCtlInetGetState(&probe) < 0) {
			pthread_mutex_unlock(&s_net_mutex);
			return -1;
		}
	}

	s_net_ready = 1;
	pthread_mutex_unlock(&s_net_mutex);
	return 0;
}

int vita_net_is_connected(void)
{
	if (vita_net_ensure_init() < 0)
		return 0;
	int state = 0;
	if (sceNetCtlInetGetState(&state) < 0)
		return 0;
	return state == SCE_NETCTL_STATE_CONNECTED;
}

static size_t mem_write_cb(void *ptr, size_t size, size_t nmemb, void *userdata)
{
	size_t n = size * nmemb;
	UpdMemBuf *mb = (UpdMemBuf *)userdata;
	if (!mb || n == 0)
		return n;
	if (mb->size + n + 1 > mb->cap) {
		size_t ncap = mb->cap ? mb->cap * 2 : 16384;
		while (ncap < mb->size + n + 1)
			ncap *= 2;
		if (ncap > 512 * 1024)
			return 0;
		char *nd = (char *)realloc(mb->data, ncap);
		if (!nd)
			return 0;
		mb->data = nd;
		mb->cap = ncap;
	}
	memcpy(mb->data + mb->size, ptr, n);
	mb->size += n;
	mb->data[mb->size] = '\0';
	return n;
}

static size_t file_write_cb(void *ptr, size_t size, size_t nmemb, void *userdata)
{
	size_t n = size * nmemb;
	UpdDlState *st = (UpdDlState *)userdata;
	if (!st || st->fd < 0)
		return 0;
	if (n == 0)
		return 0;
	int w = sceIoWrite(st->fd, ptr, (SceSize)n);
	if (w < 0 || (size_t)w != n) {
		st->write_error = 1;
		return 0;
	}
	st->written += (curl_off_t)w;
	return (size_t)w;
}

static int dl_progress_cb(void *userdata, curl_off_t dltotal, curl_off_t dlnow, curl_off_t ultotal, curl_off_t ulnow)
{
	(void)ultotal;
	(void)ulnow;
	UpdDlState *st = (UpdDlState *)userdata;
	if (!st)
		return 0;

	st->total = dltotal;
	unsigned int now_ms = sceKernelGetProcessTimeLow() / 1000U;
	if (now_ms - st->last_tick_ms >= 50U || dlnow == dltotal) {
		st->last_tick_ms = now_ms;
		sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);

		float pct = 0.0f;
		char sub[128];
		if (dltotal > 0) {
			pct = (float)dlnow / (float)dltotal;
			if (pct > 1.0f)
				pct = 1.0f;
			snprintf(sub, sizeof(sub), "%.2f / %.2f MB  (Press O to Cancel)",
				(double)dlnow / (1024.0 * 1024.0),
				(double)dltotal / (1024.0 * 1024.0));
		} else {
			snprintf(sub, sizeof(sub), "%.2f MB downloaded  (Press O to Cancel)",
				(double)dlnow / (1024.0 * 1024.0));
		}
		vita_gui_draw_progress("Downloading v" UAE4ALL_VITA_VERSION " Update", sub, pct, s_latest_ver[0] ? s_latest_ver : "uae4all2hd.vpk");

		SceCtrlData pad;
		memset(&pad, 0, sizeof(pad));
		if (sceCtrlPeekBufferPositive(0, &pad, 1) >= 0) {
			if (pad.buttons & SCE_CTRL_CIRCLE) {
				st->cancelled = 1;
				return 1;
			}
		}
	}
	return 0;
}

static void configure_curl_tls(CURL *curl)
{
	SceIoStat st;
	if (sceIoGetstat(UPDATER_CACERT_PATH, &st) >= 0 && st.st_size > 1024) {
		curl_easy_setopt(curl, CURLOPT_CAINFO, UPDATER_CACERT_PATH);
		curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
		curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
	} else {
		curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 0L);
		curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 0L);
	}
	curl_easy_setopt(curl, CURLOPT_USERAGENT, UPDATER_USER_AGENT);
	curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
	curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 8L);
	curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
#ifdef CURLOPT_PROTOCOLS_STR
	curl_easy_setopt(curl, CURLOPT_PROTOCOLS_STR, "https,http");
	curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS_STR, "https,http");
#elif defined(CURLOPT_PROTOCOLS)
	curl_easy_setopt(curl, CURLOPT_PROTOCOLS, CURLPROTO_HTTPS | CURLPROTO_HTTP);
	curl_easy_setopt(curl, CURLOPT_REDIR_PROTOCOLS, CURLPROTO_HTTPS | CURLPROTO_HTTP);
#endif
}

typedef struct {
	int parts[6];
	int nparts;
	int is_pre;
	char pre[32];
} ParsedVer;

static void ver_parse(const char *str, ParsedVer *out)
{
	memset(out, 0, sizeof(*out));
	if (!str)
		return;
	const char *p = str;
	while (*p && !isdigit((unsigned char)*p))
		p++;
	while (*p && out->nparts < 6) {
		if (!isdigit((unsigned char)*p))
			break;
		char *endp = NULL;
		long v = strtol(p, &endp, 10);
		out->parts[out->nparts++] = (int)(v >= 0 ? v : 0);
		p = endp;
		if (*p == '.')
			p++;
		else
			break;
	}
	if (*p == '-' && *(p + 1) != '\0') {
		out->is_pre = 1;
		p++;
		int k = 0;
		while (*p && *p != '+' && !isspace((unsigned char)*p) && k < (int)sizeof(out->pre) - 1)
			out->pre[k++] = *p++;
		out->pre[k] = '\0';
	}
}

static int ver_compare(const char *a_str, const char *b_str)
{
	ParsedVer a, b;
	ver_parse(a_str, &a);
	ver_parse(b_str, &b);
	int maxp = a.nparts > b.nparts ? a.nparts : b.nparts;
	for (int i = 0; i < maxp; i++) {
		int av = i < a.nparts ? a.parts[i] : 0;
		int bv = i < b.nparts ? b.parts[i] : 0;
		if (av != bv)
			return av < bv ? -1 : 1;
	}
	if (a.is_pre != b.is_pre)
		return a.is_pre ? -1 : 1;
	if (a.is_pre && b.is_pre) {
		int c = strcasecmp(a.pre, b.pre);
		return c < 0 ? -1 : (c > 0 ? 1 : 0);
	}
	return 0;
}

static void normalize_version_str(const char *tag, char *out, int out_sz)
{
	out[0] = '\0';
	if (!tag || out_sz <= 1)
		return;
	const char *p = tag;
	while (*p && !isdigit((unsigned char)*p))
		p++;
	if (!*p)
		p = tag;
	int i = 0;
	while (*p && i < out_sz - 1) {
		if (isalnum((unsigned char)*p) || *p == '.' || *p == '-')
			out[i++] = *p;
		else
			break;
		p++;
	}
	out[i] = '\0';
}

static int json_extract_string_after(const char *start, const char *end, const char *key, char *out, int out_sz, const char **next_pos)
{
	if (!start || !key || !out || out_sz <= 1)
		return 0;
	out[0] = '\0';
	char pattern[96];
	snprintf(pattern, sizeof(pattern), "\"%s\"", key);
	const char *p = start;
	while (p && (!end || p < end)) {
		const char *k = strstr(p, pattern);
		if (!k || (end && k >= end))
			return 0;
		const char *q = k + strlen(pattern);
		while (*q && isspace((unsigned char)*q))
			q++;
		if (*q != ':') {
			p = k + 1;
			continue;
		}
		q++;
		while (*q && isspace((unsigned char)*q))
			q++;
		if (*q != '"') {
			p = k + 1;
			continue;
		}
		q++;
		int o = 0;
		while (*q && (!end || q < end) && *q != '"') {
			if (*q == '\\' && *(q + 1)) {
				q++;
				char ch = *q;
				char decoded = ch;
				if (ch == 'n')
					decoded = '\n';
				else if (ch == 'r') {
					q++;
					continue;
				} else if (ch == 't')
					decoded = ' ';
				else if (ch == 'u' && q[1] && q[2] && q[3] && q[4]) {
					unsigned int cp = 0;
					if (sscanf(q + 1, "%4x", &cp) == 1) {
						if (cp >= 32 && cp < 127)
							decoded = (char)cp;
						else if (cp == 0x2022 || cp == 0x25CF)
							decoded = '-';
						else
							decoded = ' ';
						q += 4;
					}
				}
				if (o < out_sz - 1)
					out[o++] = decoded;
			} else {
				if (o < out_sz - 1)
					out[o++] = *q;
			}
			q++;
		}
		out[o] = '\0';
		if (next_pos)
			*next_pos = (*q == '"') ? (q + 1) : q;
		return 1;
	}
	return 0;
}

static void json_extract_vpk_url(const char *json, const char *tag, char *out, int out_sz)
{
	out[0] = '\0';
	const char *assets = strstr(json, "\"assets\"");
	if (assets) {
		const char *cur = assets;
		char url[512];
		const char *nextp = NULL;
		while (json_extract_string_after(cur, NULL, "browser_download_url", url, sizeof(url), &nextp)) {
			size_t len = strlen(url);
			if (len > 4 && strcasecmp(url + len - 4, ".vpk") == 0) {
				snprintf(out, (size_t)out_sz, "%s", url);
				return;
			}
			cur = nextp;
		}
	}
	if (tag && tag[0])
		snprintf(out, (size_t)out_sz,
			"https://github.com/theheroGAC/UAE4ALL2-HD-VITA/releases/download/%s/uae4all2hd.vpk", tag);
}

static int perform_github_check(void)
{
	updater_crypto_init();

	if (!vita_net_is_connected()) {
		pthread_mutex_lock(&s_upd_mutex);
		s_upd_status = VITA_UPD_NO_NET;
		snprintf(s_last_error, sizeof(s_last_error), "Wi-Fi not connected");
		pthread_mutex_unlock(&s_upd_mutex);
		return VITA_UPD_NO_NET;
	}

	CURL *curl = curl_easy_init();
	if (!curl) {
		pthread_mutex_lock(&s_upd_mutex);
		s_upd_status = VITA_UPD_ERROR;
		snprintf(s_last_error, sizeof(s_last_error), "curl init failed");
		pthread_mutex_unlock(&s_upd_mutex);
		return VITA_UPD_ERROR;
	}

	UpdMemBuf mb;
	memset(&mb, 0, sizeof(mb));

	struct curl_slist *headers = NULL;
	headers = curl_slist_append(headers, "Accept: application/vnd.github+json");

	configure_curl_tls(curl);
	curl_easy_setopt(curl, CURLOPT_URL, UPDATER_GITHUB_API);
	curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, mem_write_cb);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &mb);
	curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
	curl_easy_setopt(curl, CURLOPT_TIMEOUT, 15L);

	CURLcode res = curl_easy_perform(curl);
	long http_code = 0;
	curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);

	curl_slist_free_all(headers);
	curl_easy_cleanup(curl);

	if (res != CURLE_OK || !mb.data || http_code < 200 || http_code >= 300) {
		free(mb.data);
		pthread_mutex_lock(&s_upd_mutex);
		s_upd_status = VITA_UPD_ERROR;
		if (res != CURLE_OK)
			snprintf(s_last_error, sizeof(s_last_error), "Network error: %s", curl_easy_strerror(res));
		else
			snprintf(s_last_error, sizeof(s_last_error), "GitHub HTTP %ld", http_code);
		pthread_mutex_unlock(&s_upd_mutex);
		return VITA_UPD_ERROR;
	}

	char tag[64] = "";
	char ver[32] = "";
	char notes[4096] = "";
	char dl_url[512] = "";

	json_extract_string_after(mb.data, NULL, "tag_name", tag, sizeof(tag), NULL);
	normalize_version_str(tag, ver, sizeof(ver));
	json_extract_string_after(mb.data, NULL, "body", notes, sizeof(notes), NULL);
	json_extract_vpk_url(mb.data, tag, dl_url, sizeof(dl_url));
	free(mb.data);

	if (!ver[0]) {
		pthread_mutex_lock(&s_upd_mutex);
		s_upd_status = VITA_UPD_ERROR;
		snprintf(s_last_error, sizeof(s_last_error), "Invalid GitHub release payload");
		pthread_mutex_unlock(&s_upd_mutex);
		return VITA_UPD_ERROR;
	}

	int newer = ver_compare(UAE4ALL_VITA_VERSION, ver) < 0;

	pthread_mutex_lock(&s_upd_mutex);
	snprintf(s_tag_name, sizeof(s_tag_name), "%s", tag);
	snprintf(s_latest_ver, sizeof(s_latest_ver), "%s", ver);
	snprintf(s_release_notes, sizeof(s_release_notes), "%s", notes[0] ? notes : "New release available on GitHub.");
	snprintf(s_download_url, sizeof(s_download_url), "%s", dl_url);
	s_has_update = newer ? 1 : 0;
	s_upd_status = newer ? VITA_UPD_AVAILABLE : VITA_UPD_UP_TO_DATE;
	s_last_error[0] = '\0';
	pthread_mutex_unlock(&s_upd_mutex);

	return s_upd_status;
}

static int boot_check_thread(SceSize args, void *argp)
{
	(void)args;
	(void)argp;
	sceKernelDelayThread(400000);
	perform_github_check();
	return sceKernelExitDeleteThread(0);
}

void vita_updater_boot_start(void)
{
	pthread_mutex_lock(&s_upd_mutex);
	if (s_boot_started) {
		pthread_mutex_unlock(&s_upd_mutex);
		return;
	}
	s_boot_started = 1;
	s_upd_status = VITA_UPD_CHECKING;
	pthread_mutex_unlock(&s_upd_mutex);

	SceUID thid = sceKernelCreateThread("uae_upd_boot", boot_check_thread, 0x10000100, 0x20000, 0, 0, NULL);
	if (thid >= 0) {
		sceKernelStartThread(thid, 0, NULL);
	} else {
		pthread_mutex_lock(&s_upd_mutex);
		s_upd_status = VITA_UPD_ERROR;
		pthread_mutex_unlock(&s_upd_mutex);
	}
}

int vita_updater_poll(void)
{
	int show_now = 0;
	pthread_mutex_lock(&s_upd_mutex);
	if (!s_boot_notified && s_upd_status != VITA_UPD_IDLE && s_upd_status != VITA_UPD_CHECKING) {
		s_boot_notified = 1;
		if (s_has_update && s_latest_ver[0] && !vita_updater_was_seen(s_latest_ver))
			show_now = 1;
	}
	pthread_mutex_unlock(&s_upd_mutex);
	return show_now;
}

int vita_updater_check_now(void)
{
	pthread_mutex_lock(&s_upd_mutex);
	s_upd_status = VITA_UPD_CHECKING;
	pthread_mutex_unlock(&s_upd_mutex);
	return perform_github_check();
}

int vita_updater_get_status(void)
{
	pthread_mutex_lock(&s_upd_mutex);
	int r = s_upd_status;
	pthread_mutex_unlock(&s_upd_mutex);
	return r;
}

int vita_updater_has_update(void)
{
	pthread_mutex_lock(&s_upd_mutex);
	int r = s_has_update;
	pthread_mutex_unlock(&s_upd_mutex);
	return r;
}

const char *vita_updater_current_version(void)
{
	return UAE4ALL_VITA_VERSION;
}

const char *vita_updater_latest_version(void)
{
	return s_latest_ver;
}

const char *vita_updater_tag_name(void)
{
	return s_tag_name;
}

const char *vita_updater_release_notes(void)
{
	return s_release_notes;
}

const char *vita_updater_download_url(void)
{
	return s_download_url;
}

const char *vita_updater_last_error(void)
{
	return s_last_error;
}

int vita_updater_was_seen(const char *ver)
{
	if (!ver || !ver[0])
		return 0;
	SceUID fd = sceIoOpen(UPDATER_SEEN_PATH, SCE_O_RDONLY, 0);
	if (fd < 0)
		return 0;
	char buf[64];
	int n = sceIoRead(fd, buf, sizeof(buf) - 1);
	sceIoClose(fd);
	if (n <= 0)
		return 0;
	buf[n] = '\0';
	while (n > 0 && isspace((unsigned char)buf[n - 1]))
		buf[--n] = '\0';
	return strcmp(buf, ver) == 0;
}

void vita_updater_mark_seen(const char *ver)
{
	if (!ver || !ver[0])
		return;
	sceIoMkdir("ux0:/data", 0777);
	sceIoMkdir("ux0:/data/uae4all", 0777);
	SceUID fd = sceIoOpen(UPDATER_SEEN_PATH, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777);
	if (fd >= 0) {
		sceIoWrite(fd, ver, (SceSize)strlen(ver));
		sceIoClose(fd);
	}
}

int vita_updater_download_vpk(char *out_path, int out_path_size, char *err_msg, int err_msg_size)
{
	if (out_path && out_path_size > 0)
		out_path[0] = '\0';
	if (err_msg && err_msg_size > 0)
		err_msg[0] = '\0';

	updater_crypto_init();

	if (!vita_net_is_connected()) {
		if (err_msg)
			snprintf(err_msg, (size_t)err_msg_size, "Wi-Fi is not connected.");
		return 0;
	}

	char url[512];
	char ver[32];
	pthread_mutex_lock(&s_upd_mutex);
	snprintf(url, sizeof(url), "%s", s_download_url);
	snprintf(ver, sizeof(ver), "%s", s_latest_ver[0] ? s_latest_ver : "latest");
	pthread_mutex_unlock(&s_upd_mutex);

	if (!url[0]) {
		if (err_msg)
			snprintf(err_msg, (size_t)err_msg_size, "No VPK download URL in GitHub release.");
		return 0;
	}

	sceIoMkdir("ux0:/pkgs", 0777);

	char final_path[256];
	char part_path[256];
	snprintf(final_path, sizeof(final_path), "ux0:/pkgs/uae4all2hd_v%s.vpk", ver);
	snprintf(part_path, sizeof(part_path), "ux0:/pkgs/uae4all2hd_v%s.vpk.part", ver);

	sceIoRemove(part_path);
	SceUID fd = sceIoOpen(part_path, SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0777);
	if (fd < 0) {
		if (err_msg)
			snprintf(err_msg, (size_t)err_msg_size, "Cannot create %s", part_path);
		return 0;
	}

	CURL *curl = curl_easy_init();
	if (!curl) {
		sceIoClose(fd);
		sceIoRemove(part_path);
		if (err_msg)
			snprintf(err_msg, (size_t)err_msg_size, "curl init failed");
		return 0;
	}

	UpdDlState st;
	memset(&st, 0, sizeof(st));
	st.fd = fd;
	st.last_tick_ms = 0;

	vita_gui_draw_progress("Downloading Update", "Connecting to GitHub...", 0.0f, ver);

	configure_curl_tls(curl);
	curl_easy_setopt(curl, CURLOPT_URL, url);
	curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, file_write_cb);
	curl_easy_setopt(curl, CURLOPT_WRITEDATA, &st);
	curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, dl_progress_cb);
	curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &st);
	curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
	curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 15L);
	curl_easy_setopt(curl, CURLOPT_LOW_SPEED_LIMIT, 1024L);
	curl_easy_setopt(curl, CURLOPT_LOW_SPEED_TIME, 20L);

	CURLcode res = curl_easy_perform(curl);
	long http_code = 0;
	curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &http_code);
	curl_easy_cleanup(curl);

	sceIoClose(fd);

	if (st.cancelled) {
		sceIoRemove(part_path);
		if (err_msg)
			snprintf(err_msg, (size_t)err_msg_size, "Download cancelled.");
		return 0;
	}

	if (res != CURLE_OK || st.write_error || http_code < 200 || http_code >= 300 || st.written <= 0) {
		sceIoRemove(part_path);
		if (err_msg) {
			if (st.write_error)
				snprintf(err_msg, (size_t)err_msg_size, "Write error on ux0:/pkgs.");
			else if (res != CURLE_OK)
				snprintf(err_msg, (size_t)err_msg_size, "Download failed: %s", curl_easy_strerror(res));
			else
				snprintf(err_msg, (size_t)err_msg_size, "Download failed (HTTP %ld)", http_code);
		}
		return 0;
	}

	sceIoRemove(final_path);
	if (sceIoRename(part_path, final_path) < 0) {
		sceIoRemove(part_path);
		if (err_msg)
			snprintf(err_msg, (size_t)err_msg_size, "Failed to finalize VPK file.");
		return 0;
	}

	if (out_path && out_path_size > 0)
		snprintf(out_path, (size_t)out_path_size, "%s", final_path);
	return 1;
}
