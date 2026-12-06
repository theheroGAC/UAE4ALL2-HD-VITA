#ifndef UAE_VITA_UPDATER_H
#define UAE_VITA_UPDATER_H

#ifdef __cplusplus
extern "C" {
#endif

#define UAE4ALL_VITA_VERSION "1.15"

enum {
	VITA_UPD_IDLE = 0,
	VITA_UPD_CHECKING = 1,
	VITA_UPD_UP_TO_DATE = 2,
	VITA_UPD_AVAILABLE = 3,
	VITA_UPD_NO_NET = 4,
	VITA_UPD_ERROR = 5
};

int vita_net_ensure_init(void);
int vita_net_is_connected(void);

void vita_updater_boot_start(void);
int vita_updater_poll(void);
int vita_updater_check_now(void);

int vita_updater_get_status(void);
int vita_updater_has_update(void);
const char *vita_updater_current_version(void);
const char *vita_updater_latest_version(void);
const char *vita_updater_tag_name(void);
const char *vita_updater_release_notes(void);
const char *vita_updater_download_url(void);
const char *vita_updater_last_error(void);

int vita_updater_was_seen(const char *ver);
void vita_updater_mark_seen(const char *ver);
int vita_updater_download_vpk(char *out_path, int out_path_size, char *err_msg, int err_msg_size);

#ifdef __cplusplus
}
#endif

#endif
