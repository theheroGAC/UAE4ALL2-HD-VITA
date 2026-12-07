#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>
#include <pthread.h>

#ifdef __PSP2__
#include <psp2/io/dirent.h>
#endif

#include "sysconfig.h"
#include "sysdeps.h"
#include "cdrom.h"
#include "gui.h"
#include <libchdr/chd.h>
#include <libchdr/cdrom.h>

#define CDROM_MAX_TRACKS 100
#define CDROM_MAX_FILES 100
#define CDROM_AUDIO_FRAMES_PER_SECTOR 588
#define CDROM_AUDIO_PHASE_SHIFT 16
#define CDROM_AUDIO_PHASE_ONE (1u << CDROM_AUDIO_PHASE_SHIFT)

struct cdrom_file_entry {
    char path[512];
    int sector_size;
};

struct cdrom_track_entry {
    int number;
    int audio;
    int sector_size;
    int file_index;
    int data_offset;
    int wav_data_offset;
    int index0_valid;
    int index1_valid;
    int index0_frames;
    int index1_frames;
    int pregap_frames;
    int postgap_frames;
    uae_u32 start_lba;
    uae_u32 index1_lba;
    uae_u32 end_lba;
    long file_offset;
};

char current_cd_image[256] = "";
int cdrom_is_inserted = 0;

static FILE *cd_file = NULL;
static chd_file *cd_chd = NULL;
static uint8_t *chd_hunk_buffer = NULL;
static int chd_cached_hunk = -1;
static uint32_t chd_frames_per_hunk = 0;
static uint32_t chd_unit_bytes = 0;
static struct cdrom_file_entry cd_files[CDROM_MAX_FILES];
static struct cdrom_track_entry cd_tracks[CDROM_MAX_TRACKS];
static int cd_file_count = 0;
static int cd_track_count = 0;
static uae_u32 cd_total_sectors = 0;
static int cd_audio_playing = 0;
static int cd_audio_paused = 0;
static uae_u32 cd_audio_start_lba = 0;
static uae_u32 cd_audio_end_lba = 0;
static uae_u64 cd_audio_phase = 0;
static uae_u32 cd_last_lba = 0;

#define CDROM_AUDIO_RING_SECTORS 128
#define CDROM_AUDIO_READ_BATCH 16
static pthread_mutex_t cd_state_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t cd_chd_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cd_prefetch_cond = PTHREAD_COND_INITIALIZER;
static pthread_cond_t cd_prefetch_done_cond = PTHREAD_COND_INITIALIZER;
static int cd_prefetch_started = 0;
static int cd_prefetch_active = 0;
static int cd_audio_closing = 0;
static int cd_prefetch_error = 0;
static uae_u32 cd_audio_seq = 1;
static uae_u32 cd_disc_gen = 1;
static uae_u32 cd_read_cursor_lba = 0;
static uae_u32 cd_play_cursor_lba = 0;
static uae_u8 cd_ring_data[CDROM_AUDIO_RING_SECTORS][2352];
static uae_u32 cd_ring_lba[CDROM_AUDIO_RING_SECTORS];
static uae_u32 cd_ring_seq[CDROM_AUDIO_RING_SECTORS];
static FILE *cd_prefetch_file = NULL;
static int cd_prefetch_file_index = -1;
static uae_u32 cd_prefetch_disc_gen = 0;
static uae_u8 cd_prefetch_buf[CDROM_AUDIO_READ_BATCH * 2352];
#define CDROM_MAX_DISCS 32
static char cd_disc_paths[CDROM_MAX_DISCS][512];
static int cd_disc_count = 0;
static int cd_disc_current = -1;

static int has_extension(const char *path, const char *extension)
{
    const char *dot = strrchr(path, '.');
    if (!dot) return 0;
    while (*dot && *extension) {
        if (tolower((unsigned char)*dot) != tolower((unsigned char)*extension))
            return 0;
        dot++;
        extension++;
    }
    return *dot == '\0' && *extension == '\0';
}

static int detect_wav_data_offset(FILE *file, long file_size, long *data_size_out)
{
    uae_u8 hdr[12];
    if (!file || file_size < 44) return 44;
    if (fseek(file, 0, SEEK_SET) != 0 || fread(hdr, 1, 12, file) != 12) return 44;
    if (memcmp(hdr, "RIFF", 4) != 0 || memcmp(hdr + 8, "WAVE", 4) != 0) return 44;
    long pos = 12;
    for (int chunk = 0; chunk < 16 && pos + 8 <= file_size; chunk++) {
        uae_u8 ch[8];
        if (fseek(file, pos, SEEK_SET) != 0 || fread(ch, 1, 8, file) != 8) break;
        uae_u32 sz = (uae_u32)ch[4] | ((uae_u32)ch[5] << 8) | ((uae_u32)ch[6] << 16) | ((uae_u32)ch[7] << 24);
        long payload = pos + 8;
        if (memcmp(ch, "data", 4) == 0) {
            if (data_size_out) {
                long avail = file_size - payload;
                if (avail < 0) avail = 0;
                *data_size_out = ((long)sz < avail && sz > 0) ? (long)sz : avail;
            }
            return (int)payload;
        }
        long step = 8 + (long)sz + (sz & 1);
        if (step <= 8 || pos > file_size - step) break;
        pos += step;
    }
    return 44;
}

static void get_directory(const char *path, char *directory, size_t directory_size)
{
    const char *slash;
    size_t length;

    if (!directory || directory_size == 0) return;
    slash = strrchr(path, '/');
#ifdef _WIN32
    {
        const char *backslash = strrchr(path, '\\');
        if (!slash || (backslash && backslash > slash)) slash = backslash;
    }
#endif
    if (!slash) {
        strncpy(directory, ".", directory_size - 1);
        directory[directory_size - 1] = '\0';
        return;
    }
    length = (size_t)(slash - path);
    if (length >= directory_size) length = directory_size - 1;
    memcpy(directory, path, length);
    directory[length] = '\0';
}

static void trim_line(char *line)
{
    size_t length;
    char *start = line;
    while (*start && isspace((unsigned char)*start)) start++;
    if (start != line) memmove(line, start, strlen(start) + 1);
    length = strlen(line);
    while (length > 0 && isspace((unsigned char)line[length - 1]))
        line[--length] = '\0';
}

static int parse_msf(const char *text)
{
    int minutes = 0;
    int seconds = 0;
    int frames = 0;
    if (sscanf(text, "%d:%d:%d", &minutes, &seconds, &frames) != 3)
        return -1;
    if (seconds < 0 || seconds >= 60 || frames < 0 || frames >= 75)
        return -1;
    return (minutes * 60 + seconds) * 75 + frames;
}

static int parse_file_name(const char *line, char *name, size_t name_size)
{
    const char *p = line;
    const char *end;
    size_t length;

    while (*p && !isspace((unsigned char)*p)) p++;
    while (*p && isspace((unsigned char)*p)) p++;
    if (!*p) return 0;
    if (*p == '"') {
        p++;
        end = strchr(p, '"');
        if (!end) return 0;
    } else {
        end = p;
        while (*end && !isspace((unsigned char)*end)) end++;
    }
    length = (size_t)(end - p);
    if (length >= name_size) length = name_size - 1;
    memcpy(name, p, length);
    name[length] = '\0';
    return length > 0;
}

static int resolve_cd_member_path(const char *directory, const char *name, char *out, size_t out_size)
{
    char norm[512];
    size_t i;

    if (!name || !name[0] || !out || out_size == 0) return 0;
    for (i = 0; i < sizeof(norm) - 1 && name[i] != '\0'; i++)
        norm[i] = (name[i] == '\\') ? '/' : name[i];
    norm[i] = '\0';

    if (norm[0] == '/' || strchr(norm, ':') != NULL)
        snprintf(out, out_size, "%s", norm);
    else if (directory && directory[0] != '\0')
        snprintf(out, out_size, "%s/%s", directory, norm);
    else
        snprintf(out, out_size, "%s", norm);

    FILE *probe = fopen(out, "rb");
    if (probe) {
        fclose(probe);
        return 1;
    }

#ifdef __PSP2__
    const char *slash = strrchr(out, '/');
    if (slash && slash > out) {
        char parent[512];
        size_t plen = (size_t)(slash - out);
        if (plen < sizeof(parent)) {
            memcpy(parent, out, plen);
            parent[plen] = '\0';
            const char *target = slash + 1;
            SceUID dfd = sceIoDopen(parent);
            if (dfd >= 0) {
                SceIoDirent entry;
                while (sceIoDread(dfd, &entry) > 0) {
                    if (strcasecmp(entry.d_name, target) == 0) {
                        snprintf(out, out_size, "%s/%s", parent, entry.d_name);
                        sceIoDclose(dfd);
                        return 1;
                    }
                }
                sceIoDclose(dfd);
            }
        }
    }
#endif
    return 0;
}

static int add_cue_file(const char *directory, const char *name)
{
    char resolved[512];
    int i;

    if (cd_file_count >= CDROM_MAX_FILES || !name || !name[0]) return -1;
    resolve_cd_member_path(directory, name, resolved, sizeof(resolved));

    for (i = 0; i < cd_file_count; i++) {
        if (strcmp(cd_files[i].path, resolved) == 0) return i;
    }
    strncpy(cd_files[cd_file_count].path, resolved, sizeof(cd_files[cd_file_count].path) - 1);
    cd_files[cd_file_count].path[sizeof(cd_files[cd_file_count].path) - 1] = '\0';
    cd_files[cd_file_count].sector_size = 2352;
    return cd_file_count++;
}

static int cue_track_sector_size(const char *line, int *audio, int *data_offset)
{
    char mode[32];
    int number;
    if (sscanf(line, "TRACK %d %31s", &number, mode) != 2) return 0;
    *audio = strcasecmp(mode, "AUDIO") == 0;
    *data_offset = 0;
    if (*audio) return 2352;
    if (strcasecmp(mode, "MODE1/2048") == 0 || strcasecmp(mode, "MODE2/2048") == 0)
        return 2048;
    if (strcasecmp(mode, "MODE1/2352") == 0)
        *data_offset = 16;
    else if (strcasecmp(mode, "MODE2/2352") == 0 || strcasecmp(mode, "MODE2/2336") == 0)
        *data_offset = 24;
    return 2352;
}

static int open_cue(const char *cue_path)
{
    FILE *cue;
    char line[512];
    char directory[512];
    char name[512];
    int current_file = -1;
    int current_track = -1;
    int i;

    cue = fopen(cue_path, "rb");
    if (!cue) return 0;
    get_directory(cue_path, directory, sizeof(directory));
    cd_file_count = 0;
    cd_track_count = 0;

    int first_line = 1;
    while (fgets(line, sizeof(line), cue)) {
        if (first_line) {
            first_line = 0;
            if ((unsigned char)line[0] == 0xef && (unsigned char)line[1] == 0xbb && (unsigned char)line[2] == 0xbf)
                memmove(line, line + 3, strlen(line + 3) + 1);
        }
        trim_line(line);
        if (strncasecmp(line, "REM", 3) == 0 || line[0] == '\0') continue;
        if (strncasecmp(line, "FILE", 4) == 0 && isspace((unsigned char)line[4])) {
            if (!parse_file_name(line, name, sizeof(name))) continue;
            current_file = add_cue_file(directory, name);
        } else if (strncasecmp(line, "TRACK", 5) == 0 && isspace((unsigned char)line[5])) {
            int audio;
            int data_offset;
            int sector_size = cue_track_sector_size(line, &audio, &data_offset);
            if (current_file < 0 || cd_track_count >= CDROM_MAX_TRACKS) continue;
            memset(&cd_tracks[cd_track_count], 0, sizeof(cd_tracks[cd_track_count]));
            cd_tracks[cd_track_count].number = 0;
            sscanf(line, "TRACK %d", &cd_tracks[cd_track_count].number);
            cd_tracks[cd_track_count].audio = audio;
            cd_tracks[cd_track_count].sector_size = sector_size;
            cd_tracks[cd_track_count].file_index = current_file;
            cd_tracks[cd_track_count].data_offset = data_offset;
            cd_files[current_file].sector_size = sector_size;
            current_track = cd_track_count++;
        } else if (current_track >= 0 && strncasecmp(line, "INDEX", 5) == 0) {
            int index;
            const char *time = line + 5;
            while (*time && isspace((unsigned char)*time)) time++;
            if (sscanf(time, "%d", &index) != 1) continue;
            while (*time && !isspace((unsigned char)*time)) time++;
            while (*time && isspace((unsigned char)*time)) time++;
            int frames = parse_msf(time);
            if (frames < 0) continue;
            if (index == 0) {
                cd_tracks[current_track].index0_valid = 1;
                cd_tracks[current_track].index0_frames = frames;
            } else if (index == 1) {
                cd_tracks[current_track].index1_valid = 1;
                cd_tracks[current_track].index1_frames = frames;
            }
        } else if (current_track >= 0 && strncasecmp(line, "PREGAP", 6) == 0) {
            const char *time = line + 6;
            while (*time && isspace((unsigned char)*time)) time++;
            cd_tracks[current_track].pregap_frames = parse_msf(time);
        } else if (current_track >= 0 && strncasecmp(line, "POSTGAP", 7) == 0) {
            const char *time = line + 7;
            while (*time && isspace((unsigned char)*time)) time++;
            cd_tracks[current_track].postgap_frames = parse_msf(time);
        }
    }
    fclose(cue);

    if (cd_track_count <= 0) return 0;
    for (i = 0; i < cd_track_count; i++) {
        struct cdrom_track_entry *track = &cd_tracks[i];
        int frames = track->index1_valid ? track->index1_frames : track->index0_frames;
        if (!track->index1_valid && !track->index0_valid) frames = 0;
        track->file_offset = (long)frames * track->sector_size;
        if (i == 0) {
            track->start_lba = 0;
        } else if (track->file_index == cd_tracks[i - 1].file_index) {
            int previous_frames = cd_tracks[i - 1].index1_valid ? cd_tracks[i - 1].index1_frames : cd_tracks[i - 1].index0_frames;
            int delta = frames - previous_frames;
            if (delta < 0) delta = 0;
            track->start_lba = cd_tracks[i - 1].start_lba + (uae_u32)delta;
        } else {
            track->start_lba = cd_tracks[i - 1].end_lba;
        }
        track->index1_lba = track->start_lba;
        if (track->pregap_frames > 0)
            track->index1_lba += (uae_u32)track->pregap_frames;
        if (track->audio && has_extension(cd_files[track->file_index].path, ".wav")) {
            FILE *wf = fopen(cd_files[track->file_index].path, "rb");
            long size = 0;
            long data_size = 0;
            int wav_off = 44;
            if (wf) {
                fseek(wf, 0, SEEK_END);
                size = ftell(wf);
                wav_off = detect_wav_data_offset(wf, size, &data_size);
                fclose(wf);
            }
            track->wav_data_offset = wav_off;
            if (i + 1 < cd_track_count && cd_tracks[i + 1].file_index == track->file_index) {
                int next_frames = cd_tracks[i + 1].index1_valid ? cd_tracks[i + 1].index1_frames : cd_tracks[i + 1].index0_frames;
                int length = next_frames - frames;
                if (length < 0) length = 0;
                track->end_lba = track->index1_lba + (uae_u32)length;
            } else {
                long usable = data_size > 0 ? data_size : (size > wav_off ? size - wav_off : 0);
                if (usable < track->file_offset)
                    track->end_lba = track->index1_lba;
                else
                    track->end_lba = track->index1_lba + (uae_u32)((usable - track->file_offset) / track->sector_size);
            }
        } else if (i + 1 < cd_track_count && cd_tracks[i + 1].file_index == track->file_index) {
            int next_frames = cd_tracks[i + 1].index1_valid ? cd_tracks[i + 1].index1_frames : cd_tracks[i + 1].index0_frames;
            int length = next_frames - frames;
            if (length < 0) length = 0;
            track->end_lba = track->index1_lba + (uae_u32)length;
        } else {
            FILE *data = fopen(cd_files[track->file_index].path, "rb");
            long size = 0;
            if (data) {
                fseek(data, 0, SEEK_END);
                size = ftell(data);
                fclose(data);
            }
            if (size < track->file_offset)
                track->end_lba = track->index1_lba;
            else
                track->end_lba = track->index1_lba + (uae_u32)((size - track->file_offset) / track->sector_size);
        }
        if (track->end_lba < track->index1_lba)
            track->end_lba = track->index1_lba;
    }

    cd_file = fopen(cd_files[cd_tracks[0].file_index].path, "rb");
    return cd_file != NULL;
}

static int open_plain_image(const char *path)
{
    cd_file_count = 1;
    cd_track_count = 1;
    strncpy(cd_files[0].path, path, sizeof(cd_files[0].path) - 1);
    cd_files[0].path[sizeof(cd_files[0].path) - 1] = '\0';
    cd_files[0].sector_size = has_extension(path, ".iso") ? 2048 : 2352;
    memset(&cd_tracks[0], 0, sizeof(cd_tracks[0]));
    cd_tracks[0].number = 1;
    cd_tracks[0].audio = 0;
    cd_tracks[0].sector_size = cd_files[0].sector_size;
    cd_tracks[0].file_index = 0;
    cd_tracks[0].data_offset = (cd_tracks[0].sector_size == 2048) ? 0 : 16;
    cd_tracks[0].start_lba = 0;
    cd_tracks[0].index1_lba = 0;
    cd_tracks[0].file_offset = 0;
    cd_file = fopen(path, "rb");
    if (!cd_file) return 0;
    fseek(cd_file, 0, SEEK_END);
    cd_tracks[0].end_lba = (uae_u32)(ftell(cd_file) / cd_tracks[0].sector_size);
    return 1;
}

static int open_chd(const char *path)
{
    chd_error err;
    const chd_header *header;
    uint32_t current_chd_frame = 0;
    uint32_t current_lba = 0;
    int track_idx;

    err = chd_open(path, CHD_OPEN_READ, NULL, &cd_chd);
    if (err != CHDERR_NONE || !cd_chd) {
        cd_chd = NULL;
        return 0;
    }

    header = chd_get_header(cd_chd);
    if (!header || header->hunkbytes == 0) {
        chd_close(cd_chd);
        cd_chd = NULL;
        return 0;
    }

    chd_unit_bytes = header->unitbytes ? header->unitbytes : (uint32_t)CD_FRAME_SIZE;
    chd_frames_per_hunk = header->hunkbytes / chd_unit_bytes;
    if (chd_frames_per_hunk == 0) {
        chd_close(cd_chd);
        cd_chd = NULL;
        return 0;
    }

    chd_hunk_buffer = (uint8_t *)malloc(header->hunkbytes);
    if (!chd_hunk_buffer) {
        chd_close(cd_chd);
        cd_chd = NULL;
        return 0;
    }
    chd_cached_hunk = -1;

    chd_set_cache_budget(cd_chd, 512 * 1024);

    cd_file_count = 1;
    strncpy(cd_files[0].path, path, sizeof(cd_files[0].path) - 1);
    cd_files[0].path[sizeof(cd_files[0].path) - 1] = '\0';
    cd_files[0].sector_size = 2352;

    cd_track_count = 0;

    for (track_idx = 0; track_idx < CDROM_MAX_TRACKS; track_idx++) {
        char meta[512];
        uint32_t meta_len = 0;
        int track_num = 0;
        char type[64] = {0};
        char subtype[32] = {0};
        int frames = 0;
        int pregap = 0;
        int postgap = 0;
        char pgtype[32] = {0};
        char pgsub[32] = {0};
        int parsed = 0;

        err = chd_get_metadata(cd_chd, CDROM_TRACK_METADATA2_TAG, (uint32_t)track_idx, meta, (uint32_t)(sizeof(meta) - 1), &meta_len, NULL, NULL);
        if (err == CHDERR_NONE) {
            meta[meta_len < sizeof(meta) ? meta_len : (sizeof(meta) - 1)] = '\0';
            if (sscanf(meta, CDROM_TRACK_METADATA2_FORMAT, &track_num, type, subtype, &frames, &pregap, pgtype, pgsub, &postgap) == 8) {
                parsed = 1;
            }
        }
        if (!parsed) {
            err = chd_get_metadata(cd_chd, CDROM_TRACK_METADATA_TAG, (uint32_t)track_idx, meta, (uint32_t)(sizeof(meta) - 1), &meta_len, NULL, NULL);
            if (err == CHDERR_NONE) {
                meta[meta_len < sizeof(meta) ? meta_len : (sizeof(meta) - 1)] = '\0';
                if (sscanf(meta, CDROM_TRACK_METADATA_FORMAT, &track_num, type, subtype, &frames) == 4) {
                    parsed = 1;
                    pregap = 0;
                    postgap = 0;
                }
            }
        }
        if (!parsed) {
            int padframes = 0;
            err = chd_get_metadata(cd_chd, GDROM_TRACK_METADATA_TAG, (uint32_t)track_idx, meta, (uint32_t)(sizeof(meta) - 1), &meta_len, NULL, NULL);
            if (err == CHDERR_NONE) {
                meta[meta_len < sizeof(meta) ? meta_len : (sizeof(meta) - 1)] = '\0';
                if (sscanf(meta, GDROM_TRACK_METADATA_FORMAT, &track_num, type, subtype, &frames, &padframes, &pregap, pgtype, pgsub, &postgap) == 9) {
                    parsed = 1;
                }
            }
        }

        if (!parsed || frames <= 0) {
            break;
        }

        struct cdrom_track_entry *trk = &cd_tracks[cd_track_count];
        memset(trk, 0, sizeof(*trk));
        trk->number = (track_num > 0) ? track_num : (cd_track_count + 1);

        if (strcasecmp(type, "AUDIO") == 0) {
            trk->audio = 1;
            trk->sector_size = 2352;
            trk->data_offset = 0;
        } else {
            trk->audio = 0;
            if (strcasecmp(type, "MODE1/2048") == 0 || strcasecmp(type, "MODE1") == 0 ||
                strcasecmp(type, "MODE2/2048") == 0 || strcasecmp(type, "MODE2_FORM1") == 0) {
                trk->sector_size = 2048;
                trk->data_offset = 0;
            } else {
                trk->sector_size = 2352;
                trk->data_offset = (strncasecmp(type, "MODE2", 5) == 0) ? 24 : 16;
            }
        }

        trk->file_index = 0;
        trk->data_offset = trk->audio ? 0 : ((trk->sector_size == 2048) ? 0 : ((strncasecmp(type, "MODE2", 5) == 0) ? 24 : 16));
        trk->pregap_frames = pregap;
        trk->postgap_frames = postgap;

        if (cd_track_count == 0) {
            trk->start_lba = 0;
            trk->index1_lba = 0;
        } else {
            trk->start_lba = current_lba;
            if (pregap > 0 && pgtype[0] != 'V') {
                current_lba += (uae_u32)pregap;
            }
            trk->index1_lba = current_lba;
        }

        trk->end_lba = trk->index1_lba + (uae_u32)frames;
        trk->file_offset = (long)current_chd_frame;

        current_lba = trk->end_lba + (uae_u32)postgap;

        uint32_t padded_frames = (uint32_t)((frames + CD_TRACK_PADDING - 1) / CD_TRACK_PADDING) * CD_TRACK_PADDING;
        current_chd_frame += padded_frames;

        cd_track_count++;
    }

    if (cd_track_count <= 0) {
        cdrom_close_image();
        return 0;
    }

    return 1;
}

static struct cdrom_track_entry *find_track(uae_u32 lba)
{
    int i;
    for (i = 0; i < cd_track_count; i++) {
        if (lba >= cd_tracks[i].start_lba && lba < cd_tracks[i].end_lba)
            return &cd_tracks[i];
    }
    if (cd_track_count > 0 && lba >= cd_tracks[cd_track_count - 1].end_lba)
        return &cd_tracks[cd_track_count - 1];
    return NULL;
}

static uae_u8 to_bcd(int value)
{
    return (uae_u8)(((value / 10) << 4) | (value % 10));
}

static void cdrom_audio_stop_state_locked(void)
{
    __atomic_store_n(&cd_audio_playing, 0, __ATOMIC_RELEASE);
    __atomic_store_n(&cd_audio_paused, 0, __ATOMIC_RELEASE);
    cd_audio_phase = 0;
    cd_prefetch_error = 0;
    uae_u32 next_seq = cd_audio_seq + 1;
    if (next_seq == 0) next_seq = 1;
    __atomic_store_n(&cd_audio_seq, next_seq, __ATOMIC_RELEASE);
}

static int read_chd_sector_locked(const struct cdrom_track_entry *track, uae_u32 lba, uae_u8 *buffer)
{
    if (!cd_chd) return 0;
    uint32_t chd_frame_no = (uint32_t)track->file_offset + (lba - track->index1_lba);
    uint32_t hunk_no = chd_frame_no / chd_frames_per_hunk;
    uint32_t frame_in_hunk = chd_frame_no % chd_frames_per_hunk;
    if (chd_cached_hunk != (int)hunk_no) {
        if (chd_read(cd_chd, hunk_no, chd_hunk_buffer) != CHDERR_NONE) {
            chd_cached_hunk = -1;
            return 0;
        }
        chd_cached_hunk = (int)hunk_no;
    }
    const uint8_t *frame_ptr = chd_hunk_buffer + frame_in_hunk * chd_unit_bytes;

    if (track->audio) {
        int j;
        for (j = 0; j < 2352; j += 2) {
            buffer[j]     = frame_ptr[j + 1];
            buffer[j + 1] = frame_ptr[j];
        }
    } else if (track->sector_size == 2352) {
        memcpy(buffer, frame_ptr, 2352);
    } else {
        static const uae_u8 sync_hdr[12] = { 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00 };
        uae_u32 msf = lba + 150;
        memcpy(buffer, sync_hdr, 12);
        buffer[12] = to_bcd((int)(msf / (60 * 75)));
        buffer[13] = to_bcd((int)((msf / 75) % 60));
        buffer[14] = to_bcd((int)(msf % 75));
        buffer[15] = 1;
        memcpy(buffer + 16, frame_ptr, 2048);
        memset(buffer + 16 + 2048, 0, 2352 - (16 + 2048));
    }
    return 1;
}

static int read_audio_batch_unlocked(const struct cdrom_track_entry *track, const char *file_path, uae_u32 disc_gen,
                                     int is_chd, uae_u32 start_lba, int count, uae_u8 *out_buf)
{
    if (!track || count <= 0 || !out_buf) return 0;
    if (start_lba < track->index1_lba) {
        memset(out_buf, 0, (size_t)count * 2352);
        return count;
    }
    if (is_chd) {
        int got = 0;
        pthread_mutex_lock(&cd_chd_mutex);
        for (int i = 0; i < count; i++) {
            if (cd_audio_closing || !read_chd_sector_locked(track, start_lba + (uae_u32)i, out_buf + (size_t)i * 2352))
                break;
            got++;
        }
        pthread_mutex_unlock(&cd_chd_mutex);
        return got;
    }
    if (!cd_prefetch_file || cd_prefetch_file_index != track->file_index || cd_prefetch_disc_gen != disc_gen) {
        if (cd_prefetch_file) {
            fclose(cd_prefetch_file);
            cd_prefetch_file = NULL;
        }
        cd_prefetch_file = fopen(file_path, "rb");
        cd_prefetch_file_index = track->file_index;
        cd_prefetch_disc_gen = disc_gen;
    }
    if (!cd_prefetch_file) return 0;
    long wav_offset = track->wav_data_offset;
    if (track->sector_size == 2352) {
        long offset = track->file_offset + wav_offset + (long)(start_lba - track->index1_lba) * 2352;
        if (fseek(cd_prefetch_file, offset, SEEK_SET) != 0) return 0;
        size_t read_bytes = fread(out_buf, 1, (size_t)count * 2352, cd_prefetch_file);
        return (int)(read_bytes / 2352);
    }
    int got = 0;
    for (int i = 0; i < count; i++) {
        long offset = track->file_offset + wav_offset + (long)((start_lba + (uae_u32)i) - track->index1_lba) * track->sector_size;
        if (fseek(cd_prefetch_file, offset, SEEK_SET) != 0) break;
        if (fread(out_buf + (size_t)i * 2352, 1, 2352, cd_prefetch_file) != 2352) break;
        got++;
    }
    return got;
}

static void *cd_prefetch_thread_proc(void *arg)
{
    (void)arg;
    pthread_mutex_lock(&cd_state_mutex);
    for (;;) {
        while (cd_audio_closing ||
               !__atomic_load_n(&cd_audio_playing, __ATOMIC_RELAXED) ||
               __atomic_load_n(&cd_audio_paused, __ATOMIC_RELAXED) ||
               cd_prefetch_error ||
               cd_read_cursor_lba >= cd_audio_end_lba ||
               (cd_read_cursor_lba - cd_play_cursor_lba) >= (CDROM_AUDIO_RING_SECTORS - CDROM_AUDIO_READ_BATCH)) {
            if (cd_audio_closing) {
                if (cd_prefetch_file) {
                    fclose(cd_prefetch_file);
                    cd_prefetch_file = NULL;
                    cd_prefetch_file_index = -1;
                }
                pthread_cond_broadcast(&cd_prefetch_done_cond);
            }
            pthread_cond_wait(&cd_prefetch_cond, &cd_state_mutex);
        }

        uae_u32 batch_seq = __atomic_load_n(&cd_audio_seq, __ATOMIC_RELAXED);
        uae_u32 batch_lba = cd_read_cursor_lba;
        uae_u32 disc_gen = cd_disc_gen;
        uae_u32 end_lba = cd_audio_end_lba;
        uae_u32 buffered = (batch_lba >= cd_play_cursor_lba) ? (batch_lba - cd_play_cursor_lba) : 0;
        uae_u32 room = (buffered < (CDROM_AUDIO_RING_SECTORS - 8)) ? ((CDROM_AUDIO_RING_SECTORS - 8) - buffered) : 0;
        struct cdrom_track_entry *track = find_track(batch_lba);
        if (!track || !track->audio || batch_lba >= track->end_lba || batch_lba >= end_lba || room == 0) {
            cd_prefetch_error = 1;
            continue;
        }
        struct cdrom_track_entry track_copy = *track;
        char file_path_copy[512];
        int is_chd = (cd_chd != NULL);
        if (!is_chd) {
            strncpy(file_path_copy, cd_files[track_copy.file_index].path, sizeof(file_path_copy) - 1);
            file_path_copy[sizeof(file_path_copy) - 1] = '\0';
        } else {
            file_path_copy[0] = '\0';
        }
        uae_u32 max_end = (end_lba < track_copy.end_lba) ? end_lba : track_copy.end_lba;
        uae_u32 count = max_end - batch_lba;
        if (count > CDROM_AUDIO_READ_BATCH) count = CDROM_AUDIO_READ_BATCH;
        if (count > room) count = room;
        if (batch_lba < track_copy.index1_lba) {
            uae_u32 gap = track_copy.index1_lba - batch_lba;
            if (count > gap) count = gap;
        }
        cd_prefetch_active = 1;
        pthread_mutex_unlock(&cd_state_mutex);

        int got = read_audio_batch_unlocked(&track_copy, file_path_copy, disc_gen, is_chd, batch_lba, (int)count, cd_prefetch_buf);

        pthread_mutex_lock(&cd_state_mutex);
        if (!cd_audio_closing && __atomic_load_n(&cd_audio_seq, __ATOMIC_RELAXED) == batch_seq) {
            if (got > 0) {
                for (int k = 0; k < got; k++) {
                    uae_u32 lba = batch_lba + (uae_u32)k;
                    uae_u32 slot = lba & (CDROM_AUDIO_RING_SECTORS - 1);
                    memcpy(cd_ring_data[slot], cd_prefetch_buf + (size_t)k * 2352, 2352);
                    cd_ring_lba[slot] = lba;
                    cd_ring_seq[slot] = batch_seq;
                }
                cd_read_cursor_lba = batch_lba + (uae_u32)got;
            } else {
                cd_prefetch_error = 1;
            }
        }
        cd_prefetch_active = 0;
        if (cd_audio_closing) {
            if (cd_prefetch_file) {
                fclose(cd_prefetch_file);
                cd_prefetch_file = NULL;
                cd_prefetch_file_index = -1;
            }
            pthread_cond_broadcast(&cd_prefetch_done_cond);
        }
    }
    return NULL;
}

static void ensure_cd_prefetch_thread_locked(void)
{
    if (cd_prefetch_started) return;
    pthread_t tid;
    if (pthread_create(&tid, NULL, cd_prefetch_thread_proc, NULL) == 0) {
        pthread_detach(tid);
        cd_prefetch_started = 1;
    }
}

static int read_track_raw_cpu(struct cdrom_track_entry *track, uae_u32 lba, uae_u8 *buffer)
{
    FILE *file;
    long offset;
    size_t read_bytes;

    if (!track || !buffer || lba < track->start_lba || lba >= track->end_lba)
        return 0;

    if (lba < track->index1_lba) {
        memset(buffer, 0, 2352);
        return 1;
    }

    if (cd_chd) {
        int ok;
        pthread_mutex_lock(&cd_chd_mutex);
        ok = read_chd_sector_locked(track, lba, buffer);
        pthread_mutex_unlock(&cd_chd_mutex);
        return ok;
    }

    if (track->audio) {
        file = fopen(cd_files[track->file_index].path, "rb");
        if (!file) return 0;
        offset = track->file_offset + (long)track->wav_data_offset + (long)(lba - track->index1_lba) * track->sector_size;
        if (fseek(file, offset, SEEK_SET) != 0) {
            fclose(file);
            return 0;
        }
        read_bytes = fread(buffer, 1, 2352, file);
        fclose(file);
        return read_bytes == 2352;
    }

    if (track->file_index == 0 && cd_file != NULL) {
        file = cd_file;
    } else {
        file = fopen(cd_files[track->file_index].path, "rb");
        if (!file) return 0;
    }
    offset = track->file_offset + (long)(lba - track->index1_lba) * track->sector_size;
    if (fseek(file, offset, SEEK_SET) != 0) {
        if (file != cd_file) fclose(file);
        return 0;
    }
    if (track->sector_size == 2352) {
        read_bytes = fread(buffer, 1, 2352, file);
    } else {
        static const uae_u8 sync_hdr[12] = { 0x00, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x00 };
        uae_u32 msf = lba + 150;
        memcpy(buffer, sync_hdr, 12);
        buffer[12] = to_bcd((int)(msf / (60 * 75)));
        buffer[13] = to_bcd((int)((msf / 75) % 60));
        buffer[14] = to_bcd((int)(msf % 75));
        buffer[15] = 1;
        read_bytes = fread(buffer + 16, 1, 2048, file);
        memset(buffer + 16 + 2048, 0, 2352 - (16 + 2048));
    }
    if (file != cd_file) fclose(file);
    return track->sector_size == 2352 ? read_bytes == 2352 : read_bytes == 2048;
}

static void clear_disc_list(void)
{
    cd_disc_count = 0;
    cd_disc_current = -1;
}

static void close_image_data(void)
{
    pthread_mutex_lock(&cd_state_mutex);
    cd_audio_closing = 1;
    cdrom_audio_stop_state_locked();
    cd_disc_gen++;
    pthread_cond_broadcast(&cd_prefetch_cond);
    while (cd_prefetch_active) {
        pthread_cond_wait(&cd_prefetch_done_cond, &cd_state_mutex);
    }
    if (cd_prefetch_file) {
        fclose(cd_prefetch_file);
        cd_prefetch_file = NULL;
        cd_prefetch_file_index = -1;
    }

    pthread_mutex_lock(&cd_chd_mutex);
    if (cd_chd) {
        chd_close(cd_chd);
        cd_chd = NULL;
    }
    if (chd_hunk_buffer) {
        free(chd_hunk_buffer);
        chd_hunk_buffer = NULL;
    }
    chd_cached_hunk = -1;
    chd_frames_per_hunk = 0;
    chd_unit_bytes = 0;
    pthread_mutex_unlock(&cd_chd_mutex);

    if (cd_file) {
        fclose(cd_file);
        cd_file = NULL;
    }
    cd_file_count = 0;
    cd_track_count = 0;
    cd_total_sectors = 0;
    cd_last_lba = 0;
    cd_audio_closing = 0;
    pthread_mutex_unlock(&cd_state_mutex);
}

static int open_image_file(const char *path)
{
    int i;

    if (has_extension(path, ".chd")) {
        if (!open_chd(path))
            return 0;
    } else if (has_extension(path, ".cue")) {
        if (!open_cue(path))
            return 0;
    } else if (!open_plain_image(path)) {
        return 0;
    }

    cd_total_sectors = 0;
    for (i = 0; i < cd_track_count; i++) {
        if (cd_tracks[i].end_lba > cd_total_sectors)
            cd_total_sectors = cd_tracks[i].end_lba;
    }
    return cd_total_sectors > 0;
}

static int open_disc(int index)
{
    if (index < 0 || index >= cd_disc_count)
        return 0;

    close_image_data();
    if (!open_image_file(cd_disc_paths[index])) {
        close_image_data();
        return 0;
    }
    cd_disc_current = index;
    write_log("[CDROM] disc %d/%d opened name=%s image=%s tracks=%d sectors=%u\n",
        index + 1, cd_disc_count, current_cd_image, cd_disc_paths[index],
        cd_track_count, cd_total_sectors);
    return 1;
}

static int load_m3u_list(const char *m3u_path)
{
    FILE *m3u;
    char directory[512];
    char line[512];

    clear_disc_list();
    m3u = fopen(m3u_path, "rb");
    if (!m3u) return 0;
    get_directory(m3u_path, directory, sizeof(directory));

    while (cd_disc_count < CDROM_MAX_DISCS && fgets(line, sizeof(line), m3u)) {
        char *entry = line;
        char resolved[512];

        if (cd_disc_count == 0 && (unsigned char)entry[0] == 0xef &&
            (unsigned char)entry[1] == 0xbb && (unsigned char)entry[2] == 0xbf)
            entry += 3;
        trim_line(entry);
        if (entry[0] == '\0' || entry[0] == '#' || entry[0] == ';')
            continue;
        if (!resolve_cd_member_path(directory, entry, resolved, sizeof(resolved)))
            continue;
        strncpy(cd_disc_paths[cd_disc_count], resolved, sizeof(cd_disc_paths[cd_disc_count]) - 1);
        cd_disc_paths[cd_disc_count][sizeof(cd_disc_paths[cd_disc_count]) - 1] = '\0';
        cd_disc_count++;
    }
    fclose(m3u);
    return cd_disc_count;
}

int cdrom_open_image(const char *path)
{
    cdrom_close_image();
    write_log("[CDROM] open path=%s\n", path ? path : "(null)");
    if (!path || path[0] == '\0') return 0;

    if (has_extension(path, ".m3u")) {
        if (load_m3u_list(path) <= 0)
            return 0;
    } else {
        strncpy(cd_disc_paths[0], path, sizeof(cd_disc_paths[0]) - 1);
        cd_disc_paths[0][sizeof(cd_disc_paths[0]) - 1] = '\0';
        cd_disc_count = 1;
    }

    strncpy(current_cd_image, path, sizeof(current_cd_image) - 1);
    current_cd_image[sizeof(current_cd_image) - 1] = '\0';

    if (!open_disc(0)) {
        cdrom_close_image();
        return 0;
    }

    cdrom_is_inserted = 1;
    write_log("[CDROM] opened tracks=%d sectors=%u inserted=%d image=%s\n",
        cd_track_count, cd_total_sectors, cdrom_is_inserted, current_cd_image);
    return cdrom_is_inserted;
}

int cdrom_get_disc_count(void)
{
    return cd_disc_count;
}

int cdrom_get_current_disc(void)
{
    return cd_disc_current;
}

const char *cdrom_get_disc_path(int index)
{
    if (index < 0 || index >= cd_disc_count)
        return NULL;
    return cd_disc_paths[index];
}

int cdrom_select_disc(int index)
{
    if (cd_disc_count <= 0)
        return 0;
    index = ((index % cd_disc_count) + cd_disc_count) % cd_disc_count;
    if (index == cd_disc_current)
        return 1;
    return open_disc(index);
}

void cdrom_close_image(void)
{
    if (current_cd_image[0] != '\0')
        write_log("[CDROM] close image=%s\n", current_cd_image);
    close_image_data();
    clear_disc_list();
    current_cd_image[0] = '\0';
    cdrom_is_inserted = 0;
}

int cdrom_read_raw_sector(uae_u32 lba, uae_u8 *buffer)
{
    if (!__atomic_load_n(&cd_audio_playing, __ATOMIC_RELAXED))
        cd_last_lba = lba;
    return read_track_raw_cpu(find_track(lba), lba, buffer);
}

int cdrom_read_sector(uae_u32 lba, uae_u8 *buffer)
{
    struct cdrom_track_entry *track = find_track(lba);
    if (!track || track->audio) return 0;
    if (!buffer) return 0;
    if (lba < track->index1_lba || lba >= track->end_lba) return 0;
    gui_data.cdled = HDLED_READ;

    if (cd_chd) {
        pthread_mutex_lock(&cd_chd_mutex);
        if (!__atomic_load_n(&cd_audio_playing, __ATOMIC_RELAXED))
            cd_last_lba = lba;
        if (!cd_chd) {
            pthread_mutex_unlock(&cd_chd_mutex);
            return 0;
        }
        uint32_t chd_frame_no = (uint32_t)track->file_offset + (lba - track->index1_lba);
        uint32_t hunk_no = chd_frame_no / chd_frames_per_hunk;
        uint32_t frame_in_hunk = chd_frame_no % chd_frames_per_hunk;
        if (chd_cached_hunk != (int)hunk_no) {
            if (chd_read(cd_chd, hunk_no, chd_hunk_buffer) != CHDERR_NONE) {
                chd_cached_hunk = -1;
                pthread_mutex_unlock(&cd_chd_mutex);
                return 0;
            }
            chd_cached_hunk = (int)hunk_no;
        }
        const uint8_t *frame_ptr = chd_hunk_buffer + frame_in_hunk * chd_unit_bytes;
        if (track->sector_size == 2048) {
            memcpy(buffer, frame_ptr, 2048);
        } else {
            memcpy(buffer, frame_ptr + track->data_offset, 2048);
        }
        pthread_mutex_unlock(&cd_chd_mutex);
        return 1;
    }
    if (!__atomic_load_n(&cd_audio_playing, __ATOMIC_RELAXED))
        cd_last_lba = lba;
    if (track->sector_size == 2048) {
        FILE *file = (track->file_index == 0 && cd_file != NULL) ? cd_file : fopen(cd_files[track->file_index].path, "rb");
        long offset = track->file_offset + (long)(lba - track->index1_lba) * 2048;
        size_t bytes;
        if (!file) return 0;
        if (fseek(file, offset, SEEK_SET) != 0) {
            if (file != cd_file) fclose(file);
            return 0;
        }
        bytes = fread(buffer, 1, 2048, file);
        if (file != cd_file) fclose(file);
        return bytes == 2048;
    }
    uae_u8 raw_buf[2352];
    if (!cdrom_read_raw_sector(lba, raw_buf)) return 0;
    memcpy(buffer, raw_buf + track->data_offset, 2048);
    return 1;
}

uae_u32 cdrom_get_capacity(void)
{
    return cd_total_sectors;
}

int cdrom_get_track_count(void)
{
    return cd_track_count;
}

int cdrom_get_track_info(int index, CdromTrackInfo *info)
{
    if (!info || index < 0 || index >= cd_track_count) return 0;
    info->number = cd_tracks[index].number;
    info->audio = cd_tracks[index].audio;
    info->start_lba = cd_tracks[index].index1_lba;
    info->end_lba = cd_tracks[index].end_lba;
    return 1;
}

int cdrom_get_subcode(uae_u32 lba, uae_u8 *buffer)
{
    struct cdrom_track_entry *track = find_track(lba);
    int absolute;
    int relative;
    int minutes;
    int seconds;
    int frames;
    if (!track || !buffer) return 0;
    memset(buffer, 0, 13);
    buffer[0] = 0;
    buffer[1] = (uae_u8)(track->audio ? 0x01 : 0x41);
    buffer[2] = to_bcd(track->number);
    if (lba < track->index1_lba) {
        buffer[3] = 0;
        relative = (int)(track->index1_lba - lba);
    } else {
        buffer[3] = 1;
        relative = (int)(lba - track->index1_lba);
    }
    absolute = (int)lba + 150;
    minutes = relative / (60 * 75);
    seconds = (relative / 75) % 60;
    frames = relative % 75;
    buffer[4] = to_bcd(minutes);
    buffer[5] = to_bcd(seconds);
    buffer[6] = to_bcd(frames);
    buffer[7] = 0;
    minutes = absolute / (60 * 75);
    seconds = (absolute / 75) % 60;
    frames = absolute % 75;
    buffer[8] = to_bcd(minutes);
    buffer[9] = to_bcd(seconds);
    buffer[10] = to_bcd(frames);
    return 1;
}

int cdrom_is_audio_lba(uae_u32 lba)
{
    struct cdrom_track_entry *track = find_track(lba);
    return track && track->audio;
}

void cdrom_audio_start(uae_u32 start_lba, uae_u32 end_lba)
{
    pthread_mutex_lock(&cd_state_mutex);
    struct cdrom_track_entry *track = find_track(start_lba);
    if (track && !track->audio) {
        for (int i = 0; i < cd_track_count; i++) {
            if (cd_tracks[i].audio && cd_tracks[i].start_lba >= start_lba) {
                track = &cd_tracks[i];
                start_lba = track->index1_lba;
                break;
            }
        }
    }
    if (!track || !track->audio) {
        cdrom_audio_stop_state_locked();
        pthread_mutex_unlock(&cd_state_mutex);
        return;
    }
    if (end_lba <= start_lba)
        end_lba = track->end_lba;
    else if (end_lba > cd_total_sectors)
        end_lba = cd_total_sectors;
    cd_audio_start_lba = start_lba;
    cd_audio_end_lba = end_lba;
    cd_audio_phase = 0;
    cd_play_cursor_lba = start_lba;
    cd_read_cursor_lba = start_lba;
    cd_prefetch_error = 0;
    uae_u32 next_seq = cd_audio_seq + 1;
    if (next_seq == 0) next_seq = 1;
    __atomic_store_n(&cd_audio_seq, next_seq, __ATOMIC_RELEASE);
    __atomic_store_n(&cd_audio_paused, 0, __ATOMIC_RELEASE);
    __atomic_store_n(&cd_audio_playing, 1, __ATOMIC_RELEASE);
    cd_last_lba = start_lba;
    ensure_cd_prefetch_thread_locked();
    pthread_cond_signal(&cd_prefetch_cond);
    pthread_mutex_unlock(&cd_state_mutex);
}

void cdrom_audio_pause(int paused)
{
    pthread_mutex_lock(&cd_state_mutex);
    if (__atomic_load_n(&cd_audio_playing, __ATOMIC_RELAXED)) {
        __atomic_store_n(&cd_audio_paused, paused != 0, __ATOMIC_RELEASE);
        if (!paused)
            pthread_cond_signal(&cd_prefetch_cond);
    }
    pthread_mutex_unlock(&cd_state_mutex);
}

void cdrom_audio_stop(void)
{
    pthread_mutex_lock(&cd_state_mutex);
    cdrom_audio_stop_state_locked();
    pthread_mutex_unlock(&cd_state_mutex);
}

int cdrom_audio_is_playing(void)
{
    return __atomic_load_n(&cd_audio_playing, __ATOMIC_ACQUIRE) &&
           !__atomic_load_n(&cd_audio_paused, __ATOMIC_ACQUIRE);
}

int cdrom_audio_is_paused(void)
{
    return __atomic_load_n(&cd_audio_playing, __ATOMIC_ACQUIRE) &&
           __atomic_load_n(&cd_audio_paused, __ATOMIC_ACQUIRE);
}

uae_u32 cdrom_get_current_lba(void)
{
    pthread_mutex_lock(&cd_state_mutex);
    if (__atomic_load_n(&cd_audio_playing, __ATOMIC_RELAXED)) {
        uae_u32 source_frame = (uae_u32)(cd_audio_phase >> CDROM_AUDIO_PHASE_SHIFT);
        uae_u32 lba = cd_audio_start_lba + source_frame / CDROM_AUDIO_FRAMES_PER_SECTOR;
        if (lba > cd_audio_end_lba) lba = cd_audio_end_lba;
        cd_last_lba = lba;
        pthread_mutex_unlock(&cd_state_mutex);
        return lba;
    }
    uae_u32 last = cd_last_lba;
    pthread_mutex_unlock(&cd_state_mutex);
    return last;
}

void cdrom_audio_get_state64(uae_u32 *start_lba, uae_u32 *end_lba, uae_u64 *phase, int *playing, int *paused)
{
    pthread_mutex_lock(&cd_state_mutex);
    if (start_lba) *start_lba = cd_audio_start_lba;
    if (end_lba) *end_lba = cd_audio_end_lba;
    if (phase) *phase = cd_audio_phase;
    if (playing) *playing = __atomic_load_n(&cd_audio_playing, __ATOMIC_RELAXED);
    if (paused) *paused = __atomic_load_n(&cd_audio_paused, __ATOMIC_RELAXED);
    pthread_mutex_unlock(&cd_state_mutex);
}

void cdrom_audio_set_state64(uae_u32 start_lba, uae_u32 end_lba, uae_u64 phase, int playing, int paused)
{
    pthread_mutex_lock(&cd_state_mutex);
    cd_audio_start_lba = start_lba;
    cd_audio_end_lba = end_lba;
    cd_audio_phase = phase;
    uae_u64 source_frame = cd_audio_phase >> CDROM_AUDIO_PHASE_SHIFT;
    uae_u64 cur_lba64 = (uae_u64)start_lba + (source_frame / CDROM_AUDIO_FRAMES_PER_SECTOR);
    uae_u32 cur_lba = (cur_lba64 > (uae_u64)end_lba) ? end_lba : (uae_u32)cur_lba64;
    cd_play_cursor_lba = cur_lba;
    cd_read_cursor_lba = cur_lba;
    cd_last_lba = cur_lba;
    cd_prefetch_error = 0;
    uae_u32 next_seq = cd_audio_seq + 1;
    if (next_seq == 0) next_seq = 1;
    __atomic_store_n(&cd_audio_seq, next_seq, __ATOMIC_RELEASE);
    int active = (playing != 0 && cdrom_is_inserted && cur_lba < end_lba);
    __atomic_store_n(&cd_audio_paused, paused != 0, __ATOMIC_RELEASE);
    __atomic_store_n(&cd_audio_playing, active, __ATOMIC_RELEASE);
    if (active) {
        ensure_cd_prefetch_thread_locked();
        pthread_cond_signal(&cd_prefetch_cond);
    }
    pthread_mutex_unlock(&cd_state_mutex);
}

void cdrom_audio_get_state(uae_u32 *start_lba, uae_u32 *end_lba, uae_u32 *phase, int *playing, int *paused)
{
    uae_u64 phase64 = 0;
    cdrom_audio_get_state64(start_lba, end_lba, &phase64, playing, paused);
    if (phase) *phase = (uae_u32)phase64;
}

void cdrom_audio_set_state(uae_u32 start_lba, uae_u32 end_lba, uae_u32 phase, int playing, int paused)
{
    cdrom_audio_set_state64(start_lba, end_lba, (uae_u64)phase, playing, paused);
}

void cdrom_mix_audio(uae_s16 *samples, int frames, int channels, int output_rate)
{
    if (!samples || frames <= 0 || channels <= 0 || output_rate <= 0)
        return;
    if (!__atomic_load_n(&cd_audio_playing, __ATOMIC_ACQUIRE) ||
        __atomic_load_n(&cd_audio_paused, __ATOMIC_ACQUIRE))
        return;

    pthread_mutex_lock(&cd_state_mutex);
    if (cd_audio_closing ||
        !__atomic_load_n(&cd_audio_playing, __ATOMIC_RELAXED) ||
        __atomic_load_n(&cd_audio_paused, __ATOMIC_RELAXED)) {
        pthread_mutex_unlock(&cd_state_mutex);
        return;
    }

    uae_u32 seq = cd_audio_seq;
    uae_u32 increment = (uae_u32)(((uae_u64)44100 * CDROM_AUDIO_PHASE_ONE) / (uae_u32)output_rate);
    if (increment == 0) increment = 1;

    int i;
    for (i = 0; i < frames; i++) {
        uae_u32 source_frame = (uae_u32)(cd_audio_phase >> CDROM_AUDIO_PHASE_SHIFT);
        uae_u32 lba = cd_audio_start_lba + source_frame / CDROM_AUDIO_FRAMES_PER_SECTOR;
        int frame = (int)(source_frame % CDROM_AUDIO_FRAMES_PER_SECTOR);
        int frac = (int)((cd_audio_phase >> 8) & 0xff);
        if (lba >= cd_audio_end_lba) {
            __atomic_store_n(&cd_audio_playing, 0, __ATOMIC_RELEASE);
            break;
        }
        uae_u32 slot = lba & (CDROM_AUDIO_RING_SECTORS - 1);
        if (cd_ring_seq[slot] != seq || cd_ring_lba[slot] != lba) {
            if (cd_prefetch_error && lba >= cd_read_cursor_lba) {
                __atomic_store_n(&cd_audio_playing, 0, __ATOMIC_RELEASE);
            }
            break;
        }

        const uae_u8 *sec0 = cd_ring_data[slot];
        int offset = frame * 4;
        int l0 = (short)(sec0[offset] | (sec0[offset + 1] << 8));
        int r0 = (short)(sec0[offset + 2] | (sec0[offset + 3] << 8));
        int left = l0;
        int right = r0;
        if (frac != 0) {
            int l1 = l0;
            int r1 = r0;
            if (frame + 1 < CDROM_AUDIO_FRAMES_PER_SECTOR) {
                int off1 = offset + 4;
                l1 = (short)(sec0[off1] | (sec0[off1 + 1] << 8));
                r1 = (short)(sec0[off1 + 2] | (sec0[off1 + 3] << 8));
            } else if (lba + 1 < cd_audio_end_lba) {
                uae_u32 slot1 = (lba + 1) & (CDROM_AUDIO_RING_SECTORS - 1);
                if (cd_ring_seq[slot1] == seq && cd_ring_lba[slot1] == lba + 1) {
                    const uae_u8 *sec1 = cd_ring_data[slot1];
                    l1 = (short)(sec1[0] | (sec1[1] << 8));
                    r1 = (short)(sec1[2] | (sec1[3] << 8));
                }
            }
            left = l0 + (((l1 - l0) * frac) >> 8);
            right = r0 + (((r1 - r0) * frac) >> 8);
        }

        if (channels == 1) {
            int value = ((left + right) / 2) / 2;
            int mixed = samples[i] + value;
            if (mixed > 32767) mixed = 32767;
            if (mixed < -32768) mixed = -32768;
            samples[i] = (uae_s16)mixed;
        } else {
            int mixed_left = samples[i * channels] + left / 2;
            int mixed_right = samples[i * channels + 1] + right / 2;
            if (mixed_left > 32767) mixed_left = 32767;
            if (mixed_left < -32768) mixed_left = -32768;
            if (mixed_right > 32767) mixed_right = 32767;
            if (mixed_right < -32768) mixed_right = -32768;
            samples[i * channels] = (uae_s16)mixed_left;
            samples[i * channels + 1] = (uae_s16)mixed_right;
        }
        cd_audio_phase += increment;
        cd_play_cursor_lba = lba;
        cd_last_lba = lba;
    }

    if (__atomic_load_n(&cd_audio_playing, __ATOMIC_RELAXED) &&
        !cd_prefetch_error &&
        cd_read_cursor_lba < cd_audio_end_lba &&
        (cd_read_cursor_lba - cd_play_cursor_lba) < 96) {
        pthread_cond_signal(&cd_prefetch_cond);
    }
    pthread_mutex_unlock(&cd_state_mutex);
}
