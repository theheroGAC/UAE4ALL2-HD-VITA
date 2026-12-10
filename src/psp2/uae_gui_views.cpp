#ifdef __PSP2__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sysconfig.h"
#include "sysdeps.h"
#include "config.h"
#include "options.h"
#include "uae.h"
#include "sound.h"
#include "disk.h"
#include "memory-uae.h"
#include "custom.h"
#include "xwin.h"
#include "drawing.h"
#include "menu.h"
#include "menu_config.h"
#include "savestate.h"
#include "gui.h"
#include "cfgfile.h"
#include "cdrom.h"
#include "whdload_manager.h"
#include "hdf_manager.h"
#include "library_manager.h"
#include "midi_synth.h"
#include "cover_downloader.h"
#include "ftp_server.h"
#include "vita_updater.h"
#include <SDL_image.h>
#include <ctype.h>
#include <psp2/io/stat.h>
#include <psp2/io/dirent.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/rtc.h>

#include "uae_gui_vita.h"

extern char uae4all_image_file0[256];
extern char uae4all_image_file1[256];
extern char uae4all_image_file2[256];
extern char uae4all_image_file3[256];
extern char uae4all_hard_file0[256];
extern char uae4all_hard_file1[256];
extern char uae4all_hard_file2[256];
extern char uae4all_hard_file3[256];
extern char uae4all_hard_dir[256];
extern int uae4all_hard_file_ro[4];
extern int mainMenu_bootHD;
extern char currentDir[300];
extern char launchDir[300];
extern int mainMenu_drives;
extern int mainMenu_floppyspeed;
extern int mainMenu_CPU_model;
extern int mainMenu_chipset;
extern int mainMenu_chipMemory;
extern int mainMenu_slowMemory;
extern int mainMenu_fastMemory;
extern int kickstart;
extern int bReloadKickstart;
extern int uae4all_init_rom(const char *romfile);
extern void uae4all_rom_reinit(void);
extern const char *kickstarts_rom_names[];
extern const char *extended_rom_names[];
extern char romfile[256];
extern char extfile[256];
extern int mainMenu_shader;
extern int mainMenu_ntsc;
extern int mainMenu_showStatus;
extern int mainMenu_leftStickMouse;
extern int mainMenu_touchControls;
extern int mainMenu_autofire;
extern int mainMenu_autofireRate;
extern bool switch_autofire;
extern int mainMenu_pinballMode;
extern int moveY;
extern int mainMenu_soundStereo;
extern int mainMenu_soundStereoSep;
extern int mainMenu_diskSoundVolume;
extern void disk_sound_set_volume(int percent);
extern unsigned int sound_rate;
extern int saveMenu_n_savestate;
extern char *savestate_filename;
extern char *screenshot_filename;
extern int savestate_state;
extern int presetModeId;
extern int mainMenu_frameskip;
extern int mainMenu_floppyWriteProtect[4];
extern int mainMenu_cycleExact;
extern int mainMenu_joyPort;
extern int mainMenu_mouseEmulation;
extern int mainMenu_deadZone;
extern int mainMenu_scanlines;
extern int mainMenu_autosave;
extern int mainMenu_libraryAutoScan;
extern int mainMenu_cd32Remap;
extern int mainMenu_cd32Map[7];
extern char mainMenu_whdload_args[256];
extern void disk_set_write_protect(int num, int enabled);
extern int disk_get_write_protect(int num);
extern int mainMenu_cutLeft;
extern int mainMenu_cutRight;
extern int mainMenu_screenOffsetY;
extern int mainMenu_screenOffsetX;
extern int mainMenu_autoCrop;
extern int mainMenu_displayAuto;
extern int visibleAreaWidth;
extern int mainMenu_displayHires;
extern int mainMenu_case;
extern int emulating;
extern int kickstart_warning;
extern volatile int vita_screenshot_request;
extern int mainMenu_sound;
extern int mainMenu_CPU_speed;
extern int mainMenu_spriteCollisions;
extern int mainMenu_customControls;
extern int mainMenu_custom_currentlyEditingControllerNr;
extern int mainMenu_custom_controlSet;
extern int mainMenu_custom_up[MAX_NUM_CONTROLLERS];
extern int mainMenu_custom_down[MAX_NUM_CONTROLLERS];
extern int mainMenu_custom_left[MAX_NUM_CONTROLLERS];
extern int mainMenu_custom_right[MAX_NUM_CONTROLLERS];
extern int mainMenu_custom_stickup[MAX_NUM_CONTROLLERS];
extern int mainMenu_custom_stickdown[MAX_NUM_CONTROLLERS];
extern int mainMenu_custom_stickleft[MAX_NUM_CONTROLLERS];
extern int mainMenu_custom_stickright[MAX_NUM_CONTROLLERS];
extern int mainMenu_custom_A[MAX_NUM_CONTROLLERS];
extern int mainMenu_custom_B[MAX_NUM_CONTROLLERS];
extern int mainMenu_custom_X[MAX_NUM_CONTROLLERS];
extern int mainMenu_custom_Y[MAX_NUM_CONTROLLERS];
extern int mainMenu_custom_L[MAX_NUM_CONTROLLERS];
extern int mainMenu_custom_R[MAX_NUM_CONTROLLERS];
extern int mainMenu_customPreset_up[MAX_NUM_CUSTOM_PRESETS][MAX_NUM_CONTROLLERS];
extern int mainMenu_customPreset_down[MAX_NUM_CUSTOM_PRESETS][MAX_NUM_CONTROLLERS];
extern int mainMenu_customPreset_left[MAX_NUM_CUSTOM_PRESETS][MAX_NUM_CONTROLLERS];
extern int mainMenu_customPreset_right[MAX_NUM_CUSTOM_PRESETS][MAX_NUM_CONTROLLERS];
extern int mainMenu_customPreset_stickup[MAX_NUM_CUSTOM_PRESETS][MAX_NUM_CONTROLLERS];
extern int mainMenu_customPreset_stickdown[MAX_NUM_CUSTOM_PRESETS][MAX_NUM_CONTROLLERS];
extern int mainMenu_customPreset_stickleft[MAX_NUM_CUSTOM_PRESETS][MAX_NUM_CONTROLLERS];
extern int mainMenu_customPreset_stickright[MAX_NUM_CUSTOM_PRESETS][MAX_NUM_CONTROLLERS];
extern int mainMenu_customPreset_A[MAX_NUM_CUSTOM_PRESETS][MAX_NUM_CONTROLLERS];
extern int mainMenu_customPreset_B[MAX_NUM_CUSTOM_PRESETS][MAX_NUM_CONTROLLERS];
extern int mainMenu_customPreset_X[MAX_NUM_CUSTOM_PRESETS][MAX_NUM_CONTROLLERS];
extern int mainMenu_customPreset_Y[MAX_NUM_CUSTOM_PRESETS][MAX_NUM_CONTROLLERS];
extern int mainMenu_customPreset_L[MAX_NUM_CUSTOM_PRESETS][MAX_NUM_CONTROLLERS];
extern int mainMenu_customPreset_R[MAX_NUM_CUSTOM_PRESETS][MAX_NUM_CONTROLLERS];
extern int mainMenu_mouseMultiplier;
extern int mainMenu_vkbdLanguage;
extern int mainMenu_vkbdStyle;
extern int mainMenu_vkbdTransparency;
extern int mainMenu_vkbdPosition;
extern char config_load_filename[300];
extern char save_import_filename[300];
extern int saveconfig(int general);
extern const char *config_save_as_name;
extern void loadconfig(int general);
extern void SetDefaultMenuSettings(int general);
extern void remap_custom_controls(void);
extern void mapback_custom_controls(void);
extern void check_all_prefs(void);
extern void update_display(void);
extern void getChanges(void);
extern "C" char *kbdvita_get(char *title, const char *initial_text, int maxLen, int multiline);
extern "C" int kbdvita_start(char *title, const char *initial_text, int maxLen, int multiline);
extern void stateFilenameToThumbFilename(char *src, char *dst);
extern void make_savestate_filenames(char *save, char *thumb);
extern int vkbd_init(void);
extern void vkbd_quit(void);

typedef struct {
    int id;
    const char *name;
} CustomActionInfo;

static const CustomActionInfo s_custom_actions[] = {
    { 0, "None (Disabled)" },
    { -3, "Joy Fire 1 (Primary)" },
    { -4, "Joy Fire 2 (Secondary)" },
    { -5, "Joy UP (Jump)" },
    { -6, "Joy DOWN" },
    { -7, "Joy LEFT" },
    { -8, "Joy RIGHT" },
    { -1, "Mouse Left Click" },
    { -2, "Mouse Right Click" },
    { -25, "Slow Down Mouse (Hold)" },
    { -26, "Speed Up Mouse (Hold)" },
    { -27, "Quick Save State" },
    { -28, "Quick Load State" },
    { -30, "Turbo Mode (Toggle)" },
    { -31, "Turbo Mode (Hold)" },
    { -9, "Joy 2 UP" },
    { -10, "Joy 2 DOWN" },
    { -11, "Joy 2 LEFT" },
    { -12, "Joy 2 RIGHT" },
    { -13, "Joy 3 Fire 1" },
    { -14, "Joy 3 Fire 2" },
    { -15, "Joy 3 UP" },
    { -16, "Joy 3 DOWN" },
    { -17, "Joy 3 LEFT" },
    { -18, "Joy 3 RIGHT" },
    { -19, "Joy 4 Fire 1" },
    { -20, "Joy 4 Fire 2" },
    { -21, "Joy 4 UP" },
    { -22, "Joy 4 DOWN" },
    { -23, "Joy 4 LEFT" },
    { -24, "Joy 4 RIGHT" },
    { 23, "Amiga SPACE" },
    { 26, "Amiga RETURN" },
    { 27, "Amiga ESCAPE" },
    { 24, "Amiga BACKSPACE" },
    { 25, "Amiga TAB" },
    { 37, "Amiga HELP" },
    { 28, "Amiga DELETE" },
    { 29, "Amiga Left SHIFT" },
    { 30, "Amiga Right SHIFT" },
    { 31, "Amiga CAPS LOCK" },
    { 32, "Amiga CTRL" },
    { 33, "Amiga Left ALT" },
    { 34, "Amiga Right ALT" },
    { 35, "Amiga Left AMIGA" },
    { 36, "Amiga Right AMIGA" },
    { 1, "Amiga Arrow UP" },
    { 2, "Amiga Arrow DOWN" },
    { 3, "Amiga Arrow LEFT" },
    { 4, "Amiga Arrow RIGHT" },
    { 87, "Amiga F1" },
    { 88, "Amiga F2" },
    { 89, "Amiga F3" },
    { 90, "Amiga F4" },
    { 91, "Amiga F5" },
    { 92, "Amiga F6" },
    { 93, "Amiga F7" },
    { 94, "Amiga F8" },
    { 95, "Amiga F9" },
    { 96, "Amiga F10" },
    { 77, "Amiga 1" },
    { 78, "Amiga 2" },
    { 79, "Amiga 3" },
    { 80, "Amiga 4" },
    { 81, "Amiga 5" },
    { 82, "Amiga 6" },
    { 83, "Amiga 7" },
    { 84, "Amiga 8" },
    { 85, "Amiga 9" },
    { 86, "Amiga 0" },
    { 51, "Amiga A" },
    { 52, "Amiga B" },
    { 53, "Amiga C" },
    { 54, "Amiga D" },
    { 55, "Amiga E" },
    { 56, "Amiga F" },
    { 57, "Amiga G" },
    { 58, "Amiga H" },
    { 59, "Amiga I" },
    { 60, "Amiga J" },
    { 61, "Amiga K" },
    { 62, "Amiga L" },
    { 63, "Amiga M" },
    { 64, "Amiga N" },
    { 65, "Amiga O" },
    { 66, "Amiga P" },
    { 67, "Amiga Q" },
    { 68, "Amiga R" },
    { 69, "Amiga S" },
    { 70, "Amiga T" },
    { 71, "Amiga U" },
    { 72, "Amiga V" },
    { 73, "Amiga W" },
    { 74, "Amiga X" },
    { 75, "Amiga Y" },
    { 76, "Amiga Z" },
    { 5, "Numpad 0" },
    { 6, "Numpad 1" },
    { 7, "Numpad 2" },
    { 8, "Numpad 3" },
    { 9, "Numpad 4" },
    { 10, "Numpad 5" },
    { 11, "Numpad 6" },
    { 12, "Numpad 7" },
    { 13, "Numpad 8" },
    { 14, "Numpad 9" },
    { 15, "Numpad ENTER" },
    { 16, "Numpad /" },
    { 17, "Numpad *" },
    { 18, "Numpad -" },
    { 19, "Numpad +" },
    { 20, "Numpad DEL" },
    { 21, "Numpad (" },
    { 22, "Numpad )" },
    { 38, "Amiga [" },
    { 39, "Amiga ]" },
    { 40, "Amiga ;" },
    { 41, "Amiga ," },
    { 42, "Amiga ." },
    { 43, "Amiga /" },
    { 44, "Amiga \\" },
    { 45, "Amiga '" },
    { 46, "Amiga #" },
    { 47, "Amiga <>" },
    { 48, "Amiga `" },
    { 49, "Amiga -" },
    { 50, "Amiga =" }
};

static const int s_num_custom_actions = sizeof(s_custom_actions) / sizeof(s_custom_actions[0]);

static const char *vita_get_custom_action_name(int action_id)
{
    for (int i = 0; i < s_num_custom_actions; i++) {
        if (s_custom_actions[i].id == action_id)
            return s_custom_actions[i].name;
    }
    return "Custom / None";
}

static int vita_cycle_custom_action(int current_id, int direction)
{
    int current_idx = 0;
    for (int i = 0; i < s_num_custom_actions; i++) {
        if (s_custom_actions[i].id == current_id) {
            current_idx = i;
            break;
        }
    }
    current_idx = (current_idx + direction + s_num_custom_actions) % s_num_custom_actions;
    return s_custom_actions[current_idx].id;
}
static const char *vita_cd32_source_name(int src)
{
    if (src == 0) return "SQUARE";
    if (src == 1) return "CIRCLE";
    if (src == 2) return "CROSS";
    if (src == 3) return "TRIANGLE";
    if (src == 4) return "L";
    if (src == 5) return "R";
    if (src == 6) return "SELECT";
    return "START";
}
static int vita_cd32_cycle_source(int cur, int dir)
{
    return (cur + dir + 8) % 8;
}

static bool vita_copy_file(const char *src_path, const char *dst_path)
{
    if (!src_path || !dst_path || src_path[0] == '\0' || dst_path[0] == '\0') return false;
    FILE *src = fopen(src_path, "rb");
    if (!src) return false;
    FILE *dst = fopen(dst_path, "wb");
    if (!dst) {
        fclose(src);
        return false;
    }
    char buf[8192];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), src)) > 0) {
        fwrite(buf, 1, n, dst);
    }
    fclose(src);
    fclose(dst);
    return true;
}

static void copy_drive_path(char *destination, const char *source)
{
    if (!destination) return;
    if (!source) {
        destination[0] = '\0';
        return;
    }
    strncpy(destination, source, 255);
    destination[255] = '\0';
}

static const char *get_filename_only(const char *path)
{
    if (!path || path[0] == '\0') return "Empty (Press X to insert)";
    const char *p = strrchr(path, '/');
    if (p) return p + 1;
    p = strrchr(path, '\\');
    if (p) return p + 1;
    return path;
}

static int vita_load_kickstart(const char *path)
{
    if (uae4all_init_rom(path) == -1) {
        kickstart_warning = 1;
        write_log("[VITA] Kickstart load failed: %s\n", path ? path : "");
        vita_show_kickstart_missing_box("The selected Kickstart ROM could not be opened.", path ? path : "ROM unreadable", -1);
        return 0;
    }
    kickstart_warning = 0;
    write_log("[VITA] Kickstart loaded: %s\n", path ? path : "");
    return 1;
}

static const char *vita_kickstart_aliases[KICKSTART_ROM_COUNT][16] = {
    { "kick12.rom", "kick33180.A500", "amiga-os-120.rom", "kick1.2.rom", NULL },
    { "kick13.rom", "kick34005.A500", "amiga-os-130.rom", "kick1.3.rom", NULL },
    { "kick20.rom", "kick37175.A500", "amiga-os-204.rom", "kick204.rom", "kick2.04.rom", NULL },
    { "kick31.rom", "kick40068.A1200", "amiga-os-310-a1200.rom", "kick3.1.rom", NULL },
    { "kickcustom.rom", "custom.rom", "kick32.rom", "kick322.rom", "kick47102.A1200", "kick47102.A500", "kick3.2.rom", "kick3.2.2.rom", "diagrom.rom", NULL },
    { "aros-amiga-m68k-rom.bin", "aros.rom", NULL },
    { "kick40060.CD32", "kick40060.cd32", "kick40060.CD32.rom", "kick40060.rom", "amiga-os-310-cd32.rom", "kick31cd32.rom", "cd32.rom", "Kickstart-v3.1-rev40.60-1993-Commodore-CD32.rom", "Kickstart v3.1 rev 40.60 (1993)(Commodore)(CD32).rom", "CD32 ROM r40.60 (1993)(Commodore)(CD32).rom", "CD32-ROM-r40.60-1993-Commodore-CD32.rom", NULL },
    { "kick31034.A1000", "amiga-os-110-ntsc.rom", NULL },
    { "kick32034.A1000", "amiga-os-110-pal.rom", NULL },
    { "kick33180.A500", "amiga-os-120.rom", "kick12.rom", "kick1.2.rom", NULL },
    { "kick37175.A500", "amiga-os-204.rom", "kick20.rom", "kick204.rom", NULL },
    { "kick37350.A600", "amiga-os-205-a600.rom", "kick205.rom", "kick2.05.rom", "kick600.rom", "kick20.rom", NULL },
    { "kick40063.A600", "amiga-os-310-a600.rom", "kick31.rom", "kick40068.A1200", NULL },
    { "kick39106.A1200", "amiga-os-300-a1200.rom", "kick30.rom", "kick3.0.rom", NULL },
    { "kick40068.A1200", "amiga-os-310-a1200.rom", "kick31.rom", "kick3.1.rom", NULL },
    { "kick39106.A4000", "amiga-os-300-a4000.rom", "kick30.rom", NULL },
    { "kick40068.A4000", "amiga-os-310-a4000.rom", "kick31.rom", NULL },
    { "kick13.rom", "amiga-os-130.rom", "kick34005.A500", "kick1.3.rom", NULL }
};

static const char *vita_extended_rom_aliases[KICKSTART_ROM_COUNT][16] = {
    { NULL },
    { NULL },
    { NULL },
    { NULL },
    { NULL },
    { "aros-amiga-m68k-ext.bin", "aros-ext.bin", NULL },
    { "kick40060.CD32.ext", "kick40060.cd32.ext", "kick40060.CD32.ext.rom", "kick40060.ext", "amiga-os-310-cd32-ext.rom", "cd32.ext", "cd32_ext.rom", "cd32ext.rom", "kick31cd32.ext", "CD32 Extended-ROM r40.60 (1993)(Commodore)(CD32).rom", "CD32 Extended-ROM rev 40.60 (1993)(Commodore)(CD32).rom", "CD32-Extended-ROM-r40.60-1993-Commodore-CD32.rom", "CD32 Extended-ROM r40.60 (1993)(Commodore)(CD32)[!].rom", NULL },
    { NULL },
    { NULL },
    { NULL },
    { NULL },
    { NULL },
    { NULL },
    { NULL },
    { NULL },
    { NULL },
    { NULL },
    { "kick34005.CDTV", "amiga-os-130-cdtv-ext.rom", "amiga-os-130-cdtv.rom", "cdtv.rom", NULL }
};

static int vita_find_rom_in_dir(const char *dir, const char * const *aliases, const char *fallback_name, char *out, size_t out_size)
{
    char candidate[300];
    for (int i = 0; i < 16 && aliases[i]; i++) {
        snprintf(candidate, sizeof(candidate), "%s/%s", dir, aliases[i]);
        FILE *f = fopen(candidate, "rb");
        if (f) {
            fclose(f);
            snprintf(out, out_size, "%s", candidate);
            return 1;
        }
    }
    if (fallback_name && fallback_name[0] != '\0') {
        snprintf(candidate, sizeof(candidate), "%s/%s", dir, fallback_name);
        FILE *f = fopen(candidate, "rb");
        if (f) {
            fclose(f);
            snprintf(out, out_size, "%s", candidate);
            return 1;
        }
    }

    SceUID dfd = sceIoDopen(dir);
    if (dfd < 0)
        return 0;

    SceIoDirent entry;
    while (sceIoDread(dfd, &entry) > 0) {
        if (entry.d_name[0] == '.')
            continue;
        for (int i = 0; i < 16 && aliases[i]; i++) {
            if (strcasecmp(entry.d_name, aliases[i]) == 0) {
                snprintf(out, out_size, "%s/%s", dir, entry.d_name);
                sceIoDclose(dfd);
                return 1;
            }
        }
        if (fallback_name && fallback_name[0] != '\0' && strcasecmp(entry.d_name, fallback_name) == 0) {
            snprintf(out, out_size, "%s/%s", dir, entry.d_name);
            sceIoDclose(dfd);
            return 1;
        }
    }
    sceIoDclose(dfd);
    return 0;
}

static int vita_find_rom_anywhere(const char * const *aliases, const char *fallback_name, char *out, size_t out_size)
{
    static const char *subdirs[] = { "kickstarts", "kick", "kickstart", "bios", "roms", "" };
    const char *roots[4];
    int root_count = 0;

    if (launchDir[0] != '\0')
        roots[root_count++] = launchDir;
    if (launchDir[0] == '\0' || strcasecmp(launchDir, "ux0:/data/uae4all") != 0)
        roots[root_count++] = "ux0:/data/uae4all";
    roots[root_count++] = "uma0:/data/uae4all";

    for (int r = 0; r < root_count; r++) {
        for (int s = 0; s < 6; s++) {
            char dir[300];
            if (subdirs[s][0] != '\0')
                snprintf(dir, sizeof(dir), "%s/%s", roots[r], subdirs[s]);
            else
                snprintf(dir, sizeof(dir), "%s", roots[r]);
            if (vita_find_rom_in_dir(dir, aliases, fallback_name, out, out_size))
                return 1;
        }

        SceUID dfd = sceIoDopen(roots[r]);
        if (dfd >= 0) {
            SceIoDirent entry;
            while (sceIoDread(dfd, &entry) > 0) {
                if (entry.d_name[0] == '.')
                    continue;
                int match_sub = 0;
                for (int s = 0; s < 5; s++) {
                    if (strcasecmp(entry.d_name, subdirs[s]) == 0 && strcmp(entry.d_name, subdirs[s]) != 0) {
                        match_sub = 1;
                        break;
                    }
                }
                if (match_sub) {
                    char dir[300];
                    snprintf(dir, sizeof(dir), "%s/%s", roots[r], entry.d_name);
                    if (vita_find_rom_in_dir(dir, aliases, fallback_name, out, out_size)) {
                        sceIoDclose(dfd);
                        return 1;
                    }
                }
            }
            sceIoDclose(dfd);
        }
    }
    return 0;
}

static int vita_probe_kickstart_files(int index, char *rom_out, size_t rom_size, char *ext_out, size_t ext_size, int *has_cd32_ext)
{
    int found = 0;
    int ext_found = 0;
    if (rom_out && rom_size > 0) rom_out[0] = '\0';
    if (ext_out && ext_size > 0) ext_out[0] = '\0';
    if (has_cd32_ext) *has_cd32_ext = 0;

    if (index < 0 || index >= KICKSTART_ROM_COUNT)
        return 0;

    found = vita_find_rom_anywhere(vita_kickstart_aliases[index], kickstarts_rom_names[index], rom_out, rom_size);
    if (!found && rom_out && rom_size > 0)
        snprintf(rom_out, rom_size, "%s/kickstarts/%s", launchDir[0] ? launchDir : "ux0:/data/uae4all", kickstarts_rom_names[index]);

    if (extended_rom_names[index][0] != '\0') {
        ext_found = vita_find_rom_anywhere(vita_extended_rom_aliases[index], extended_rom_names[index], ext_out, ext_size);
        if (!ext_found && ext_out && ext_size > 0)
            snprintf(ext_out, ext_size, "%s/kickstarts/%s", launchDir[0] ? launchDir : "ux0:/data/uae4all", extended_rom_names[index]);
    }

    if (index == 6 && found) {
        int cd32_ext_ok = ext_found;
        if (!cd32_ext_ok && rom_out && rom_out[0] != '\0') {
            FILE *fr = fopen(rom_out, "rb");
            if (fr) {
                fseek(fr, 0, SEEK_END);
                long rsz = ftell(fr);
                fclose(fr);
                if (rsz >= 1000000L)
                    cd32_ext_ok = 1;
            }
        }
        if (has_cd32_ext) *has_cd32_ext = cd32_ext_ok;
    }

    return found;
}

int vita_set_kickstart(int index, int load_rom)
{
    if (index < 0 || index >= KICKSTART_ROM_COUNT)
        return 0;

    int cd32_ext_ok = 0;
    int found = vita_probe_kickstart_files(index, romfile, sizeof(romfile), extfile, sizeof(extfile), &cd32_ext_ok);

    if (!found) {
        kickstart_warning = 1;
        write_log("[VITA] Kickstart unavailable: %s\n", romfile);
        return 0;
    }

    if (index == 6 && !cd32_ext_ok) {
        kickstart_warning = 1;
        write_log("[VITA] CD32 Extended ROM missing (extfile=%s, romfile=%s)\n", extfile, romfile);
        return 0;
    }

    if (load_rom)
        return vita_load_kickstart(romfile);
    uae4all_rom_reinit();
    kickstart_warning = 0;
    return 1;
}

int vita_kickstart_available(int index)
{
    char rom_tmp[256];
    char ext_tmp[256];
    int cd32_ext_ok = 0;
    if (!vita_probe_kickstart_files(index, rom_tmp, sizeof(rom_tmp), ext_tmp, sizeof(ext_tmp), &cd32_ext_ok))
        return 0;
    if (index == 6 && !cd32_ext_ok)
        return 0;
    return 1;
}

int vita_kickstart_ready(void)
{
    if (kickstart == 6) {
        return vita_kickstart_available(6);
    }
    if (romfile[0] != '\0') {
        FILE *file = fopen(romfile, "rb");
        if (file) {
            fclose(file);
            return 1;
        }
    }
    return vita_kickstart_available(kickstart);
}

static int vita_preset_kickstart(int media_type)
{
    switch (media_type) {
    case 0:
        if (vita_kickstart_available(1))  return 1;
        if (vita_kickstart_available(17)) return 17;
        if (vita_kickstart_available(0))  return 0;
        if (vita_kickstart_available(9))  return 9;
        if (vita_kickstart_available(2))  return 2;
        if (vita_kickstart_available(10)) return 10;
        if (vita_kickstart_available(11)) return 11;
        if (vita_kickstart_available(12)) return 12;
        if (vita_kickstart_available(3))  return 3;
        if (vita_kickstart_available(14)) return 14;
        if (vita_kickstart_available(13)) return 13;
        if (vita_kickstart_available(15)) return 15;
        if (vita_kickstart_available(16)) return 16;
        for (int i = 0; i < KICKSTART_ROM_COUNT; i++) {
            if (vita_kickstart_available(i)) return i;
        }
        return 1;
    case 1:
    case 2:
        if (vita_kickstart_available(3))  return 3;
        if (vita_kickstart_available(14)) return 14;
        if (vita_kickstart_available(12)) return 12;
        if (vita_kickstart_available(16)) return 16;
        if (vita_kickstart_available(13)) return 13;
        if (vita_kickstart_available(15)) return 15;
        if (vita_kickstart_available(2))  return 2;
        if (vita_kickstart_available(1))  return 1;
        for (int i = 0; i < KICKSTART_ROM_COUNT; i++) {
            if (vita_kickstart_available(i)) return i;
        }
        return 3;
    case 3:
        return 6;
    default:
        return -1;
    }
}

int vita_apply_media_preset(int media_type)
{
    int target_ks = vita_preset_kickstart(media_type);
    if (target_ks < 0)
        return 0;

    ApplyAutomaticGamePreset(media_type);
    kickstart = target_ks;
    if (kickstart == 3 || kickstart == 13 || kickstart == 14 || kickstart == 15 || kickstart == 16) {
        mainMenu_CPU_model = 1;
        mainMenu_chipset = 2 | 0x100;
        UpdateCPUModelSettings();
        UpdateChipsetSettings();
    }
    if (!vita_set_kickstart(kickstart, 0))
        return 0;
    return 1;
}

static int vita_try_load_media_config(int media_type)
{
    if (!has_media_config(media_type))
        return 0;

    char cd_backup[256] = "";
    if (media_type == 3 && current_cd_image[0] != '\0') {
        strncpy(cd_backup, current_cd_image, sizeof(cd_backup) - 1);
        cd_backup[sizeof(cd_backup) - 1] = '\0';
    }

    if (media_type == 0) loadconfig(0);
    else if (media_type == 1) loadconfig(2);
    else if (media_type == 2) loadconfig(4);
    else if (media_type == 3) {
        loadconfig(6);
        if (cd_backup[0] != '\0' && (!cdrom_is_inserted || strcasecmp(current_cd_image, cd_backup) != 0))
            cdrom_open_image(cd_backup);
    }
    return 1;
}

void vita_view_floppy(VitaInputState *input, int *selected_item)
{
    static bool s_swap_active = false;
    static int s_circle_cooldown = 0;
    if (s_circle_cooldown > 0)
        s_circle_cooldown--;
    for (int i = 0; i < 4; i++)
        disk_set_write_protect(i, mainMenu_floppyWriteProtect[i]);
    const int total_items = 7;
    if (*selected_item < 0) *selected_item = 0;
    if (*selected_item >= total_items) *selected_item = total_items - 1;

    if (input->pressed & SCE_CTRL_UP) {
        (*selected_item)--;
        if (*selected_item < 0) *selected_item = total_items - 1;
    }
    if (input->pressed & SCE_CTRL_DOWN) {
        (*selected_item)++;
        if (*selected_item >= total_items) *selected_item = 0;
    }

    if (input->pressed & SCE_CTRL_CROSS) {
        if (*selected_item >= 0 && *selected_item < 4) {
            if (mainMenu_drives < *selected_item + 1)
                mainMenu_drives = *selected_item + 1;

            char new_file[512];
            new_file[0] = '\0';
            int res = vita_gui_run_browser(new_file, currentDir, *selected_item);
            input->pressed = 0;
            s_circle_cooldown = 3;
            if (res == 1) {
                if (*selected_item == 0) {
                    copy_drive_path(uae4all_image_file0, new_file);
                    if (!emulating && !vita_try_load_media_config(0))
                        vita_set_launch_media(0);
                }
                if (*selected_item == 1) copy_drive_path(uae4all_image_file1, new_file);
                if (*selected_item == 2) copy_drive_path(uae4all_image_file2, new_file);
                if (*selected_item == 3) copy_drive_path(uae4all_image_file3, new_file);
                gui_update();
            } else if (res == 2) {
                if (*selected_item == 0) uae4all_image_file0[0] = '\0';
                if (*selected_item == 1) uae4all_image_file1[0] = '\0';
                if (*selected_item == 2) uae4all_image_file2[0] = '\0';
                if (*selected_item == 3) uae4all_image_file3[0] = '\0';
                gui_update();
            }
        } else if (*selected_item == 6) {
            char temp[256];
            strncpy(temp, uae4all_image_file0, 255); temp[255] = '\0';
            strncpy(uae4all_image_file0, uae4all_image_file1, 255); uae4all_image_file0[255] = '\0';
            strncpy(uae4all_image_file1, temp, 255); uae4all_image_file1[255] = '\0';
            s_swap_active = !s_swap_active;
            gui_update();
        } else if (*selected_item == 4) {
            if (mainMenu_floppyspeed == 100) mainMenu_floppyspeed = 200;
            else if (mainMenu_floppyspeed == 200) mainMenu_floppyspeed = 400;
            else if (mainMenu_floppyspeed == 400) mainMenu_floppyspeed = 800;
            else mainMenu_floppyspeed = 100;
        } else if (*selected_item == 5) {
            uae4all_image_file0[0] = '\0';
            uae4all_image_file1[0] = '\0';
            uae4all_image_file2[0] = '\0';
            uae4all_image_file3[0] = '\0';
            gui_update();
        }
    }

    if (input->pressed & SCE_CTRL_TRIANGLE) {
        if (*selected_item == 0) uae4all_image_file0[0] = '\0';
        if (*selected_item == 1) uae4all_image_file1[0] = '\0';
        if (*selected_item == 2) uae4all_image_file2[0] = '\0';
        if (*selected_item == 3) uae4all_image_file3[0] = '\0';
        gui_update();
    }

    if ((input->pressed & SCE_CTRL_CIRCLE) && s_circle_cooldown == 0) {
        if (*selected_item >= 0 && *selected_item <= 3) {
            mainMenu_floppyWriteProtect[*selected_item] = !mainMenu_floppyWriteProtect[*selected_item];
            disk_set_write_protect(*selected_item, mainMenu_floppyWriteProtect[*selected_item]);
        }
    }

    if (input->pressed & SCE_CTRL_SQUARE) {
        vita_prepare_floppy_media(1);
        bReloadKickstart = 1;
        mainMenu_case = MAIN_MENU_CASE_RUN;
    }

    float card_x = 20.0f;
    float card_w = VITA_SCREEN_W - 40.0f;
    const float start_y = VITA_LIST_START_Y;
    float slot_h = 56.0f;

    char *drive_files[4] = { uae4all_image_file0, uae4all_image_file1, uae4all_image_file2, uae4all_image_file3 };
    const char *drive_labels[4] = { "DF0: Internal Floppy Drive", "DF1: External Floppy Drive 1", "DF2: External Floppy Drive 2", "DF3: External Floppy Drive 3" };

    for (int i = 0; i < 4; i++) {
        float cy = start_y + (float)i * (slot_h + 8.0f);
        bool focused = (*selected_item == i);
        bool has_disk = (drive_files[i][0] != '\0');

        vita_draw_card(card_x, cy, card_w, slot_h, focused, has_disk);

        char drive_tag[8];
        snprintf(drive_tag, sizeof(drive_tag), "DF%d", i);
        vita_draw_badge(card_x + 14.0f, cy + 18.0f, drive_tag, has_disk ? VITA_COLOR_AMIGA_RED : RGBA8(40, 50, 70, 255), VITA_COLOR_TEXT_WHITE);

        vita_draw_text(card_x + 64.0f, cy + 10.0f, focused ? VITA_COLOR_TEXT_WHITE : VITA_COLOR_TEXT_MUTED, 0.85f, drive_labels[i]);

        char filename_buf[128];
        vita_truncate_text(get_filename_only(drive_files[i]), card_w - 200.0f, 1.00f, filename_buf, sizeof(filename_buf));
        unsigned int file_col = focused ? VITA_COLOR_TEXT_WHITE : (has_disk ? RGBA8(230, 240, 255, 255) : VITA_COLOR_TEXT_DIM);
        vita_draw_text(card_x + 64.0f, cy + 28.0f, file_col, 1.00f, filename_buf);

        vita_draw_led(card_x + card_w - 180.0f, cy + 18.0f, mainMenu_floppyWriteProtect[i] ? "PROT" : "RW", true, mainMenu_floppyWriteProtect[i] ? VITA_COLOR_AMIGA_RED : VITA_COLOR_AMIGA_GREEN);

        vita_draw_led(card_x + card_w - 110.0f, cy + 18.0f, has_disk ? "LOADED" : "EMPTY", has_disk, VITA_COLOR_AMIGA_ORANGE);
    }

    float spd_y = start_y + 4.0f * (slot_h + 8.0f);
    char spd_str[32];
    snprintf(spd_str, sizeof(spd_str), "%dx (%s)", mainMenu_floppyspeed / 100, (mainMenu_floppyspeed == 100) ? "1x Standard" : "Turbo");
    vita_draw_selector_item(card_x, spd_y, (card_w * 0.5f) - 6.0f, 44.0f, "Floppy Speed", spd_str, *selected_item == 4);

    vita_draw_button_item(card_x + (card_w * 0.5f) + 6.0f, spd_y, (card_w * 0.5f) - 6.0f, 44.0f, "Eject All Disks", NULL, "EJECT", *selected_item == 5, false);

    float swap_y = spd_y + 50.0f;
    vita_draw_switch_item(card_x, swap_y, card_w, 38.0f, "Swap DF0 / DF1", s_swap_active, *selected_item == 6);
}

static int s_hdf_mgr_slot = -1;
static int s_hdf_mgr_item = 0;
static int s_hdf_mgr_analyzed = 0;
static HdfInfo s_hdf_mgr_info;
static int s_hdf_mgr_creating = 0;
static int s_hdf_mgr_create_idx = 6;

static const int s_hdf_create_sizes[] = { 32, 50, 64, 100, 128, 200, 256, 500, 512, 1024, 2048, 4096, 5120, 6144, 7168, 8192 };
#define HDF_CREATE_SIZE_COUNT ((int)(sizeof(s_hdf_create_sizes) / sizeof(s_hdf_create_sizes[0])))

static void hdf_create_blank_into_slot(int slot)
{
    char path[512];
    int size_mb = s_hdf_create_sizes[s_hdf_mgr_create_idx];

    int n = 1;
    for (;;) {
        if (n == 1)
            snprintf(path, sizeof(path), "ux0:/data/uae4all/blank_%dMB.hdf", size_mb);
        else
            snprintf(path, sizeof(path), "ux0:/data/uae4all/blank_%dMB_%d.hdf", size_mb, n);
        FILE *test = fopen(path, "rb");
        if (!test)
            break;
        fclose(test);
        n++;
    }

    char err[256];
    err[0] = '\0';
    if (hdf_create_blank(path, (unsigned long)size_mb, err, sizeof(err)) != 0) {
        vita_show_message_box("HDF Creation Failed", err[0] ? err : "Unknown error", "OK (X)");
        return;
    }

    char *hdf_files[4] = { uae4all_hard_file0, uae4all_hard_file1, uae4all_hard_file2, uae4all_hard_file3 };
    strncpy(hdf_files[slot], path, 255);
    hdf_files[slot][255] = '\0';
    uae4all_hard_file_ro[slot] = 0;
    make_hard_file_cfg_line(hdf_files[slot]);
    mainMenu_whdload_game[0] = '\0';
    if (mainMenu_bootHD == 0)
        mainMenu_bootHD = 2;
    reset_hdConf();
    if (!vita_try_load_media_config(1))
        vita_set_launch_media(1);
    gui_update();

    char msg[320];
    snprintf(msg, sizeof(msg),
        "Blank %d MB HDF created and mounted in slot %d.\nFormat from Workbench (Icons -> Format Disk) or partition with HDToolBox.",
        size_mb, slot + 1);
    vita_show_message_box("Blank HDF Created", msg, "OK (X)");
}

void vita_view_hdf_manager(VitaInputState *input, int *selected_item)
{
    const int slot = s_hdf_mgr_slot;
    const int total_items = 5;

    char *hdf_files[4] = {
        uae4all_hard_file0, uae4all_hard_file1,
        uae4all_hard_file2, uae4all_hard_file3
    };

    if (slot < 0 || slot >= 4) {
        s_hdf_mgr_slot = -1;
        return;
    }

    if (!s_hdf_mgr_analyzed) {
        if (hdf_files[slot][0] == '\0') {
            memset(&s_hdf_mgr_info, 0, sizeof(s_hdf_mgr_info));
            s_hdf_mgr_info.valid = 0;
            strcpy(s_hdf_mgr_info.error, "No HDF mounted in this slot");
        } else {
            hdf_analyze(hdf_files[slot], &s_hdf_mgr_info);
        }
        s_hdf_mgr_analyzed = 1;
    }

    if (s_hdf_mgr_creating) {
        if (s_hdf_mgr_create_idx < 0) s_hdf_mgr_create_idx = 0;
        if (s_hdf_mgr_create_idx >= HDF_CREATE_SIZE_COUNT) s_hdf_mgr_create_idx = HDF_CREATE_SIZE_COUNT - 1;

        if (input->pressed & SCE_CTRL_UP) {
            if (s_hdf_mgr_create_idx >= 3) s_hdf_mgr_create_idx -= 3;
        }
        if (input->pressed & SCE_CTRL_DOWN) {
            if (s_hdf_mgr_create_idx + 3 < HDF_CREATE_SIZE_COUNT) s_hdf_mgr_create_idx += 3;
        }
        if (input->pressed & SCE_CTRL_LEFT) {
            if (s_hdf_mgr_create_idx % 3 != 0) s_hdf_mgr_create_idx--;
        }
        if (input->pressed & SCE_CTRL_RIGHT) {
            if (s_hdf_mgr_create_idx % 3 != 2 && s_hdf_mgr_create_idx + 1 < HDF_CREATE_SIZE_COUNT) s_hdf_mgr_create_idx++;
        }
        if (input->pressed & SCE_CTRL_CIRCLE) {
            s_hdf_mgr_creating = 0;
            return;
        }
        if (input->pressed & SCE_CTRL_CROSS) {
            s_hdf_mgr_creating = 0;
            hdf_create_blank_into_slot(slot);
            s_hdf_mgr_analyzed = 0;
            return;
        }

        int size_rows = (HDF_CREATE_SIZE_COUNT + 2) / 3;
        float bw = 520.0f;
        float bh = 100.0f + (float)size_rows * 44.0f;
        float bx = ((float)VITA_SCREEN_W - bw) * 0.5f;
        float by = ((float)VITA_SCREEN_H - bh) * 0.5f;
        vita_draw_rounded_rect(0.0f, 0.0f, (float)VITA_SCREEN_W, (float)VITA_SCREEN_H, 0.0f, VITA_COLOR_OVERLAY_BG);
        vita_draw_card_custom(bx, by, bw, bh, VITA_COLOR_HEADER, VITA_COLOR_FOCUS_BORDER);
        vita_draw_text_centered(bx + bw * 0.5f, by + 14.0f, VITA_COLOR_AMIGA_RED, 1.0f, "Create Blank HDF");
        vita_draw_text_centered(bx + bw * 0.5f, by + 38.0f, VITA_COLOR_TEXT_MUTED, 0.75f, "Select image capacity (format from Workbench later)");

        float col_w = (bw - 60.0f) / 3.0f;
        for (int i = 0; i < HDF_CREATE_SIZE_COUNT; i++) {
            int row = i / 3;
            int col = i % 3;
            float ix = bx + 22.0f + (float)col * (col_w + 8.0f);
            float iy = by + 60.0f + (float)row * 44.0f;
            char size_str[32];
            if (s_hdf_create_sizes[i] >= 1024)
                snprintf(size_str, sizeof(size_str), "%d GB", s_hdf_create_sizes[i] / 1024);
            else
                snprintf(size_str, sizeof(size_str), "%d MB", s_hdf_create_sizes[i]);
            vita_draw_button_item(ix, iy, col_w, 38.0f, size_str, NULL, NULL, s_hdf_mgr_create_idx == i, false);
        }
        vita_draw_text_centered(bx + bw * 0.5f, by + bh - 24.0f, VITA_COLOR_TEXT_MUTED, 0.75f, "X Create   O Cancel");
        return;
    }

    if (s_hdf_mgr_item < 0) s_hdf_mgr_item = 0;
    if (s_hdf_mgr_item >= total_items) s_hdf_mgr_item = total_items - 1;

    if (input->pressed & SCE_CTRL_UP) {
        s_hdf_mgr_item--;
        if (s_hdf_mgr_item < 0) s_hdf_mgr_item = total_items - 1;
    }
    if (input->pressed & SCE_CTRL_DOWN) {
        s_hdf_mgr_item++;
        if (s_hdf_mgr_item >= total_items) s_hdf_mgr_item = 0;
    }
    if (input->pressed & SCE_CTRL_CIRCLE) {
        s_hdf_mgr_slot = -1;
        return;
    }

    if (input->pressed & SCE_CTRL_CROSS) {
        if (s_hdf_mgr_item == 0) {
            if (hdf_files[slot][0] == '\0') {
                vita_show_message_box("HDF Manager", "Mount an HDF first.", "OK (X)");
            } else {
                uae4all_hard_file_ro[slot] = uae4all_hard_file_ro[slot] ? 0 : 1;
                reset_hdConf();
                bReloadKickstart = 1;
                gui_update();
            }
        } else if (s_hdf_mgr_item == 1) {
            if (hdf_files[slot][0] == '\0') {
                vita_show_message_box("HDF Manager", "Mount an HDF first.", "OK (X)");
            } else if (vita_show_confirm_box("Backup HDF",
                    "Create a backup copy in ux0:/data/uae4all/backups/?",
                    "Backup (X)", "Cancel (O)")) {
                char err[256];
                int rc = hdf_backup(hdf_files[slot], "ux0:/data/uae4all/backups", err, sizeof(err));
                if (rc == 0)
                    vita_show_message_box("Backup Complete", "The HDF was backed up successfully.", "OK (X)");
                else
                    vita_show_message_box("Backup Failed", err, "OK (X)");
            }
        } else if (s_hdf_mgr_item == 2) {
            if (hdf_files[slot][0] == '\0') {
                vita_show_message_box("HDF Manager", "Nothing mounted in this slot.", "OK (X)");
            } else if (vita_show_confirm_box("Unmount HDF",
                    "Remove this hard-disk image from the slot?",
                    "Unmount (X)", "Cancel (O)")) {
                hdf_files[slot][0] = 0;
                uae4all_hard_file_ro[slot] = 0;
                reset_hdConf();
                bReloadKickstart = 1;
                gui_update();
                s_hdf_mgr_slot = -1;
                return;
            }
        } else if (s_hdf_mgr_item == 3) {
            s_hdf_mgr_create_idx = 6;
            s_hdf_mgr_creating = 1;
        } else if (s_hdf_mgr_item == 4) {
            s_hdf_mgr_slot = -1;
            return;
        }
    }

    float card_x = 20.0f;
    float card_w = VITA_SCREEN_W - 40.0f;
    float start_y = 86.0f;

    char title[64];
    snprintf(title, sizeof(title), "HDF Manager - Slot %d", slot + 1);
    vita_draw_text(card_x, start_y, VITA_COLOR_TEXT_WHITE, 1.05f, title);
    vita_draw_text_right(VITA_SCREEN_W - 20.0f, start_y + 4.0f, VITA_COLOR_TEXT_MUTED, 0.75f, "X Select   O Back");

    float info_y = start_y + 22.0f;
    float info_h = 110.0f;
    vita_draw_card_custom(card_x, info_y, card_w, info_h, VITA_COLOR_CARD, VITA_COLOR_CARD_BORDER);

    const HdfInfo *inf = &s_hdf_mgr_info;
    char line[128];
    float ly = info_y + 10.0f;
    float lh = 19.0f;

    if (hdf_files[slot][0] == '\0') {
        snprintf(line, sizeof(line), "File: (none)");
        vita_draw_text(card_x + 16.0f, ly, VITA_COLOR_TEXT_WHITE, 0.82f, line);
        ly += lh;
        snprintf(line, sizeof(line), "Create a blank HDF below and it will be mounted in this slot.");
        vita_draw_text(card_x + 16.0f, ly, VITA_COLOR_TEXT_MUTED, 0.78f, line);
        ly += lh;
        snprintf(line, sizeof(line), "Status: Empty slot");
        vita_draw_text(card_x + 16.0f, ly, VITA_COLOR_AMIGA_ORANGE, 0.80f, line);
    } else {
        snprintf(line, sizeof(line), "File: %s", get_filename_only(hdf_files[slot]));
        vita_draw_text(card_x + 16.0f, ly, VITA_COLOR_TEXT_WHITE, 0.85f, line);
        ly += lh;

        if (inf->size >= 1073741824ULL)
            snprintf(line, sizeof(line), "Size: %.2f GB (%llu bytes)  |  Mounted: %s  |  Writable: %s",
                     (double)inf->size / 1073741824.0, inf->size,
                     uae4all_hard_file_ro[slot] ? "Read-Only" : "Read/Write",
                     inf->is_readonly ? "No" : "Yes");
        else if (inf->size >= 1048576ULL)
            snprintf(line, sizeof(line), "Size: %.2f MB (%llu bytes)  |  Mounted: %s  |  Writable: %s",
                     (double)inf->size / 1048576.0, inf->size,
                     uae4all_hard_file_ro[slot] ? "Read-Only" : "Read/Write",
                     inf->is_readonly ? "No" : "Yes");
        else
            snprintf(line, sizeof(line), "Size: %llu bytes  |  Mounted: %s",
                     inf->size, uae4all_hard_file_ro[slot] ? "Read-Only" : "Read/Write");
        vita_draw_text(card_x + 16.0f, ly, VITA_COLOR_TEXT_MUTED, 0.76f, line);
        ly += lh;

        snprintf(line, sizeof(line), "Geometry: Sectors %d | Surfaces %d | Cylinders %d | Filesystem: %s",
                 inf->sectors_per_track, inf->surfaces, inf->cylinders, inf->filesystem);
        vita_draw_text(card_x + 16.0f, ly, VITA_COLOR_TEXT_MUTED, 0.76f, line);
        ly += lh;

        snprintf(line, sizeof(line), "HDToolBox: blocks/track %d, surfaces %d, reserved %d, block %d bytes",
                 inf->sectors_per_track, inf->surfaces, inf->reserved, inf->blocksize);
        vita_draw_text(card_x + 16.0f, ly, VITA_COLOR_TEXT_MUTED, 0.76f, line);
        ly += lh;

        if (inf->valid)
            snprintf(line, sizeof(line), "Status: %s", inf->is_rdb ? "RDB image (partitions mounted as separate units)" : "Valid hard disk image");
        else
            snprintf(line, sizeof(line), "Status: %s", inf->error);
        vita_draw_text(card_x + 16.0f, ly, inf->valid ? VITA_COLOR_AMIGA_GREEN : VITA_COLOR_DANGER, 0.80f, line);
    }

    float ay = info_y + info_h + 8.0f;
    float item_h = 40.0f;

    vita_draw_switch_item(card_x, ay, card_w, item_h, "Read-Only Mode",
        uae4all_hard_file_ro[slot] != 0, s_hdf_mgr_item == 0);
    ay += item_h + 5.0f;

    vita_draw_button_item(card_x, ay, card_w, item_h, "Backup HDF",
        "Create a copy in ux0:/data/uae4all/backups/", "BACKUP", s_hdf_mgr_item == 1, false);
    ay += item_h + 5.0f;

    vita_draw_button_item(card_x, ay, card_w, item_h, "Unmount HDF",
        "Remove this image from the slot", "UNMOUNT", s_hdf_mgr_item == 2, false);
    ay += item_h + 5.0f;

    vita_draw_button_item(card_x, ay, card_w, item_h, "Create Blank HDF",
        "Make a new empty image and mount it in this slot", "CREATE", s_hdf_mgr_item == 3, false);
    ay += item_h + 5.0f;

    vita_draw_button_item(card_x, ay, card_w, item_h, "Back",
        "Return to hard disk slots", "BACK", s_hdf_mgr_item == 4, false);
}


void vita_view_hard_disk(VitaInputState *input, int *selected_item)
{
    if (s_hdf_mgr_slot >= 0) {
        vita_view_hdf_manager(input, selected_item);
        return;
    }

    const int total_items = 6;
    if (*selected_item < 0) *selected_item = 0;
    if (*selected_item >= total_items) *selected_item = total_items - 1;

    if (input->pressed & SCE_CTRL_UP) {
        (*selected_item)--;
        if (*selected_item < 0) *selected_item = total_items - 1;
    }
    if (input->pressed & SCE_CTRL_DOWN) {
        (*selected_item)++;
        if (*selected_item >= total_items) *selected_item = 0;
    }

    char *hdf_files[4] = {
        uae4all_hard_file0, uae4all_hard_file1,
        uae4all_hard_file2, uae4all_hard_file3
    };

    if (input->pressed & SCE_CTRL_CROSS) {
        if (*selected_item >= 0 && *selected_item < 4) {
            char new_file[512];
            new_file[0] = 0;
            int res = vita_gui_run_browser(new_file, currentDir, 4 + *selected_item);
            if (res == 1) {
                copy_drive_path(hdf_files[*selected_item], new_file);
                uae4all_hard_file_ro[*selected_item] = 0;
                make_hard_file_cfg_line(hdf_files[*selected_item]);
                mainMenu_whdload_game[0] = '\0';
                if (mainMenu_bootHD == 0)
                    mainMenu_bootHD = 2;
                reset_hdConf();
                if (*selected_item != 0 || !vita_try_load_media_config(1))
                    vita_set_launch_media(1);
                else if (emulating || kickstart == 6 || (kickstart >= 2 && (mainMenu_fastMemory == 0 || changed_prefs.fastmem_size == 0))) {
                    vita_apply_media_preset(1);
                    bReloadKickstart = 1;
                }
                gui_update();
            } else if (res == 2) {
                hdf_files[*selected_item][0] = 0;
                uae4all_hard_file_ro[*selected_item] = 0;
                reset_hdConf();
                bReloadKickstart = 1;
                gui_update();
            }
        } else if (*selected_item == 4) {
            mainMenu_bootHD = (mainMenu_bootHD + 1) % 3;
            reset_hdConf();
            bReloadKickstart = 1;
        } else if (*selected_item == 5) {
            for (int i = 0; i < 4; i++)
                hdf_files[i][0] = 0;
            mainMenu_bootHD = 0;
            reset_hdConf();
            bReloadKickstart = 1;
            gui_update();
        }
    }

    if ((input->pressed & SCE_CTRL_TRIANGLE) && *selected_item < 4) {
        hdf_files[*selected_item][0] = 0;
        reset_hdConf();
        bReloadKickstart = 1;
        gui_update();
    }

    if ((input->pressed & SCE_CTRL_SQUARE) && *selected_item >= 0 && *selected_item < 4) {
        s_hdf_mgr_slot = *selected_item;
        s_hdf_mgr_item = 0;
        s_hdf_mgr_analyzed = 0;
        s_hdf_mgr_creating = 0;
    }

    float card_x = 20.0f;
    float card_w = VITA_SCREEN_W - 40.0f;
    const float start_y = VITA_LIST_START_Y;
    float item_h = 56.0f;

    for (int i = 0; i < 4; i++) {
        float y = start_y + (float)i * (item_h + 8.0f);
        bool focused = (*selected_item == i);
        bool loaded = hdf_files[i][0] != 0;
        char slot_title[64];
        char file_name[128];
        snprintf(slot_title, sizeof(slot_title), "HDF%d: Hard Disk Slot %d", i + 1, i + 1);
        vita_truncate_text(get_filename_only(hdf_files[i]), card_w - 230.0f, 0.95f, file_name, sizeof(file_name));
        vita_draw_card(card_x, y, card_w, item_h, focused, loaded);
        char slot_tag[16];
        snprintf(slot_tag, sizeof(slot_tag), "HDF%d", i + 1);
        vita_draw_badge(card_x + 14.0f, y + 17.0f, slot_tag,
            loaded ? VITA_COLOR_AMIGA_RED : RGBA8(40, 50, 70, 255), VITA_COLOR_TEXT_WHITE);
        vita_draw_text(card_x + 78.0f, y + 10.0f, focused ? VITA_COLOR_TEXT_WHITE : VITA_COLOR_TEXT_MUTED,
            0.85f, slot_title);
        vita_draw_text(card_x + 78.0f, y + 29.0f,
            loaded ? VITA_COLOR_TEXT_WHITE : VITA_COLOR_TEXT_DIM, 0.95f, file_name);
        vita_draw_led(card_x + card_w - 110.0f, y + 18.0f, loaded ? "LOADED" : "EMPTY",
            loaded, VITA_COLOR_AMIGA_ORANGE);
    }

    const char *boot_names[3] = { "Off", "HD Directory", "HDF Files" };
    vita_draw_selector_item(card_x, start_y + 4.0f * (item_h + 8.0f), card_w,
        item_h, "Boot HD", boot_names[mainMenu_bootHD % 3], *selected_item == 4);
    vita_draw_button_item(card_x, start_y + 5.0f * (item_h + 8.0f), card_w, 44.0f,
        "Eject All HDF Files", "Remove all mounted hard-disk images", "EJECT",
        *selected_item == 5, false);
}

static SDL_Surface *s_whdload_cover = NULL;
static char s_whdload_cover_game[128] = "";
static float s_whdload_cover_angle = 0.0f;

static void whdload_cover_unload(void)
{
    if (s_whdload_cover) {
        SDL_FreeSurface(s_whdload_cover);
        s_whdload_cover = NULL;
    }
    s_whdload_cover_game[0] = '\0';
}

static void whdload_cover_load(const char *game_name)
{
    if (!game_name || game_name[0] == '\0') {
        whdload_cover_unload();
        return;
    }
    if (s_whdload_cover && strcmp(s_whdload_cover_game, game_name) == 0)
        return;

    whdload_cover_unload();

    char path[512];
    snprintf(path, sizeof(path), "ux0:/data/uae4all/covers/%s.png", game_name);
    FILE *test = fopen(path, "rb");
    if (test) {
        fclose(test);
        s_whdload_cover = IMG_Load(path);
    }
    if (!s_whdload_cover) {
        snprintf(path, sizeof(path), "ux0:/data/uae4all/covers/%s.jpg", game_name);
        test = fopen(path, "rb");
        if (test) {
            fclose(test);
            s_whdload_cover = IMG_Load(path);
        }
    }
    if (s_whdload_cover)
        strncpy(s_whdload_cover_game, game_name, sizeof(s_whdload_cover_game) - 1);
}

static void whdload_install_flow(void)
{
    char archive_path[512];
    char installed_path[512];
    archive_path[0] = '\0';
    installed_path[0] = '\0';
    int result = vita_gui_run_browser(archive_path, currentDir, 11);
    if (result == 1) {
        if (vita_whdload_install_lha(archive_path, installed_path, sizeof(installed_path))) {
            vita_show_message_box("WHDLoad Installed", "The LHA archive was extracted to the WHDLoad library.", "OK (X)");
        } else {
            char err_buf[300];
            snprintf(err_buf, sizeof(err_buf), "The LHA archive could not be extracted.\n%s", vita_whdload_get_last_error());
            vita_show_message_box("Installation Failed", err_buf, "OK (X)");
        }
    }
}

#define WHDLOAD_FAVORITES_FILE "ux0:/data/uae4all/favorites.txt"
#define WHDLOAD_RECENT_FILE    "ux0:/data/uae4all/recent.txt"

static int s_whdload_filter = 0;
static char s_whdload_last_game[128] = "";

static char s_favs[256][128];
static int s_fav_count = 0;
static char s_recents[20][128];
static int s_recent_count = 0;

static void whdload_read_name_list(const char *path, char names[][128], int max_names, int *count)
{
    *count = 0;
    FILE *f = fopen(path, "rb");
    if (!f) return;
    char line[160];
    while (*count < max_names && fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;
        strncpy(names[*count], line, 127);
        names[*count][127] = '\0';
        (*count)++;
    }
    fclose(f);
}

static void whdload_refresh_meta(void)
{
    whdload_read_name_list(WHDLOAD_FAVORITES_FILE, s_favs, 256, &s_fav_count);
    whdload_read_name_list(WHDLOAD_RECENT_FILE, s_recents, 20, &s_recent_count);
}

static bool whdload_is_favorite(const char *game)
{
    for (int i = 0; i < s_fav_count; i++) {
        if (strcmp(s_favs[i], game) == 0) return true;
    }
    return false;
}

static bool whdload_is_recent(const char *game)
{
    for (int i = 0; i < s_recent_count; i++) {
        if (strcmp(s_recents[i], game) == 0) return true;
    }
    return false;
}

static void whdload_toggle_favorite(const char *game)
{
    char lines[256][128];
    int count = 0;
    bool was_favorite = false;
    FILE *f = fopen(WHDLOAD_FAVORITES_FILE, "rb");
    if (f) {
        char line[160];
        while (count < 256 && fgets(line, sizeof(line), f)) {
            line[strcspn(line, "\r\n")] = '\0';
            if (line[0] == '\0') continue;
            if (strcmp(line, game) == 0) {
                was_favorite = true;
                continue;
            }
            strncpy(lines[count], line, 127);
            lines[count][127] = '\0';
            count++;
        }
        fclose(f);
    }
    if (!was_favorite && count < 256) {
        strncpy(lines[count], game, 127);
        lines[count][127] = '\0';
        count++;
    }
    f = fopen(WHDLOAD_FAVORITES_FILE, "wb");
    if (f) {
        for (int i = 0; i < count; i++)
            fprintf(f, "%s\n", lines[i]);
        fclose(f);
    }
}

static void whdload_mark_recent(const char *game)
{
    char lines[20][128];
    int count = 0;
    FILE *f = fopen(WHDLOAD_RECENT_FILE, "rb");
    if (f) {
        char line[160];
        while (count < 20 && fgets(line, sizeof(line), f)) {
            line[strcspn(line, "\r\n")] = '\0';
            if (line[0] && strcmp(line, game) != 0) {
                strncpy(lines[count], line, 127);
                lines[count][127] = '\0';
                count++;
            }
        }
        fclose(f);
    }
    f = fopen(WHDLOAD_RECENT_FILE, "wb");
    if (f) {
        fprintf(f, "%s\n", game);
        for (int i = 0; i < count; i++)
            fprintf(f, "%s\n", lines[i]);
        fclose(f);
    }
}

static int vita_has_inserted_floppy(void)
{
    return uae4all_image_file0[0] != '\0' || uae4all_image_file1[0] != '\0' ||
           uae4all_image_file2[0] != '\0' || uae4all_image_file3[0] != '\0';
}

static int vita_has_mounted_hdf(void)
{
    return uae4all_hard_file0[0] != '\0' || uae4all_hard_file1[0] != '\0' ||
           uae4all_hard_file2[0] != '\0' || uae4all_hard_file3[0] != '\0';
}

static int vita_has_bootable_hdf(void)
{
    char *hdf_files[4] = {
        uae4all_hard_file0, uae4all_hard_file1,
        uae4all_hard_file2, uae4all_hard_file3
    };

    if (mainMenu_bootHD == 0)
        return 0;

    for (int i = 0; i < 4; i++) {
        if (hdf_files[i][0] != '\0' && hdf_is_bootable(hdf_files[i]))
            return 1;
    }
    return 0;
}

static void vita_eject_all_hdf(void);

int vita_prepare_floppy_media(int fresh_start)
{
    if (mainMenu_drives < 1)
        mainMenu_drives = DEFAULT_DRIVES;

    vita_eject_all_hdf();
    cdrom_close_image();
    cdrom_audio_stop();
    uae4all_hard_dir[0] = '\0';
    mainMenu_whdload_game[0] = '\0';
    mainMenu_bootHD = 0;
    reset_hdConf();

    if (!vita_is_config_preserved())
        vita_apply_media_preset(0);
    return 1;
}

static int vita_has_inserted_cd(void)
{
    return current_cd_image[0] != '\0' || cdrom_is_inserted != 0;
}

static void vita_eject_all_floppies(void)
{
    uae4all_image_file0[0] = '\0';
    uae4all_image_file1[0] = '\0';
    uae4all_image_file2[0] = '\0';
    uae4all_image_file3[0] = '\0';
    gui_update();
}

static void vita_eject_all_hdf(void)
{
    uae4all_hard_file0[0] = '\0';
    uae4all_hard_file1[0] = '\0';
    uae4all_hard_file2[0] = '\0';
    uae4all_hard_file3[0] = '\0';
    uae4all_hard_file_ro[0] = 0;
    uae4all_hard_file_ro[1] = 0;
    uae4all_hard_file_ro[2] = 0;
    uae4all_hard_file_ro[3] = 0;
    uae4all_hard_dir[0] = '\0';
    mainMenu_whdload_game[0] = '\0';
    reset_hdConf();
    gui_update();
}

int vita_confirm_eject_for_hard_disk_launch(void)
{
    int has_floppy = vita_has_inserted_floppy();
    int has_cd = vita_has_inserted_cd();
    int eject_floppy = has_floppy;

    if (has_floppy && uae4all_hard_dir[0] == '\0' && mainMenu_whdload_game[0] == '\0')
        eject_floppy = vita_has_bootable_hdf();

    if (!eject_floppy && !has_cd)
        return 1;
    const char *message;
    if (eject_floppy && has_cd)
        message = "A floppy disk and a CD image are inserted. Eject them before launching this hard-disk game?";
    else if (has_cd)
        message = "A CD image is inserted. Eject it before launching this hard-disk game?";
    else
        message = "A floppy disk is inserted. Eject it before launching this hard-disk game?";
    int choice = vita_show_choice4_box("Media Detected",
            message,
            "Eject and Launch (X)", "Keep and Launch ([])", "Keep (/\\)", "Cancel Launch (O)");
    if (choice == 0)
        return 0;
    if (choice == 1) {
        if (eject_floppy)
            vita_eject_all_floppies();
        if (has_cd) {
            cdrom_close_image();
            cdrom_audio_stop();
        }
        return 2;
    }
    if (choice == 2)
        return 1;
    return 3;
}

static int vita_confirm_eject_for_whdload_launch(void)
{
    int has_floppy = vita_has_inserted_floppy();
    int has_hdf = vita_has_mounted_hdf();
    int has_cd = vita_has_inserted_cd();
    if (!has_floppy && !has_hdf && !has_cd)
        return 1;
    const char *message;
    if (has_cd && (has_floppy || has_hdf))
        message = "A CD image and disk media are mounted. Eject them before launching this WHDLoad game?";
    else if (has_cd)
        message = "A CD image is mounted. Eject it before launching this WHDLoad game?";
    else if (has_floppy && has_hdf)
        message = "A floppy disk and an HDF image are mounted. Eject them before launching this WHDLoad game?";
    else if (has_hdf)
        message = "An HDF image is mounted. Eject it before launching this WHDLoad game?";
    else
        message = "A floppy disk is inserted. Eject it before launching this WHDLoad game?";
    int choice = vita_show_choice4_box("Media Detected", message,
            "Eject and Launch (X)", "Keep and Launch ([])", "Keep (/\\)", "Cancel Launch (O)");
    if (choice == 0)
        return 0;
    if (choice == 1) {
        if (has_floppy)
            vita_eject_all_floppies();
        if (has_hdf)
            vita_eject_all_hdf();
        if (has_cd) {
            cdrom_close_image();
            cdrom_audio_stop();
        }
        return 2;
    }
    if (choice == 2)
        return 1;
    return 3;
}

static void whdload_ensure_game_dir(const char *game)
{
    sceIoMkdir("ux0:/data/uae4all/saves", 0777);
    char dir[256];
    snprintf(dir, sizeof(dir), "ux0:/data/uae4all/saves/%s", game);
    sceIoMkdir(dir, 0777);
}

static int vita_whdload_launch_game(const char *game_name, int auto_run)
{
    if (!game_name || game_name[0] == '\0')
        return 0;

    vita_gui_show_launch_loading(game_name);

    if (!vita_whdload_prepare_launch(game_name))
        return 0;

    strncpy(mainMenu_whdload_game, game_name, sizeof(mainMenu_whdload_game) - 1);
    mainMenu_whdload_game[sizeof(mainMenu_whdload_game) - 1] = '\0';
    whdload_ensure_game_dir(game_name);
    whdload_mark_recent(game_name);

    cdrom_close_image();
    cdrom_audio_stop();

    strncpy(uae4all_hard_dir, vita_whdload_root(), 255);
    uae4all_hard_dir[255] = '\0';
    if (has_media_config(2)) {
        loadconfig(4);
        strncpy(uae4all_hard_dir, vita_whdload_root(), 255);
        uae4all_hard_dir[255] = '\0';
        mainMenu_bootHD = 1;
        reset_hdConf();
        vita_set_kickstart(kickstart, 0);
        bReloadKickstart = 1;
        vita_mark_config_preserved();
    } else {
        vita_apply_media_preset(2);
        mainMenu_bootHD = 1;
        reset_hdConf();
        vita_set_kickstart(kickstart, 0);
        bReloadKickstart = 1;
    }

    gui_update();

    if (auto_run) {
        mainMenu_case = MAIN_MENU_CASE_RUN;
        vita_gui_show_launch_loading(game_name);
    }

    return 1;
}

void vita_view_whdload(VitaInputState *input, int *selected_item)
{
    static char games[256][128];
    int game_count = vita_whdload_list(games, 256);

    whdload_refresh_meta();

    static int vis_index[256];
    int vis_count = 0;
    for (int k = 0; k < game_count; k++) {
        bool keep;
        if (s_whdload_filter == 1)
            keep = whdload_is_favorite(games[k]);
        else if (s_whdload_filter == 2)
            keep = whdload_is_recent(games[k]);
        else
            keep = true;
        if (keep)
            vis_index[vis_count++] = k;
    }

    const int total_items = 5 + vis_count;
    if (*selected_item < 0) *selected_item = 0;
    if (*selected_item >= total_items) *selected_item = total_items - 1;
    if (total_items <= 0) return;

    if (input->pressed & SCE_CTRL_UP) {
        (*selected_item)--;
        if (*selected_item < 0) *selected_item = total_items - 1;
    }
    if (input->pressed & SCE_CTRL_DOWN) {
        (*selected_item)++;
        if (*selected_item >= total_items) *selected_item = 0;
    }

    if (*selected_item >= 5) {
        const char *game = games[vis_index[*selected_item - 5]];
        strncpy(s_whdload_last_game, game, sizeof(s_whdload_last_game) - 1);
        s_whdload_last_game[sizeof(s_whdload_last_game) - 1] = '\0';
        strncpy(mainMenu_whdload_game, game, sizeof(mainMenu_whdload_game) - 1);
        mainMenu_whdload_game[sizeof(mainMenu_whdload_game) - 1] = '\0';
        whdload_ensure_game_dir(game);
        whdload_cover_load(game);
    } else {
        whdload_cover_unload();
    }

    if ((input->pressed & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT)) && *selected_item == 4) {
        s_whdload_filter = (s_whdload_filter + ((input->pressed & SCE_CTRL_RIGHT) ? 1 : -1) + 3) % 3;
    }

    if (input->pressed & SCE_CTRL_CROSS) {
        if (*selected_item == 0) {
            if (s_whdload_last_game[0] == '\0') {
                vita_show_message_box("Download Cover", "Select a game first, then choose Download Cover Art.", "OK (X)");
            } else {
                char out_path[512];
                out_path[0] = '\0';
                int rc = vita_cover_download(s_whdload_last_game, out_path, sizeof(out_path));
                if (rc == 0) {
                    whdload_cover_load(s_whdload_last_game);
                    vita_show_message_box("Cover Downloaded", "Boxart saved to:\nux0:/data/uae4all/covers/", "OK (X)");
                } else if (rc == -6) {
                    vita_show_message_box("Cover Not Found", "No boxart for this game on the cover server.", "OK (X)");
                } else {
                    vita_show_message_box("Download Failed", "Network error or no internet connection.\nServer: ux0:/data/uae4all/covers/source.txt", "OK (X)");
                }
            }
        } else if (*selected_item == 1) {
            whdload_install_flow();
        } else if (*selected_item == 2) {
            char *args = kbdvita_get("WHDLoad Arguments:", mainMenu_whdload_args, 200, 0);
            if (args) {
                strncpy(mainMenu_whdload_args, args, sizeof(mainMenu_whdload_args) - 1);
                mainMenu_whdload_args[sizeof(mainMenu_whdload_args) - 1] = '\0';
                if (mainMenu_whdload_args[0])
                    vita_show_message_box("WHDLoad Arguments", mainMenu_whdload_args, "OK (X)");
                else
                    vita_show_message_box("WHDLoad Arguments", "Arguments cleared. Using default.", "OK (X)");
            }
        } else if (*selected_item == 3) {
            strncpy(uae4all_hard_dir, vita_whdload_root(), 255);
            uae4all_hard_dir[255] = '\0';
            mainMenu_bootHD = 1;
            reset_hdConf();
            gui_update();
            mainMenu_whdload_game[0] = '\0';
            vita_show_message_box("WHDLoad Directory", "The WHDLoad library is selected as the HD directory. A Workbench environment is required.", "OK (X)");
        } else if (*selected_item == 4) {
            s_whdload_filter = (s_whdload_filter + 1) % 3;
        } else {
            const char *game_name = games[vis_index[*selected_item - 5]];
            if (!vita_confirm_eject_for_whdload_launch())
                return;

            if (vita_whdload_launch_game(game_name, 1))
                return;

            vita_show_message_box("WHDLoad Error", "No .slave file was found or the startup script could not be prepared.", "OK (X)");
        }
    }

    if (input->pressed & SCE_CTRL_SQUARE) {
        whdload_install_flow();
    }

    if (input->pressed & SCE_CTRL_TRIANGLE) {
        mainMenu_case = MAIN_MENU_CASE_RESET;
    }

    if ((input->pressed & SCE_CTRL_SELECT) && *selected_item >= 5) {
        whdload_toggle_favorite(games[vis_index[*selected_item - 5]]);
    }

    float card_x = 20.0f;
    float card_w = 560.0f;
    const float start_y = VITA_LIST_START_Y;
    const float item_h = 56.0f;
    const float item_gap = 8.0f;
    const int visible_items = vita_list_visible_rows(start_y, item_h, item_gap);
    int first_item = *selected_item >= visible_items ? *selected_item - visible_items + 1 : 0;

    for (int i = 0; i < visible_items; i++) {
        int item = first_item + i;
        if (item >= total_items) break;
        float y = start_y + (float)i * (item_h + item_gap);
        const char *title;
        const char *subtitle;
        const char *badge;
        unsigned int badge_col = VITA_COLOR_AMIGA_BLUE;

        if (item == 0) {
            title = "Download Cover Art";
            subtitle = s_whdload_last_game[0] ? s_whdload_last_game : "Select a game first, then fetch its boxart";
            badge = "WEB";
            badge_col = VITA_COLOR_AMIGA_ORANGE;
        } else if (item == 1) {
            title = "Install Game from LHA";
            subtitle = "Extract a WHDLoad archive into the Vita game library";
            badge = "INSTALL";
        } else if (item == 2) {
            title = "WHDLoad Arguments";
            subtitle = mainMenu_whdload_args[0] ? mainMenu_whdload_args : "Custom Slave parameters (e.g. CUSTOM1=1 QUITKEY=$5D)";
            badge = mainMenu_whdload_args[0] ? "ARGS" : "DEFAULT";
            badge_col = mainMenu_whdload_args[0] ? VITA_COLOR_AMIGA_BLUE : VITA_COLOR_TEXT_MUTED;
        } else if (item == 3) {
            title = "Use WHDLoad Directory";
            subtitle = "Select the library as the Amiga HD directory";
            badge = "HD DIR";
        } else if (item == 4) {
            title = "Library Filter";
            subtitle = "All games / favorites only / recently played";
            badge = (s_whdload_filter == 1) ? "FAVORITES" : (s_whdload_filter == 2) ? "RECENT" : "ALL GAMES";
            badge_col = VITA_COLOR_AMIGA_ORANGE;
        } else {
            int orig = vis_index[item - 5];
            bool fav = whdload_is_favorite(games[orig]);
            bool rec = whdload_is_recent(games[orig]);
            title = games[orig];
            subtitle = fav ? "Favorite - installed WHDLoad game" : "Installed WHDLoad game";
            badge = fav ? "* FAV" : (rec ? "RECENT" : "READY");
            if (fav) badge_col = VITA_COLOR_AMIGA_RED;
            else if (rec) badge_col = VITA_COLOR_AMIGA_GREEN;
        }
        vita_draw_button_item_custom(card_x, y, card_w, item_h, title, subtitle, badge, badge_col, *selected_item == item, false);
    }
    vita_draw_list_page_indicator(*selected_item, total_items, visible_items);

    if (game_count == 0) {
        vita_draw_text(card_x + 16.0f, VITA_LIST_BOTTOM_Y - 22.0f, VITA_COLOR_TEXT_MUTED, 0.85f, "No LHA games installed");
    } else if (vis_count == 0) {
        vita_draw_text(card_x + 16.0f, VITA_LIST_BOTTOM_Y - 22.0f, VITA_COLOR_TEXT_MUTED, 0.85f, "No games match the current filter");
    }

    float preview_x = 596.0f;
    float preview_w = VITA_SCREEN_W - 20.0f - preview_x;
    float preview_y = VITA_LIST_START_Y;
    float preview_h = VITA_LIST_BOTTOM_Y - preview_y;
    vita_draw_card_custom(preview_x, preview_y, preview_w, preview_h, VITA_COLOR_CARD, VITA_COLOR_CARD_BORDER);

    bool is_game = (*selected_item >= 5);
    const char *preview_title = is_game ? games[vis_index[*selected_item - 5]]
                              : (*selected_item == 0 ? "Download Cover Art"
                                  : (*selected_item == 1 ? "Install Game from LHA"
                                      : (*selected_item == 2 ? "WHDLoad Arguments"
                                          : (*selected_item == 3 ? "Use WHDLoad Directory" : "Library Filter"))));
    bool preview_fav = is_game && whdload_is_favorite(games[vis_index[*selected_item - 5]]);

    vita_draw_badge(preview_x + 14.0f, preview_y + 12.0f,
        is_game ? "WHDLOAD GAME" : "WHDLOAD LIBRARY",
        is_game ? VITA_COLOR_AMIGA_RED : RGBA8(40, 50, 70, 255), VITA_COLOR_TEXT_WHITE);
    float art_x = preview_x + 16.0f;
    float art_y = preview_y + 46.0f;
    float art_w = preview_w - 32.0f;
    float art_h = 230.0f;

    if (s_whdload_cover) {
        float surf_w = (float)s_whdload_cover->w;
        float surf_h = (float)s_whdload_cover->h;
        float scale_x = art_w / surf_w;
        float scale_y = art_h / surf_h;
        float final_scale = (scale_x < scale_y) ? scale_x : scale_y;
        if (final_scale > 1.0f) final_scale = 1.0f;
        if (final_scale < 0.05f) final_scale = 0.05f;

        int draw_w = (int)(surf_w * final_scale);
        int draw_h = (int)(surf_h * final_scale);
        int draw_x = (int)(art_x + (art_w - draw_w) * 0.5f);
        int draw_y = (int)(art_y + (art_h - draw_h) * 0.5f);

        vita_draw_rounded_rect(art_x - 3.0f, art_y - 3.0f, art_w + 6.0f, art_h + 6.0f, 6.0f, RGBA8(10, 13, 20, 255));
        SDL_Rect dst_r = { (Sint16)draw_x, (Sint16)draw_y, (Uint16)draw_w, (Uint16)draw_h };
        SDL_SoftStretch(s_whdload_cover, NULL, prSDLScreen, &dst_r);
    } else {
        s_whdload_cover_angle += 0.08f;
        vita_draw_rounded_rect(art_x, art_y, art_w, art_h, 6.0f, RGBA8(18, 22, 32, 255));
        vita_draw_boing_ball_icon(art_x + (art_w * 0.5f), art_y + (art_h * 0.5f) - 10.0f, 34.0f, s_whdload_cover_angle);
        vita_draw_text_centered(art_x + (art_w * 0.5f), art_y + art_h - 28.0f,
            is_game ? VITA_COLOR_TEXT_MUTED : VITA_COLOR_AMIGA_ORANGE, 0.85f,
            is_game ? "No cover found" : "Cover: <GameName>.png");
    }

    vita_draw_text(preview_x + 16.0f, preview_y + 290.0f, VITA_COLOR_TEXT_DIM, 0.75f, "GAME TITLE");
    char title_buf[128];
    float title_max_w = preview_w - 32.0f - (preview_fav ? 78.0f : 0.0f);
    vita_truncate_text(preview_title, title_max_w, 0.95f, title_buf, sizeof(title_buf));
    vita_draw_text(preview_x + 16.0f, preview_y + 310.0f, VITA_COLOR_TEXT_WHITE, 0.95f, title_buf);
    if (preview_fav) {
        vita_draw_badge(preview_x + preview_w - 86.0f, preview_y + 306.0f, "* FAV", VITA_COLOR_AMIGA_RED, VITA_COLOR_TEXT_WHITE);
    }

    vita_draw_text(preview_x + 16.0f, preview_y + 336.0f, VITA_COLOR_TEXT_DIM, 0.75f, "RECOMMENDED HARDWARE");
    if (is_game) {
        vita_draw_badge(preview_x + 16.0f, preview_y + 352.0f, "A1200 AGA", VITA_COLOR_AMIGA_ORANGE, RGBA8(20, 24, 34, 255));
        vita_draw_hint_item(preview_x + preview_w - 150.0f, preview_y + 352.0f, VITA_BTN_CROSS, "LAUNCH");
        char hw_buf[128];
        vita_truncate_text("68020 14MHz | Kickstart 3.1 | 2MB Chip + 4MB Fast", preview_w - 32.0f, 0.78f, hw_buf, sizeof(hw_buf));
        vita_draw_text(preview_x + 16.0f, preview_y + 378.0f, VITA_COLOR_TEXT_MUTED, 0.78f, hw_buf);
    } else {
        char hw_buf[128];
        vita_truncate_text("WHDLoad slave games run best on an A1200 AGA setup", preview_w - 190.0f, 0.80f, hw_buf, sizeof(hw_buf));
        vita_draw_text(preview_x + 16.0f, preview_y + 354.0f, VITA_COLOR_TEXT_MUTED, 0.80f, hw_buf);
        vita_draw_hint_item(preview_x + preview_w - 150.0f, preview_y + 352.0f, VITA_BTN_CROSS, "SELECT");
    }
}

void vita_view_presets(VitaInputState *input, int *selected_item)
{
    const int total_items = 6;
    if (*selected_item < 0) *selected_item = 0;
    if (*selected_item >= total_items) *selected_item = total_items - 1;

    if (input->pressed & SCE_CTRL_UP) {
        (*selected_item)--;
        if (*selected_item < 0) *selected_item = total_items - 1;
    }
    if (input->pressed & SCE_CTRL_DOWN) {
        (*selected_item)++;
        if (*selected_item >= total_items) *selected_item = 0;
    }

    if (input->pressed & SCE_CTRL_CROSS) {
        if (*selected_item == 0) {
            cdrom_close_image();
            cdrom_audio_stop();
            kickstart = 1;
            extfile[0] = '\0';
            mainMenu_CPU_model = 0;
            mainMenu_chipset = 0x100;
            mainMenu_chipMemory = 0;
            mainMenu_slowMemory = 1;
            mainMenu_fastMemory = 0;
            UpdateCPUModelSettings();
            UpdateMemorySettings();
            UpdateChipsetSettings();
            int kickstart_loaded = vita_set_kickstart(kickstart, 0);
            bReloadKickstart = 1;
            vita_mark_config_preserved();
            if (kickstart_loaded)
                vita_show_message_box("Preset Applied", "Amiga 500 (OCS 1.3, 512K+512K RAM) configured! Press Save Game Configuration to save it.", "OK (X)");
            else if (vita_show_kickstart_missing_box("Amiga 500 requires Kickstart 1.3 ROM.", "kick13.rom / kick34005.A500", 0))
                vita_show_message_box("Preset Applied", "Amiga 500 configured with selected custom Kickstart ROM.", "OK (X)");
        } else if (*selected_item == 1) {
            cdrom_close_image();
            cdrom_audio_stop();
            kickstart = 2;
            extfile[0] = '\0';
            mainMenu_CPU_model = 0;
            mainMenu_chipset = 1 | 0x100;
            mainMenu_chipMemory = 1;
            mainMenu_slowMemory = 0;
            mainMenu_fastMemory = 1;
            UpdateCPUModelSettings();
            UpdateMemorySettings();
            UpdateChipsetSettings();
            int kickstart_loaded = vita_set_kickstart(kickstart, 0);
            bReloadKickstart = 1;
            vita_mark_config_preserved();
            if (kickstart_loaded)
                vita_show_message_box("Preset Applied", "Amiga 500+ (ECS 2.04, 1MB+1MB RAM) configured! Press Save Game Configuration to save it.", "OK (X)");
            else if (vita_show_kickstart_missing_box("Amiga 500+ requires Kickstart 2.04 ROM.", "kick20.rom / kick37175.A500", 1))
                vita_show_message_box("Preset Applied", "Amiga 500+ configured with selected custom Kickstart ROM.", "OK (X)");
        } else if (*selected_item == 2) {
            cdrom_close_image();
            cdrom_audio_stop();
            kickstart = 11;
            extfile[0] = '\0';
            mainMenu_CPU_model = 0;
            mainMenu_chipset = 1 | 0x100;
            mainMenu_chipMemory = 2;
            mainMenu_slowMemory = 0;
            mainMenu_fastMemory = 4;
            UpdateCPUModelSettings();
            UpdateMemorySettings();
            UpdateChipsetSettings();
            int kickstart_loaded = vita_set_kickstart(kickstart, 0);
            bReloadKickstart = 1;
            vita_mark_config_preserved();
            if (kickstart_loaded)
                vita_show_message_box("Preset Applied", "Amiga 600 (ECS 2.05, 2MB Chip + 8MB Fast RAM) configured! Press Save Game Configuration to save it.", "OK (X)");
            else if (vita_show_kickstart_missing_box("Amiga 600 requires Kickstart 2.05 ROM.", "kick37350.A600 / kick205.rom", 2))
                vita_show_message_box("Preset Applied", "Amiga 600 configured with selected custom Kickstart ROM.", "OK (X)");
        } else if (*selected_item == 3) {
            cdrom_close_image();
            cdrom_audio_stop();
            kickstart = 3;
            extfile[0] = '\0';
            mainMenu_CPU_model = 1;
            mainMenu_chipset = 2 | 0x100;
            mainMenu_chipMemory = 2;
            mainMenu_slowMemory = 0;
            mainMenu_fastMemory = 3;
            UpdateCPUModelSettings();
            UpdateMemorySettings();
            UpdateChipsetSettings();
            ApplyA1200Profile();
            int kickstart_loaded = vita_set_kickstart(kickstart, 0);
            bReloadKickstart = 1;
            vita_mark_config_preserved();
            if (kickstart_loaded)
                vita_show_message_box("Preset Applied", "Amiga 1200 (AGA 3.1, 68020 2MB+4MB RAM) configured! Press Save Game Configuration to save it.", "OK (X)");
            else if (vita_show_kickstart_missing_box("Amiga 1200 requires Kickstart 3.1 ROM.", "kick31.rom / kick40068.A1200", 3))
                vita_show_message_box("Preset Applied", "Amiga 1200 configured with selected custom Kickstart ROM.", "OK (X)");
        } else if (*selected_item == 4) {
            ApplyCd32Profile();
            mainMenu_chipset = 2 | 0x100;
            UpdateChipsetSettings();
            int kickstart_loaded = vita_set_kickstart(kickstart, 0);
            bReloadKickstart = 1;
            vita_mark_config_preserved();
            if (kickstart_loaded)
                vita_show_message_box("Preset Applied", "Amiga CD32 (Akiko, CD32 Kickstart + Extended ROM) configured! Press Save Game Configuration to save it.", "OK (X)");
            else
                vita_show_kickstart_missing_box("Amiga CD32 requires main BIOS and Extended ROM images.", "kick40060.CD32 + .ext", 4);
        } else if (*selected_item == 5) {
            cdrom_close_image();
            cdrom_audio_stop();
            kickstart = 4;
            extfile[0] = '\0';
            mainMenu_CPU_model = 1;
            mainMenu_chipset = 2 | 0x100;
            mainMenu_chipMemory = 2;
            mainMenu_slowMemory = 0;
            mainMenu_fastMemory = 4;
            UpdateCPUModelSettings();
            UpdateMemorySettings();
            UpdateChipsetSettings();
            int kickstart_loaded = vita_set_kickstart(kickstart, 0);
            bReloadKickstart = 1;
            vita_mark_config_preserved();
            if (kickstart_loaded)
                vita_show_message_box("Preset Applied", "Custom ROM (68020 AGA, 2MB Chip + 8MB Fast RAM) configured! Press Save Game Configuration to save it.", "OK (X)");
            else if (vita_show_kickstart_missing_box("Custom Kickstart ROM was not found.", "kickcustom.rom / custom.rom", 5))
                vita_show_message_box("Preset Applied", "Custom ROM configured cleanly.", "OK (X)");
        }
    }

    
    float card_x = 20.0f;
    float card_w = VITA_SCREEN_W - 40.0f;
    const float start_y = VITA_LIST_START_Y;
    const float item_h = 78.0f;
    const float item_gap = 10.0f;

    struct PresetInfo {
        const char *title;
        const char *desc;
        const char *tag;
        const char *recom;
    } presets[6] = {
        { "Amiga 500 (Classic OCS 1.3)", "68000 7MHz | Kickstart 1.3 | 512KB Chip + 512KB Slow RAM", "OCS", "Recommended for 95% of classic Amiga games (1985-1993)" },
        { "Amiga 500+ (Enhanced ECS 2.04)", "68000 7MHz | Kickstart 2.04 | 1MB Chip + 1MB Fast RAM", "ECS", "Recommended for late ECS titles and productivity software" },
        { "Amiga 600 (Enhanced ECS 2.05)", "68000 7MHz | Kickstart 2.05 | 2MB Chip + 8MB Fast RAM", "ECS", "Recommended for Amiga 600 games and ECS software" },
        { "Amiga 1200 (Advanced AGA 3.1)", "68020 14MHz | Kickstart 3.1 | 2MB Chip + 4MB Fast RAM", "AGA", "Recommended for AGA games (Alien Breed 3D, Slam Tilt, Gloom)" },
        { "Amiga CD32 (Console CD Mode)", "68020 14MHz | Kickstart 3.1 CD32 | 2MB Chip RAM + Akiko", "CD32", "Recommended for Amiga CD32 ISO, CUE and CHD disc images" },
        { "Amiga Custom (Custom ROM)", "68020 14MHz | Custom Kickstart | 2MB Chip + 8MB Fast RAM", "CUST", "Uses kickcustom.rom / custom.rom in ux0:/data/uae4all/kickstarts/" }
    };

    const int visible_items = vita_list_visible_rows(start_y, item_h, item_gap);
    int first_item = *selected_item >= visible_items ? *selected_item - visible_items + 1 : 0;

    for (int i = 0; i < visible_items; i++) {
        int item = first_item + i;
        if (item >= total_items) break;
        float cy = start_y + (float)i * (item_h + item_gap);
        bool focused = (*selected_item == item);

        vita_draw_card(card_x, cy, card_w, item_h, focused, false);

        unsigned int badge_col = (item == 3) ? VITA_COLOR_AMIGA_RED : ((item == 0) ? VITA_COLOR_AMIGA_BLUE : ((item == 5) ? RGBA8(147, 51, 234, 255) : RGBA8(40, 50, 70, 255)));
        float badge_x = card_x + ((item == 4 || item == 5) ? 8.0f : 14.0f);
        vita_draw_badge(badge_x, cy + 14.0f, presets[item].tag, badge_col, VITA_COLOR_TEXT_WHITE);

        vita_draw_text(card_x + 80.0f, cy + 12.0f, focused ? VITA_COLOR_TEXT_WHITE : RGBA8(230, 240, 255, 255), 1.05f, presets[item].title);

        char desc_buf[256];
        vita_truncate_text(presets[item].desc, card_w - 180.0f, 0.85f, desc_buf, sizeof(desc_buf));
        vita_draw_text(card_x + 80.0f, cy + 34.0f, VITA_COLOR_TEXT_MUTED, 0.85f, desc_buf);

        char rec_buf[256];
        vita_truncate_text(presets[item].recom, card_w - 180.0f, 0.82f, rec_buf, sizeof(rec_buf));
        vita_draw_text(card_x + 80.0f, cy + 52.0f, VITA_COLOR_AMIGA_ORANGE, 0.82f, rec_buf);

        if (focused) {
            vita_draw_hint_item(card_x + card_w - 140.0f, cy + 28.0f, VITA_BTN_CROSS, "Apply");
        }
    }
    vita_draw_list_page_indicator(*selected_item, total_items, visible_items);
}

static void vita_get_game_label(char *destination, size_t destination_size);
static const char *vita_get_active_game_path(void);

static char s_active_remap_name[128] = "";
static char s_last_seen_game_path[256] = "";
static int s_remap_manual_override = 0;

static void vita_remap_sanitize_name(const char *raw, char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!raw) return;
    while (*raw == ' ' || *raw == '\t') raw++;
    size_t len = 0;
    for (size_t i = 0; raw[i] != '\0' && len < out_size - 1; i++) {
        char c = raw[i];
        if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' ||
            c == '"' || c == '<' || c == '>' || c == '|') {
            c = '_';
        }
        out[len++] = c;
    }
    out[len] = '\0';
    while (len > 0 && (out[len - 1] == ' ' || out[len - 1] == '\t' || out[len - 1] == '.'))
        out[--len] = '\0';
    if (len >= 4 && strcasecmp(out + len - 4, ".cfg") == 0) {
        len -= 4;
        out[len] = '\0';
        while (len > 0 && (out[len - 1] == ' ' || out[len - 1] == '\t' || out[len - 1] == '.'))
            out[--len] = '\0';
    }
    if (strncasecmp(out, "remap_", 6) == 0) {
        memmove(out, out + 6, strlen(out + 6) + 1);
    }
}

static void vita_remap_build_path_for_name(const char *raw_name, char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    out[0] = '\0';
    char clean[128];
    vita_remap_sanitize_name(raw_name, clean, sizeof(clean));
    if (clean[0] == '\0') return;
    snprintf(out, out_size, "ux0:/data/uae4all/conf/remap_%s.cfg", clean);
}

static void vita_remap_build_path(char *out, size_t out_size)
{
    char label[128];
    vita_get_game_label(label, sizeof(label));
    if (label[0] == '\0' || strcmp(label, "No game loaded") == 0) {
        if (out && out_size > 0) out[0] = '\0';
        return;
    }
    vita_remap_build_path_for_name(label, out, out_size);
}

static void vita_remap_extract_display_name(const char *path, char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    out[0] = '\0';
    if (!path || path[0] == '\0') return;
    const char *slash1 = strrchr(path, '/');
    const char *slash2 = strrchr(path, '\\');
    const char *base = path;
    if (slash1 && slash1 + 1 > base) base = slash1 + 1;
    if (slash2 && slash2 + 1 > base) base = slash2 + 1;
    if (strncasecmp(base, "remap_", 6) == 0)
        base += 6;
    strncpy(out, base, out_size - 1);
    out[out_size - 1] = '\0';
    size_t len = strlen(out);
    if (len >= 4 && strcasecmp(out + len - 4, ".cfg") == 0)
        out[len - 4] = '\0';
    if (out[0] == '\0') {
        strncpy(out, "Default", out_size - 1);
        out[out_size - 1] = '\0';
    }
}

static int vita_remap_file_exists(const char *path)
{
    if (!path || path[0] == '\0') return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fclose(f);
    return 1;
}

static int vita_remap_exists(void)
{
    char path[300];
    vita_remap_build_path(path, sizeof(path));
    return vita_remap_file_exists(path);
}

static void vita_remap_sync_seen_game_path(void)
{
    const char *cur_path = vita_get_active_game_path();
    if (!cur_path) cur_path = "";
    strncpy(s_last_seen_game_path, cur_path, sizeof(s_last_seen_game_path) - 1);
    s_last_seen_game_path[sizeof(s_last_seen_game_path) - 1] = '\0';
}

static int vita_remap_save_to_path(const char *path, const char *display_name, int is_manual)
{
    if (!path || path[0] == '\0') return 0;
    sceIoMkdir("ux0:/data/uae4all", 0777);
    sceIoMkdir("ux0:/data/uae4all/conf", 0777);
    FILE *f = fopen(path, "wb");
    if (!f) return 0;
    fprintf(f, "vita_remap=1\n");
    fprintf(f, "custom=%d set=%d joyport=%d\n", mainMenu_customControls, mainMenu_custom_controlSet, mainMenu_joyPort);
    for (int c = 0; c < 4; c++) {
        fprintf(f, "pad%d=%d %d %d %d %d %d %d %d %d %d %d %d %d %d\n", c,
            mainMenu_custom_up[c], mainMenu_custom_down[c], mainMenu_custom_left[c], mainMenu_custom_right[c],
            mainMenu_custom_stickup[c], mainMenu_custom_stickdown[c], mainMenu_custom_stickleft[c], mainMenu_custom_stickright[c],
            mainMenu_custom_X[c], mainMenu_custom_B[c], mainMenu_custom_A[c], mainMenu_custom_Y[c],
            mainMenu_custom_L[c], mainMenu_custom_R[c]);
    }
    fprintf(f, "cd32=%d %d %d %d %d %d %d %d\n", mainMenu_cd32Remap, mainMenu_cd32Map[0], mainMenu_cd32Map[1], mainMenu_cd32Map[2], mainMenu_cd32Map[3], mainMenu_cd32Map[4], mainMenu_cd32Map[5], mainMenu_cd32Map[6]);
    fclose(f);
    if (display_name && display_name[0] != '\0') {
        strncpy(s_active_remap_name, display_name, sizeof(s_active_remap_name) - 1);
        s_active_remap_name[sizeof(s_active_remap_name) - 1] = '\0';
    } else {
        vita_remap_extract_display_name(path, s_active_remap_name, sizeof(s_active_remap_name));
    }
    if (is_manual) {
        s_remap_manual_override = 1;
        vita_remap_sync_seen_game_path();
    }
    return 1;
}

static int vita_remap_load_from_path(const char *path, int is_manual)
{
    if (!path || path[0] == '\0') return 0;
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    char line[256];
    int saw_custom = 0;
    int saw_pads = 0;
    int saw_cd32 = 0;
    int tmp_custom = mainMenu_customControls;
    int tmp_set = mainMenu_custom_controlSet;
    int tmp_joy = mainMenu_joyPort;
    int tmp_cd32_remap = 0;
    int tmp_cd32_map[7] = { 1, 2, 0, 3, 5, 4, 7 };
    int tmp_pads[4][14];
    memset(tmp_pads, 0, sizeof(tmp_pads));

    if (!fgets(line, sizeof(line), f) || strncmp(line, "vita_remap=", 11) != 0) {
        fclose(f);
        return 0;
    }
    while (fgets(line, sizeof(line), f)) {
        if (sscanf(line, "custom=%d set=%d joyport=%d", &tmp_custom, &tmp_set, &tmp_joy) == 3) {
            saw_custom = 1;
        } else if (sscanf(line, "cd32=%d %d %d %d %d %d %d %d", &tmp_cd32_remap,
            &tmp_cd32_map[0], &tmp_cd32_map[1], &tmp_cd32_map[2], &tmp_cd32_map[3],
            &tmp_cd32_map[4], &tmp_cd32_map[5], &tmp_cd32_map[6]) == 8) {
            saw_cd32 = 1;
        } else {
            int tag = -1;
            int vals[14];
            if (sscanf(line, "pad%d=%d %d %d %d %d %d %d %d %d %d %d %d %d %d", &tag,
                &vals[0], &vals[1], &vals[2], &vals[3], &vals[4], &vals[5], &vals[6], &vals[7],
                &vals[8], &vals[9], &vals[10], &vals[11], &vals[12], &vals[13]) == 15 &&
                tag >= 0 && tag < 4) {
                for (int k = 0; k < 14; k++) tmp_pads[tag][k] = vals[k];
                saw_pads |= (1 << tag);
            }
        }
    }
    fclose(f);
    if (!saw_custom || saw_pads != 0x0F)
        return 0;
    mainMenu_customControls = tmp_custom;
    mainMenu_custom_controlSet = tmp_set;
    mainMenu_joyPort = tmp_joy;
    for (int c = 0; c < 4; c++) {
        mainMenu_custom_up[c] = tmp_pads[c][0];
        mainMenu_custom_down[c] = tmp_pads[c][1];
        mainMenu_custom_left[c] = tmp_pads[c][2];
        mainMenu_custom_right[c] = tmp_pads[c][3];
        mainMenu_custom_stickup[c] = tmp_pads[c][4];
        mainMenu_custom_stickdown[c] = tmp_pads[c][5];
        mainMenu_custom_stickleft[c] = tmp_pads[c][6];
        mainMenu_custom_stickright[c] = tmp_pads[c][7];
        mainMenu_custom_X[c] = tmp_pads[c][8];
        mainMenu_custom_B[c] = tmp_pads[c][9];
        mainMenu_custom_A[c] = tmp_pads[c][10];
        mainMenu_custom_Y[c] = tmp_pads[c][11];
        mainMenu_custom_L[c] = tmp_pads[c][12];
        mainMenu_custom_R[c] = tmp_pads[c][13];
    }
    mainMenu_cd32Remap = saw_cd32 ? tmp_cd32_remap : 0;
    for (int i = 0; i < 7; i++)
        mainMenu_cd32Map[i] = tmp_cd32_map[i];
    if (mainMenu_custom_controlSet < 0 || mainMenu_custom_controlSet > 5) mainMenu_custom_controlSet = 0;
    mapback_custom_controls();
    remap_custom_controls();
    vita_remap_extract_display_name(path, s_active_remap_name, sizeof(s_active_remap_name));
    if (is_manual) {
        s_remap_manual_override = 1;
        vita_remap_sync_seen_game_path();
    } else {
        s_remap_manual_override = 0;
    }
    return 1;
}

static int vita_remap_save_game(void)
{
    char path[300];
    char label[128];
    vita_remap_build_path(path, sizeof(path));
    if (path[0] == '\0') return 0;
    vita_get_game_label(label, sizeof(label));
    return vita_remap_save_to_path(path, label, 0);
}

static int vita_remap_load_game(void)
{
    char path[300];
    vita_remap_build_path(path, sizeof(path));
    return vita_remap_load_from_path(path, 0);
}

typedef struct {
    int valid;
    char label[128];
    int custom_controls;
    int control_set;
    int joy_port;
    int cd32_remap;
    int cd32_map[7];
    int up[4], down[4], left[4], right[4];
    int sup[4], sdown[4], sleft[4], sright[4];
    int x[4], b[4], a[4], y[4], l[4], r[4];
} VitaRemapBackup;

static VitaRemapBackup s_remap_backup = { 0 };
static char s_remap_applied_game[128] = "";

static void vita_remap_capture_backup(void)
{
    s_remap_backup.custom_controls = mainMenu_customControls;
    s_remap_backup.control_set = mainMenu_custom_controlSet;
    s_remap_backup.joy_port = mainMenu_joyPort;
    s_remap_backup.cd32_remap = mainMenu_cd32Remap;
    for (int i = 0; i < 7; i++)
        s_remap_backup.cd32_map[i] = mainMenu_cd32Map[i];
    for (int c = 0; c < 4; c++) {
        s_remap_backup.up[c] = mainMenu_custom_up[c];
        s_remap_backup.down[c] = mainMenu_custom_down[c];
        s_remap_backup.left[c] = mainMenu_custom_left[c];
        s_remap_backup.right[c] = mainMenu_custom_right[c];
        s_remap_backup.sup[c] = mainMenu_custom_stickup[c];
        s_remap_backup.sdown[c] = mainMenu_custom_stickdown[c];
        s_remap_backup.sleft[c] = mainMenu_custom_stickleft[c];
        s_remap_backup.sright[c] = mainMenu_custom_stickright[c];
        s_remap_backup.x[c] = mainMenu_custom_X[c];
        s_remap_backup.b[c] = mainMenu_custom_B[c];
        s_remap_backup.a[c] = mainMenu_custom_A[c];
        s_remap_backup.y[c] = mainMenu_custom_Y[c];
        s_remap_backup.l[c] = mainMenu_custom_L[c];
        s_remap_backup.r[c] = mainMenu_custom_R[c];
    }
    s_remap_backup.valid = 1;
}

static void vita_remap_restore_backup(void)
{
    if (!s_remap_backup.valid)
        return;
    mainMenu_customControls = s_remap_backup.custom_controls;
    mainMenu_custom_controlSet = s_remap_backup.control_set;
    mainMenu_joyPort = s_remap_backup.joy_port;
    mainMenu_cd32Remap = s_remap_backup.cd32_remap;
    for (int i = 0; i < 7; i++)
        mainMenu_cd32Map[i] = s_remap_backup.cd32_map[i];
    for (int c = 0; c < 4; c++) {
        mainMenu_custom_up[c] = s_remap_backup.up[c];
        mainMenu_custom_down[c] = s_remap_backup.down[c];
        mainMenu_custom_left[c] = s_remap_backup.left[c];
        mainMenu_custom_right[c] = s_remap_backup.right[c];
        mainMenu_custom_stickup[c] = s_remap_backup.sup[c];
        mainMenu_custom_stickdown[c] = s_remap_backup.sdown[c];
        mainMenu_custom_stickleft[c] = s_remap_backup.sleft[c];
        mainMenu_custom_stickright[c] = s_remap_backup.sright[c];
        mainMenu_custom_X[c] = s_remap_backup.x[c];
        mainMenu_custom_B[c] = s_remap_backup.b[c];
        mainMenu_custom_A[c] = s_remap_backup.a[c];
        mainMenu_custom_Y[c] = s_remap_backup.y[c];
        mainMenu_custom_L[c] = s_remap_backup.l[c];
        mainMenu_custom_R[c] = s_remap_backup.r[c];
    }
    mapback_custom_controls();
    remap_custom_controls();
    s_remap_backup.valid = 0;
    s_remap_applied_game[0] = '\0';
    s_active_remap_name[0] = '\0';
    s_remap_manual_override = 0;
}

static int vita_remap_save_as(void)
{
    char initial[128];
    initial[0] = '\0';
    if (s_active_remap_name[0] != '\0') {
        strncpy(initial, s_active_remap_name, sizeof(initial) - 1);
        initial[sizeof(initial) - 1] = '\0';
    } else {
        vita_get_game_label(initial, sizeof(initial));
        if (strcmp(initial, "No game loaded") == 0)
            initial[0] = '\0';
    }
    char *raw = kbdvita_get((char *)"Save Remap Profile As (e.g. Pinball Dreams):", initial, 64, 0);
    if (!raw || raw[0] == '\0')
        return -1;
    char clean[128];
    vita_remap_sanitize_name(raw, clean, sizeof(clean));
    if (clean[0] == '\0')
        return 0;
    char path[300];
    vita_remap_build_path_for_name(clean, path, sizeof(path));
    return vita_remap_save_to_path(path, clean, 1);
}

int vita_remap_browse_and_load(void)
{
    sceIoMkdir("ux0:/data/uae4all", 0777);
    sceIoMkdir("ux0:/data/uae4all/conf", 0777);
    char sel_path[512];
    sel_path[0] = '\0';
    int res = vita_gui_run_browser(sel_path, "ux0:/data/uae4all/conf", 13);
    if (res != 1 || sel_path[0] == '\0')
        return -1;
    if (!s_remap_backup.valid)
        vita_remap_capture_backup();
    return vita_remap_load_from_path(sel_path, 1) ? 1 : 0;
}

static int vita_remap_browse_and_delete(void)
{
    sceIoMkdir("ux0:/data/uae4all", 0777);
    sceIoMkdir("ux0:/data/uae4all/conf", 0777);
    char sel_path[512];
    sel_path[0] = '\0';
    int res = vita_gui_run_browser(sel_path, "ux0:/data/uae4all/conf", 13);
    if (res != 1 || sel_path[0] == '\0')
        return -1;
    char del_name[128];
    vita_remap_extract_display_name(sel_path, del_name, sizeof(del_name));
    char prompt[200];
    snprintf(prompt, sizeof(prompt), "Delete remap profile \"%s\"?", del_name);
    if (!vita_show_confirm_box("Delete Remap Profile", prompt, "Delete", "Cancel"))
        return -1;
    if (remove(sel_path) == 0) {
        if (s_active_remap_name[0] != '\0' && strcasecmp(s_active_remap_name, del_name) == 0) {
            s_active_remap_name[0] = '\0';
            s_remap_manual_override = 0;
        }
        return 1;
    }
    return 0;
}

void vita_remap_get_active_name(char *out, size_t out_size)
{
    if (!out || out_size == 0) return;
    if (s_active_remap_name[0] != '\0') {
        strncpy(out, s_active_remap_name, out_size - 1);
    } else {
        strncpy(out, "Default", out_size - 1);
    }
    out[out_size - 1] = '\0';
}

void vita_remap_apply_for_active_game(void)
{
    const char *cur_path = vita_get_active_game_path();
    if (!cur_path) cur_path = "";
    int media_changed = (strcmp(s_last_seen_game_path, cur_path) != 0);
    if (media_changed) {
        int prev_had_media = (s_last_seen_game_path[0] != '\0');
        strncpy(s_last_seen_game_path, cur_path, sizeof(s_last_seen_game_path) - 1);
        s_last_seen_game_path[sizeof(s_last_seen_game_path) - 1] = '\0';
        if (prev_had_media) {
            s_remap_manual_override = 0;
            s_active_remap_name[0] = '\0';
        }
    }
    if (s_remap_manual_override)
        return;
    char label[128];
    vita_get_game_label(label, sizeof(label));
    if (!mainMenu_autoLoadRemap) {
        if (s_remap_applied_game[0] != '\0')
            vita_remap_restore_backup();
        return;
    }
    if (strcmp(label, "No game loaded") == 0 || label[0] == '\0')
        return;
    if (s_remap_applied_game[0] != '\0' && strcmp(s_remap_applied_game, label) == 0)
        return;
    if (vita_remap_exists()) {
        if (!s_remap_backup.valid)
            vita_remap_capture_backup();
        if (vita_remap_load_game()) {
            strncpy(s_remap_applied_game, label, sizeof(s_remap_applied_game) - 1);
            s_remap_applied_game[sizeof(s_remap_applied_game) - 1] = '\0';
        }
    } else if (s_remap_applied_game[0] != '\0' || s_remap_backup.valid) {
        vita_remap_restore_backup();
    }
}

void vita_record_active_recent(void)
{
    char label[128];
    if (mainMenu_whdload_game[0] != '\0') {
        whdload_mark_recent(mainMenu_whdload_game);
        return;
    }
    vita_get_game_label(label, sizeof(label));
    if (label[0] != '\0' && strcmp(label, "No game loaded") != 0)
        whdload_mark_recent(label);
}
void vita_view_hardware(VitaInputState *input, int *selected_item)
{
    const int total_items = 14;
    if (*selected_item < 0) *selected_item = 0;
    if (*selected_item >= total_items) *selected_item = total_items - 1;

    if (input->pressed & SCE_CTRL_UP) {
        (*selected_item)--;
        if (*selected_item < 0) *selected_item = total_items - 1;
    }
    if (input->pressed & SCE_CTRL_DOWN) {
        (*selected_item)++;
        if (*selected_item >= total_items) *selected_item = 0;
    }

    int dir = 0;
    if (input->pressed & (SCE_CTRL_RIGHT | SCE_CTRL_CROSS)) dir = 1;
    if (input->pressed & SCE_CTRL_LEFT) dir = -1;

    if (dir != 0) {
        switch (*selected_item) {
            case 0:
                kickstart = (kickstart + dir + KICKSTART_ROM_COUNT) % KICKSTART_ROM_COUNT;
                bReloadKickstart = 1;
                vita_set_kickstart(kickstart, 1);
                break;
            case 1:
                mainMenu_CPU_model = (mainMenu_CPU_model + dir + 2) % 2;
                bReloadKickstart = 1;
                UpdateCPUModelSettings();
                break;
            case 2:
                mainMenu_CPU_speed = (mainMenu_CPU_speed + dir + 4) % 4;
                break;
            case 3: {
                int cs = mainMenu_chipset & 0x00ff;
                cs = (cs + dir + 3) % 3;
                mainMenu_chipset = (mainMenu_chipset & 0xff00) | cs;
                bReloadKickstart = 1;
                UpdateChipsetSettings();
                break;
            }
            case 4: {
                int blit = (mainMenu_chipset & 0xff00) >> 8;
                blit = (blit + dir + 3) % 3;
                mainMenu_chipset = (mainMenu_chipset & 0x00ff) | (blit << 8);
                UpdateChipsetSettings();
                break;
            }
            case 5:
                mainMenu_cycleExact = 1 - mainMenu_cycleExact;
                UpdateChipsetSettings();
                break;
            case 6:
                mainMenu_spriteCollisions = (mainMenu_spriteCollisions + dir + 2) % 2;
                break;
            case 7:
                mainMenu_chipMemory = (mainMenu_chipMemory + dir + 4) % 4;
                bReloadKickstart = 1;
                UpdateMemorySettings();
                break;
            case 8:
                mainMenu_fastMemory = (mainMenu_fastMemory + dir + 5) % 5;
                bReloadKickstart = 1;
                UpdateMemorySettings();
                break;
            case 9:
                mainMenu_slowMemory = (mainMenu_slowMemory + dir + 4) % 4;
                bReloadKickstart = 1;
                UpdateMemorySettings();
                break;
            case 10: {
                int s_idx = 0;
                if (!mainMenu_sound) s_idx = 0;
                else if (sound_rate == 22050) s_idx = 1;
                else if (sound_rate == 48000) s_idx = 3;
                else s_idx = 2;
                s_idx = (s_idx + dir + 4) % 4;
                if (s_idx == 0) {
                    mainMenu_sound = 0;
                } else if (s_idx == 1) {
                    mainMenu_sound = 1;
                    sound_rate = 22050;
                } else if (s_idx == 2) {
                    mainMenu_sound = 1;
                    sound_rate = 44100;
                } else {
                    mainMenu_sound = 1;
                    sound_rate = 48000;
                }
                getChanges();
                break;
            }
            case 11:
                mainMenu_soundStereo = 1 - mainMenu_soundStereo;
                getChanges();
                break;
            case 12:
                mainMenu_soundStereoSep = (mainMenu_soundStereoSep + dir + 4) % 4;
                getChanges();
                break;
            case 13:
                mainMenu_midiSynth = 1 - mainMenu_midiSynth;
                midi_synth_set_enabled(mainMenu_midiSynth);
                if (mainMenu_midiSynth)
                    vita_show_message_box("MIDI Synth", "Serial MIDI capture enabled. Games writing to SERDAT / serial port will play through the built-in synthesizer.", "OK (X)");
                break;
        }
        if (*selected_item <= 9)
            vita_mark_config_preserved();
    }

    float card_x = 20.0f;
    float card_w = VITA_SCREEN_W - 40.0f;
    const float start_y = VITA_LIST_START_Y;
    const float item_h = 44.0f;
    const float item_gap = 6.0f;
    const int visible_items = vita_list_visible_rows(start_y, item_h, item_gap);
    int first_item = *selected_item >= visible_items ? *selected_item - visible_items + 1 : 0;

    const char *ks_names[KICKSTART_ROM_COUNT] = {
        "Kickstart 1.2 (A500/A2000)", "Kickstart 1.3 (A500/A2000)", "Kickstart 2.04 (A500+)",
        "Kickstart 3.1 (A1200)", "Custom ROM", "AROS ROM", "Kickstart 3.1 CD32",
        "Kickstart 1.1 NTSC (A1000)", "Kickstart 1.1 PAL (A1000)", "Kickstart 1.2 (A500)",
        "Kickstart 2.04 (A500+)", "Kickstart 2.05 (A600)", "Kickstart 3.1 (A600)",
        "Kickstart 3.0 (A1200)", "Kickstart 3.1 (A1200)", "Kickstart 3.0 (A4000)",
        "Kickstart 3.1 (A4000)", "Kickstart 1.3 + CDTV Extended ROM"
    };
    const char *cpu_names[2] = { "Motorola 68000 (7 MHz base)", "Motorola 68020 (14 MHz AGA base)" };
    const char *cpu_speeds[4] = { "Standard 7 MHz (1x)", "Turbo 14 MHz (2x - WHDLoad recommended)", "Turbo 28 MHz (4x)", "Max 56 MHz (8x)" };
    const char *chipset_names[3] = { "OCS (Original Chip Set)", "ECS (Enhanced Chip Set)", "AGA (Advanced Graphics)" };
    const char *blitter_names[3] = { "Normal (Accurate)", "Immediate (Fast / Fixes Golden Axe, Spindizzy...)", "Improved (Partial)" };
    const char *sprite_col_names[2] = { "Disabled (Fast)", "Enabled (Space Taxi 3, etc.)" };
    const char *chip_ram_names[4] = { "512 KB (Standard)", "1 MB", "2 MB (Expanded)", "None" };
    const char *fast_ram_names[5] = { "None", "1 MB", "2 MB", "4 MB (AGA recommended)", "8 MB" };
    const char *slow_ram_names[4] = { "None", "512 KB (Trapdoor)", "1 MB", "1.5 MB" };
    const char *sound_out_names[4] = { "Disabled (Mute)", "22050 Hz (Low)", "44100 Hz (Standard Quality)", "48000 Hz (High Quality)" };
    const char *sound_stereo_names[2] = { "Mono", "Stereo" };
    const char *stereo_sep_names[4] = { "25% Separation", "50% (Recommended for Headphones)", "75% Separation", "100% (Hard Amiga L/R)" };
    int curr_sound_idx = 0;
    if (!mainMenu_sound) curr_sound_idx = 0;
    else if (sound_rate == 22050) curr_sound_idx = 1;
    else if (sound_rate == 48000) curr_sound_idx = 3;
    else curr_sound_idx = 2;

    int curr_chipset_idx = mainMenu_chipset & 0x00ff;
    if (curr_chipset_idx < 0 || curr_chipset_idx > 2) curr_chipset_idx = 0;

    int curr_blitter_idx = (mainMenu_chipset & 0xff00) >> 8;
    if (curr_blitter_idx < 0 || curr_blitter_idx > 2) curr_blitter_idx = 0;

    for (int i = 0; i < visible_items; i++) {
        int item = first_item + i;
        if (item >= total_items) break;
        float y = start_y + (float)i * (item_h + item_gap);
        bool focused = (*selected_item == item);
        switch (item) {
            case 0:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Kickstart ROM", ks_names[kickstart % KICKSTART_ROM_COUNT], focused);
                break;
            case 1:
                vita_draw_selector_item(card_x, y, card_w, item_h, "CPU Architecture", cpu_names[mainMenu_CPU_model % 2], focused);
                break;
            case 2:
                vita_draw_selector_item(card_x, y, card_w, item_h, "CPU Clock Speed", cpu_speeds[mainMenu_CPU_speed % 4], focused);
                break;
            case 3:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Amiga Chipset", chipset_names[curr_chipset_idx], focused);
                break;
            case 4:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Blitter Mode", blitter_names[curr_blitter_idx], focused);
                break;
            case 5:
                vita_draw_switch_item(card_x, y, card_w, item_h, "Cycle-Exact (Accurate Blitter)", mainMenu_cycleExact == 1, focused);
                break;
            case 6:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Sprite Collisions", sprite_col_names[mainMenu_spriteCollisions % 2], focused);
                break;
            case 7:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Chip RAM", chip_ram_names[mainMenu_chipMemory % 4], focused);
                break;
            case 8:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Fast RAM", fast_ram_names[mainMenu_fastMemory % 5], focused);
                break;
            case 9:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Slow / Trapdoor RAM", slow_ram_names[mainMenu_slowMemory % 4], focused);
                break;
            case 10:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Audio Output", sound_out_names[curr_sound_idx], focused);
                break;
            case 11:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Audio Channels", sound_stereo_names[mainMenu_soundStereo % 2], focused);
                break;
            case 12:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Stereo Separation", stereo_sep_names[mainMenu_soundStereoSep % 4], focused);
                break;
            case 13:
                vita_draw_switch_item(card_x, y, card_w, item_h, "MIDI / MT-32 Synth Emulation", mainMenu_midiSynth == 1, focused);
                break;
        }
    }
    vita_draw_list_page_indicator(*selected_item, total_items, visible_items);
}
void vita_view_cd32(VitaInputState *input, int *selected_item)
{
    const int total_items = 14;
    if (*selected_item < 0) *selected_item = 0;
    if (*selected_item >= total_items) *selected_item = total_items - 1;
    if (input->pressed & SCE_CTRL_UP) {
        (*selected_item)--;
        if (*selected_item < 0) *selected_item = total_items - 1;
    }
    if (input->pressed & SCE_CTRL_DOWN) {
        (*selected_item)++;
        if (*selected_item >= total_items) *selected_item = 0;
    }
    if (input->pressed & SCE_CTRL_CROSS && *selected_item == 0) {
        char new_file[512];
        new_file[0] = 0;
        int res = vita_gui_run_browser(new_file, currentDir, 8);
        input->pressed = 0;
        if (res == 1) {
            if (cdrom_open_image(new_file)) {
                mainMenu_whdload_game[0] = 0;
                vita_eject_all_floppies();
                int loaded_cfg = vita_try_load_media_config(3);
                if (!loaded_cfg) {
                    ApplyCd32Profile();
                    vita_mark_config_preserved();
                }
                int ks_loaded = vita_set_kickstart(kickstart, 0);
                bReloadKickstart = 1;
                if (!ks_loaded)
                    vita_show_kickstart_missing_box("CD inserted, but Amiga CD32 Kickstart & Extended ROM are missing.", "kick40060.CD32 + .ext", 4);
                else if (loaded_cfg)
                    vita_show_message_box("CD32 Config Loaded", "CD image inserted and saved game configuration loaded.", "OK (X)");
                else if (cdrom_get_disc_count() > 1)
                    vita_show_message_box("CD32 Playlist", "M3U playlist inserted and CD32 profile applied.", "OK (X)");
                else
                    vita_show_message_box("CD32 Image", "CD image inserted and CD32 profile applied.", "OK (X)");
            } else
                vita_show_message_box("CD32 Image Error", "The selected image could not be opened.", "OK (X)");
        }
    }
    if ((input->pressed & SCE_CTRL_CROSS && *selected_item == 1) || (input->pressed & SCE_CTRL_TRIANGLE && (*selected_item == 0 || *selected_item == 1))) {
        cdrom_close_image();
        vita_show_message_box("CD32 Image", "CD image ejected.", "OK (X)");
        input->pressed = 0;
    }
    if (*selected_item == 2 && cdrom_get_disc_count() > 1) {
        int disc_step = 0;
        if (input->pressed & SCE_CTRL_RIGHT) disc_step = 1;
        if (input->pressed & SCE_CTRL_LEFT) disc_step = -1;
        if (disc_step != 0)
            cdrom_select_disc(cdrom_get_current_disc() + disc_step);
    }
    if (input->pressed & SCE_CTRL_CROSS && *selected_item == 3) {
        ApplyCd32Profile();
        vita_eject_all_floppies();
        vita_set_kickstart(kickstart, 0);
        bReloadKickstart = 1;
        vita_mark_config_preserved();
        vita_show_message_box("CD32 Preset", "Amiga CD32 profile applied.", "OK (X)");
        input->pressed = 0;
    }
    if (input->pressed & SCE_CTRL_SQUARE && *selected_item == 3) {
        ApplyCd32Profile();
        bReloadKickstart = 1;
        vita_mark_config_preserved();
        vita_show_message_box("CD32 Preset", "Amiga CD32 profile applied.", "OK (X)");
        input->pressed = 0;
    }
    if (input->pressed & SCE_CTRL_CROSS && *selected_item == 4) {
        remove("ux0:/data/uae4all/saves/cd32.nvram");
        vita_show_message_box("CD32 NVRAM", "CD32 NVRAM cleared.", "OK (X)");
        input->pressed = 0;
    }
    if (input->pressed & SCE_CTRL_CROSS && *selected_item == 5) {
        char info[256];
        if (cdrom_is_inserted)
            snprintf(info, sizeof(info), "Inserted: %s Disc %d di %d", get_filename_only(current_cd_image), cdrom_get_current_disc() + 1, cdrom_get_disc_count());
        else
            snprintf(info, sizeof(info), "No disc inserted. Insert ISO CUE BIN CHD M3U.");
        vita_show_message_box("CD32 Status", info, "OK (X)");
        input->pressed = 0;
    }
    int dir = 0;
    if (input->pressed & SCE_CTRL_RIGHT) dir = 1;
    if (input->pressed & SCE_CTRL_LEFT) dir = -1;
    if (dir != 0 && *selected_item == 2 && cdrom_get_disc_count() > 1) {
        cdrom_select_disc(cdrom_get_current_disc() + dir);
    }
    if (dir != 0 && *selected_item == 6) {
        mainMenu_cd32Remap = 1 - mainMenu_cd32Remap;
    }
    if (dir != 0 && *selected_item >= 7 && *selected_item <= 13) {
        int idx = *selected_item - 7;
        mainMenu_cd32Map[idx] = vita_cd32_cycle_source(mainMenu_cd32Map[idx], dir);
        mainMenu_cd32Remap = 1;
    }
    float card_x = 20.0f;
    float card_w = VITA_SCREEN_W - 40.0f;
    const float start_y = VITA_LIST_START_Y;
    const float item_h = 44.0f;
    const float item_gap = 6.0f;
    const int visible_items = vita_list_visible_rows(start_y, item_h, item_gap);
    int first_item = *selected_item >= visible_items ? *selected_item - visible_items + 1 : 0;
    char cd_image_buf[160];
    const char *cd_image_name = "No image selected";
    if (current_cd_image[0]) {
        if (cdrom_get_disc_count() > 1) {
            const char *disc_path = cdrom_get_disc_path(cdrom_get_current_disc());
            if (!disc_path) disc_path = current_cd_image;
            snprintf(cd_image_buf, sizeof(cd_image_buf), "Disc %d di %d: %s", cdrom_get_current_disc() + 1, cdrom_get_disc_count(), get_filename_only(disc_path));
        } else
            snprintf(cd_image_buf, sizeof(cd_image_buf), "%s", get_filename_only(current_cd_image));
        cd_image_name = cd_image_buf;
    }
    char disc_buf[64];
    if (cdrom_get_disc_count() > 1)
        snprintf(disc_buf, sizeof(disc_buf), "Disc %d di %d", cdrom_get_current_disc() + 1, cdrom_get_disc_count());
    else if (cdrom_is_inserted)
        snprintf(disc_buf, sizeof(disc_buf), "Single disc");
    else
        snprintf(disc_buf, sizeof(disc_buf), "Empty");
    for (int i = 0; i < visible_items; i++) {
        int item = first_item + i;
        if (item >= total_items) break;
        float y = start_y + (float)i * (item_h + item_gap);
        bool focused = (*selected_item == item);
        if (item == 0)
            vita_draw_selector_item(card_x, y, card_w, item_h, "CD32 CD Image", cd_image_name, focused);
        else if (item == 1)
            vita_draw_button_item(card_x, y, card_w, item_h, "Eject CD32 Disc", "Remove current disc", "EJECT", focused, false);
        else if (item == 2)
            vita_draw_selector_item(card_x, y, card_w, item_h, "CD32 Disc Select", disc_buf, focused);
        else if (item == 3)
            vita_draw_button_item(card_x, y, card_w, item_h, "Apply CD32 Preset", "68020 AGA Akiko CD32 ROM", "APPLY", focused, false);
        else if (item == 4)
            vita_draw_button_item(card_x, y, card_w, item_h, "Reset CD32 NVRAM", "Clear 1KB saves", "RESET", focused, false);
        else if (item == 5)
            vita_draw_button_item(card_x, y, card_w, item_h, "CD32 Status", "Show disc and drive state", "INFO", focused, false);
        else if (item == 6)
            vita_draw_switch_item(card_x, y, card_w, item_h, "CD32 Pad Remap", mainMenu_cd32Remap == 1, focused);
        else if (item == 7)
            vita_draw_selector_item(card_x, y, card_w, item_h, "CD32 Blue", vita_cd32_source_name(mainMenu_cd32Map[0]), focused);
        else if (item == 8)
            vita_draw_selector_item(card_x, y, card_w, item_h, "CD32 Red", vita_cd32_source_name(mainMenu_cd32Map[1]), focused);
        else if (item == 9)
            vita_draw_selector_item(card_x, y, card_w, item_h, "CD32 Yellow", vita_cd32_source_name(mainMenu_cd32Map[2]), focused);
        else if (item == 10)
            vita_draw_selector_item(card_x, y, card_w, item_h, "CD32 Green", vita_cd32_source_name(mainMenu_cd32Map[3]), focused);
        else if (item == 11)
            vita_draw_selector_item(card_x, y, card_w, item_h, "CD32 Forward", vita_cd32_source_name(mainMenu_cd32Map[4]), focused);
        else if (item == 12)
            vita_draw_selector_item(card_x, y, card_w, item_h, "CD32 Reverse", vita_cd32_source_name(mainMenu_cd32Map[5]), focused);
        else if (item == 13)
            vita_draw_selector_item(card_x, y, card_w, item_h, "CD32 Play", vita_cd32_source_name(mainMenu_cd32Map[6]), focused);
    }
    vita_draw_list_page_indicator(*selected_item, total_items, visible_items);
}
void vita_view_display(VitaInputState *input, int *selected_item)
{
    const int total_items = mainMenu_vitaExpertMode ? 14 : 5;
    const float start_y = VITA_LIST_START_Y;
    const float item_h = VITA_LIST_ITEM_H;
    const float item_gap = VITA_LIST_ITEM_GAP;
    const int visible_items = vita_list_visible_rows(start_y, item_h, item_gap);
    if (*selected_item < 0) *selected_item = 0;
    if (*selected_item >= total_items) *selected_item = total_items - 1;

    if (input->pressed & SCE_CTRL_UP) {
        (*selected_item)--;
        if (*selected_item < 0) *selected_item = total_items - 1;
    }
    if (input->pressed & SCE_CTRL_DOWN) {
        (*selected_item)++;
        if (*selected_item >= total_items) *selected_item = 0;
    }

    int dir = 0;
    if (input->pressed & (SCE_CTRL_RIGHT | SCE_CTRL_CROSS)) dir = 1;
    if (input->pressed & SCE_CTRL_LEFT) dir = -1;

    if (dir != 0) {
        switch (*selected_item) {
            case 0:
                mainMenu_displayAuto = (mainMenu_displayAuto + dir + 2) % 2;
                break;
            case 1:
                mainMenu_shader = vita_shader_cycle(mainMenu_shader, dir);
                break;
            case 2:
                mainMenu_vitaCrtCurvature = 1 - mainMenu_vitaCrtCurvature;
                vita_crt_curvature_save();
                break;
            case 3:
                mainMenu_ntsc = (mainMenu_ntsc + dir + 2) % 2;
                break;
            case 4:
                mainMenu_showStatus = (mainMenu_showStatus + dir + 4) % 4;
                break;
            case 5: {
                if (!mainMenu_displayAuto) {
                    int width_group = (presetModeId / 10 + dir + 6) % 6;
                    int height_mode = presetModeId % 10;
                    SetPresetMode(width_group * 10 + height_mode);
                }
                break;
            }
            case 6: {
                if (!mainMenu_displayAuto) {
                    int width_group = (presetModeId / 10) * 10;
                    int height_mode = (presetModeId % 10 + dir + 9) % 9;
                    SetPresetMode(width_group + height_mode);
                }
                break;
            }
            case 7:
                if (!mainMenu_displayAuto) {
                    mainMenu_autoCrop = (mainMenu_autoCrop + dir + 2) % 2;
                }
                break;
            case 8:
                mainMenu_frameskip += dir;
                if (mainMenu_frameskip < 0) mainMenu_frameskip = 8;
                if (mainMenu_frameskip > 8) mainMenu_frameskip = 0;
                break;
            case 9:
                mainMenu_cutLeft += dir;
                if (mainMenu_cutLeft < 0) mainMenu_cutLeft = 0;
                if (mainMenu_cutLeft > 100) mainMenu_cutLeft = 100;
                break;
            case 10:
                mainMenu_cutRight += dir;
                if (mainMenu_cutRight < 0) mainMenu_cutRight = 0;
                if (mainMenu_cutRight > 100) mainMenu_cutRight = 100;
                break;
            case 11:
                if (!mainMenu_displayAuto) {
                    moveY += dir;
                    if (moveY < -40) moveY = -40;
                    if (moveY > 128) moveY = 128;
                }
                break;
            case 12:
                if (!mainMenu_displayAuto) {
                    mainMenu_screenOffsetY += dir * 8;
                    if (mainMenu_screenOffsetY < -128) mainMenu_screenOffsetY = -128;
                    if (mainMenu_screenOffsetY > 128) mainMenu_screenOffsetY = 128;
                }
                break;
            case 13:
                if (!mainMenu_displayAuto) {
                    mainMenu_screenOffsetX += dir * 8;
                    if (mainMenu_screenOffsetX < -128) mainMenu_screenOffsetX = -128;
                    if (mainMenu_screenOffsetX > 128) mainMenu_screenOffsetX = 128;
                }
                break;
        }
        getChanges();
    }

    float card_x = 20.0f;
    float card_w = VITA_SCREEN_W - 40.0f;
    int first_item = *selected_item >= visible_items ? *selected_item - visible_items + 1 : 0;

    const char *ntsc_names[2] = { "PAL (50 Hz European Standard)", "NTSC (60 Hz US Standard)" };
    const char *status_names[4] = { "Bottom Bar (Floppy LED & FPS)", "Top Bar (LED blocks)", "Disabled (Clean Screen)", "Vertical Bar" };
    const char *width_names[6] = {
        "320 px (Low-Res)", "640 px (Hi-Res)", "352 px (Low-Res)",
        "704 px (Hi-Res)", "384 px (Low-Res)", "768 px (Hi-Res)"
    };

    char aspect_mode[64];
    if (presetModeId % 10 == 7)
        snprintf(aspect_mode, sizeof(aspect_mode), "Fullscreen 16:9 - %s", presetMode);
    else if (presetModeId % 10 == 8)
        snprintf(aspect_mode, sizeof(aspect_mode), "5:4 Correct - %s", presetMode);
    else
        snprintf(aspect_mode, sizeof(aspect_mode), "4:3 Correct - %s", presetMode);

    char vertical_position[32];
    snprintf(vertical_position, sizeof(vertical_position), "%d (higher = up)", moveY);

    char screen_offset_y[64];
    if (mainMenu_screenOffsetY < 0)
        snprintf(screen_offset_y, sizeof(screen_offset_y), "%d px up", mainMenu_screenOffsetY);
    else if (mainMenu_screenOffsetY > 0)
        snprintf(screen_offset_y, sizeof(screen_offset_y), "+%d px down", mainMenu_screenOffsetY);
    else
        snprintf(screen_offset_y, sizeof(screen_offset_y), "0 px (centered at top)");

    char screen_offset_x[64];
    if (mainMenu_screenOffsetX < 0)
        snprintf(screen_offset_x, sizeof(screen_offset_x), "%d px left", mainMenu_screenOffsetX);
    else if (mainMenu_screenOffsetX > 0)
        snprintf(screen_offset_x, sizeof(screen_offset_x), "+%d px right", mainMenu_screenOffsetX);
    else
        snprintf(screen_offset_x, sizeof(screen_offset_x), "0 px (centered)");

    char frameskip_value[16];
    snprintf(frameskip_value, sizeof(frameskip_value), "%d", mainMenu_frameskip);

    char cut_left_value[16];
    snprintf(cut_left_value, sizeof(cut_left_value), "%d px", mainMenu_cutLeft);

    char cut_right_value[16];
    snprintf(cut_right_value, sizeof(cut_right_value), "%d px", mainMenu_cutRight);

    const char *item_titles[14] = {
        "Game Display Mode",
        "Display Shader / Filter",
        "CRT Curvature (CRT Filters)",
        "Screen Refresh & Region",
        "Status Bar (Floppy LED/FPS)",
        "Horizontal Resolution",
        "Vertical Lines & Aspect",
        "Auto Center",
        "Frameskip",
        "Overscan Cut Left",
        "Overscan Cut Right",
        "Vertical Position",
        "Game Screen Offset Y",
        "Game Screen Offset X"
    };
    const char *item_values[14] = {
        mainMenu_displayAuto ? "Auto (DIW / Overscan Fit)" : "Manual",
        vita_shader_label(mainMenu_shader),
        mainMenu_vitaCrtCurvature ? "Curved Tube (Rounded Borders)" : "Flat Screen",
        ntsc_names[mainMenu_ntsc % 2],
        status_names[mainMenu_showStatus % 4],
        mainMenu_displayAuto ? "[Auto Dynamic]" : width_names[(presetModeId / 10) % 6],
        mainMenu_displayAuto ? "[Auto Fit]" : aspect_mode,
        mainMenu_displayAuto ? "[Auto Managed]" : (mainMenu_autoCrop ? "Enabled (Auto Fit)" : "Disabled (Manual)"),
        frameskip_value,
        cut_left_value,
        cut_right_value,
        mainMenu_displayAuto ? "[Auto Centered]" : vertical_position,
        mainMenu_displayAuto ? "[Auto Centered]" : screen_offset_y,
        mainMenu_displayAuto ? "[Auto Centered]" : screen_offset_x
    };

    for (int i = 0; i < visible_items; i++) {
        int item = first_item + i;
        if (item >= total_items) break;
        vita_draw_selector_item(card_x, start_y + (float)i * (item_h + item_gap), card_w, item_h,
            item_titles[item], item_values[item], *selected_item == item);
    }

    vita_draw_list_page_indicator(*selected_item, total_items, visible_items);
}

static bool s_custom_controls_modal_open = false;
static int s_custom_modal_selected = 0;
static int s_custom_template_idx = 0;

typedef struct {
    const char *name;
    int x;
    int b;
    int a;
    int y;
    int l;
    int r;
} VitaControlTemplate;

static const VitaControlTemplate s_control_templates[4] = {
    { "Default Amiga", -3, -4, 23, 27, 0, 0 },
    { "Platformer (Cross=Jump)", -5, -4, -3, 23, 27, 26 },
    { "Pinball (L/R Flippers)", -6, -3, 23, 87, 33, 34 },
    { "Action + Quick Keys", -3, -4, 23, 26, 27, 87 }
};

static void vita_apply_control_template(int c, int tmpl_id)
{
    if (c < 0 || c >= MAX_NUM_CONTROLLERS) c = 0;
    if (tmpl_id < 0 || tmpl_id >= 4) tmpl_id = 0;
    const VitaControlTemplate *t = &s_control_templates[tmpl_id];
    mainMenu_custom_up[c] = -5;
    mainMenu_custom_down[c] = -6;
    mainMenu_custom_left[c] = -7;
    mainMenu_custom_right[c] = -8;
    mainMenu_custom_stickup[c] = -5;
    mainMenu_custom_stickdown[c] = -6;
    mainMenu_custom_stickleft[c] = -7;
    mainMenu_custom_stickright[c] = -8;
    mainMenu_custom_X[c] = t->x;
    mainMenu_custom_B[c] = t->b;
    mainMenu_custom_A[c] = t->a;
    mainMenu_custom_Y[c] = t->y;
    mainMenu_custom_L[c] = t->l;
    mainMenu_custom_R[c] = t->r;
}

void vita_view_controls(VitaInputState *input, int *selected_item)
{
    static const int s_mouse_mult_table[] = { 25, 50, 75, 100, 125, 150, 200, 300, 400 };
    static const int s_num_mouse_mults = sizeof(s_mouse_mult_table) / sizeof(s_mouse_mult_table[0]);

    if (s_custom_controls_modal_open) {
        const int m_total_items = 19;
        if (s_custom_modal_selected < 0) s_custom_modal_selected = 0;
        if (s_custom_modal_selected >= m_total_items) s_custom_modal_selected = m_total_items - 1;

        if (input->pressed & SCE_CTRL_UP) {
            s_custom_modal_selected--;
            if (s_custom_modal_selected < 0) s_custom_modal_selected = m_total_items - 1;
        }
        if (input->pressed & SCE_CTRL_DOWN) {
            s_custom_modal_selected++;
            if (s_custom_modal_selected >= m_total_items) s_custom_modal_selected = 0;
        }

        int c = mainMenu_custom_currentlyEditingControllerNr;
        if (c < 0 || c >= MAX_NUM_CONTROLLERS) c = 0;

        if (input->pressed & SCE_CTRL_CIRCLE) {
            s_custom_controls_modal_open = false;
            mapback_custom_controls();
            remap_custom_controls();
            return;
        }

        if (input->pressed & SCE_CTRL_CROSS && s_custom_modal_selected == 18) {
            s_custom_template_idx = 0;
            vita_apply_control_template(c, 0);
            mapback_custom_controls();
            remap_custom_controls();
            vita_show_message_box("Controls Reset", "Controller mappings reset to default Amiga layout.", "OK (X)");
        }

        int dir = 0;
        if (input->pressed & (SCE_CTRL_RIGHT | SCE_CTRL_CROSS)) dir = 1;
        if (input->pressed & SCE_CTRL_LEFT) dir = -1;

        if (dir != 0) {
            switch (s_custom_modal_selected) {
                case 0:
                    mainMenu_customControls = 1 - mainMenu_customControls;
                    break;
                case 1:
                    mainMenu_custom_currentlyEditingControllerNr = (mainMenu_custom_currentlyEditingControllerNr + dir + 4) % 4;
                    break;
                case 2:
                    mainMenu_custom_controlSet = (mainMenu_custom_controlSet + dir + 6) % 6;
                    remap_custom_controls();
                    break;
                case 3:
                    mainMenu_custom_up[c] = vita_cycle_custom_action(mainMenu_custom_up[c], dir);
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
                case 4:
                    mainMenu_custom_down[c] = vita_cycle_custom_action(mainMenu_custom_down[c], dir);
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
                case 5:
                    mainMenu_custom_left[c] = vita_cycle_custom_action(mainMenu_custom_left[c], dir);
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
                case 6:
                    mainMenu_custom_right[c] = vita_cycle_custom_action(mainMenu_custom_right[c], dir);
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
                case 7:
                    mainMenu_custom_stickup[c] = vita_cycle_custom_action(mainMenu_custom_stickup[c], dir);
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
                case 8:
                    mainMenu_custom_stickdown[c] = vita_cycle_custom_action(mainMenu_custom_stickdown[c], dir);
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
                case 9:
                    mainMenu_custom_stickleft[c] = vita_cycle_custom_action(mainMenu_custom_stickleft[c], dir);
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
                case 10:
                    mainMenu_custom_stickright[c] = vita_cycle_custom_action(mainMenu_custom_stickright[c], dir);
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
                case 11:
                    mainMenu_custom_X[c] = vita_cycle_custom_action(mainMenu_custom_X[c], dir);
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
                case 12:
                    mainMenu_custom_B[c] = vita_cycle_custom_action(mainMenu_custom_B[c], dir);
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
                case 13:
                    mainMenu_custom_A[c] = vita_cycle_custom_action(mainMenu_custom_A[c], dir);
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
                case 14:
                    mainMenu_custom_Y[c] = vita_cycle_custom_action(mainMenu_custom_Y[c], dir);
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
                case 15:
                    mainMenu_custom_L[c] = vita_cycle_custom_action(mainMenu_custom_L[c], dir);
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
                case 16:
                    mainMenu_custom_R[c] = vita_cycle_custom_action(mainMenu_custom_R[c], dir);
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
                case 17:
                    s_custom_template_idx = (s_custom_template_idx + dir + 4) % 4;
                    vita_apply_control_template(c, s_custom_template_idx);
                    mainMenu_customControls = 1;
                    mapback_custom_controls();
                    remap_custom_controls();
                    break;
            }
            if (s_custom_modal_selected >= 3 && s_custom_modal_selected <= 17)
                mainMenu_customControls = 1;
        }

        c = mainMenu_custom_currentlyEditingControllerNr;
        if (c < 0 || c >= MAX_NUM_CONTROLLERS) c = 0;

        const char *controller_names[4] = { "Controller 1 (Primary / Vita Controls)", "Controller 2 (External / DualShock)", "Controller 3", "Controller 4" };
        const char *profile_names[6] = { "Profile 1", "Profile 2", "Profile 3", "Profile 4", "Profile 5", "Profile 6" };

        vita_draw_rounded_rect(20.0f, 20.0f, VITA_SCREEN_W - 40.0f, VITA_SCREEN_H - 40.0f, 12.0f, RGBA8(14, 18, 26, 250));
        vita_draw_card_custom(20.0f, 20.0f, VITA_SCREEN_W - 40.0f, VITA_SCREEN_H - 40.0f, RGBA8(14, 18, 26, 250), VITA_COLOR_FOCUS_BORDER);

        vita_draw_badge(40.0f, 32.0f, "CONTROLLERS", VITA_COLOR_AMIGA_RED, VITA_COLOR_TEXT_WHITE);
        vita_draw_text_centered(VITA_SCREEN_W * 0.5f, 35.0f, VITA_COLOR_TEXT_WHITE, 1.15f, "CUSTOM CONTROLS REMAPPING (4 PAD)");
        vita_draw_text_centered(VITA_SCREEN_W * 0.5f, 62.0f, VITA_COLOR_TEXT_MUTED, 0.72f, "Press O to Close and Save  |  D-PAD Left/Right to Cycle Actions");

        float m_card_x = 40.0f;
        float m_card_w = VITA_SCREEN_W - 80.0f;
        const float m_start_y = 88.0f;
        const float m_item_h = 40.0f;
        const float m_item_gap = 4.0f;
        const int m_visible = 8;
        int m_first = s_custom_modal_selected >= m_visible ? s_custom_modal_selected - m_visible + 1 : 0;

        for (int i = 0; i < m_visible; i++) {
            int item = m_first + i;
            if (item >= m_total_items) break;
            float y = m_start_y + (float)i * (m_item_h + m_item_gap);
            bool focused = (s_custom_modal_selected == item);
            switch (item) {
                case 0:
                    vita_draw_switch_item(m_card_x, y, m_card_w, m_item_h, "Custom Controls Master Toggle", mainMenu_customControls == 1, focused);
                    break;
                case 1:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Active Controller to Edit", controller_names[c], focused);
                    break;
                case 2:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Active Control Profile", profile_names[mainMenu_custom_controlSet % 6], focused);
                    break;
                case 3:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Map D-Pad UP", vita_get_custom_action_name(mainMenu_custom_up[c]), focused);
                    break;
                case 4:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Map D-Pad DOWN", vita_get_custom_action_name(mainMenu_custom_down[c]), focused);
                    break;
                case 5:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Map D-Pad LEFT", vita_get_custom_action_name(mainMenu_custom_left[c]), focused);
                    break;
                case 6:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Map D-Pad RIGHT", vita_get_custom_action_name(mainMenu_custom_right[c]), focused);
                    break;
                case 7:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Map Left Stick UP", vita_get_custom_action_name(mainMenu_custom_stickup[c]), focused);
                    break;
                case 8:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Map Left Stick DOWN", vita_get_custom_action_name(mainMenu_custom_stickdown[c]), focused);
                    break;
                case 9:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Map Left Stick LEFT", vita_get_custom_action_name(mainMenu_custom_stickleft[c]), focused);
                    break;
                case 10:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Map Left Stick RIGHT", vita_get_custom_action_name(mainMenu_custom_stickright[c]), focused);
                    break;
                case 11:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Map CROSS (Fire 1)", vita_get_custom_action_name(mainMenu_custom_X[c]), focused);
                    break;
                case 12:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Map CIRCLE (Fire 2)", vita_get_custom_action_name(mainMenu_custom_B[c]), focused);
                    break;
                case 13:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Map SQUARE (Space)", vita_get_custom_action_name(mainMenu_custom_A[c]), focused);
                    break;
                case 14:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Map TRIANGLE (VKBD)", vita_get_custom_action_name(mainMenu_custom_Y[c]), focused);
                    break;
                case 15:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Map L Trigger", vita_get_custom_action_name(mainMenu_custom_L[c]), focused);
                    break;
                case 16:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Map R Trigger", vita_get_custom_action_name(mainMenu_custom_R[c]), focused);
                    break;
                case 17:
                    vita_draw_selector_item(m_card_x, y, m_card_w, m_item_h, "Apply Quick Control Template", s_control_templates[s_custom_template_idx].name, focused);
                    break;
                case 18:
                    vita_draw_button_item(m_card_x, y, m_card_w, m_item_h, "Reset Controller Mappings to Default", "Restore standard Amiga layout for this controller", "RESET", focused, false);
                    break;
            }
        }
        vita_draw_list_page_indicator(s_custom_modal_selected, m_total_items, m_visible);
        return;
    }

    const int total_items = 23;
    if (*selected_item < 0) *selected_item = 0;
    if (*selected_item >= total_items) *selected_item = total_items - 1;

    if (input->pressed & SCE_CTRL_UP) {
        (*selected_item)--;
        if (*selected_item < 0) *selected_item = total_items - 1;
    }
    if (input->pressed & SCE_CTRL_DOWN) {
        (*selected_item)++;
        if (*selected_item >= total_items) *selected_item = 0;
    }

    if (input->pressed & SCE_CTRL_CROSS && *selected_item == 0) {
        s_custom_controls_modal_open = true;
        s_custom_modal_selected = 0;
        return;
    }
    if (input->pressed & SCE_CTRL_CROSS && *selected_item == 16) {
        if (vita_remap_save_game())
            vita_show_message_box("Per-Game Remap", "Remap saved for the active game file.", "OK (X)");
        else
            vita_show_message_box("Per-Game Remap", "No active game file loaded to save remap.", "OK (X)");
        input->pressed = 0;
        return;
    }
    if (input->pressed & SCE_CTRL_CROSS && *selected_item == 17) {
        int res = vita_remap_save_as();
        if (res == 1) {
            char msg[192];
            snprintf(msg, sizeof(msg), "Remap profile \"%s\" saved in conf/.", s_active_remap_name);
            vita_show_message_box("Named Remap Profile", msg, "OK (X)");
        } else if (res == 0) {
            vita_show_message_box("Named Remap Profile", "Failed to save remap profile.", "OK (X)");
        }
        input->pressed = 0;
        return;
    }
    if (input->pressed & SCE_CTRL_CROSS && *selected_item == 18) {
        int res = vita_remap_browse_and_load();
        if (res == 1) {
            char msg[192];
            snprintf(msg, sizeof(msg), "Remap profile \"%s\" loaded and active.", s_active_remap_name);
            vita_show_message_box("Named Remap Profile", msg, "OK (X)");
        } else if (res == 0) {
            vita_show_message_box("Named Remap Profile", "Invalid or unreadable remap .cfg file.", "OK (X)");
        }
        input->pressed = 0;
        return;
    }
    if (input->pressed & SCE_CTRL_CROSS && *selected_item == 19) {
        if (vita_remap_load_game())
            vita_show_message_box("Per-Game Remap", "Remap loaded for the active game file.", "OK (X)");
        else
            vita_show_message_box("Per-Game Remap", "No remap found for the active game file.", "OK (X)");
        input->pressed = 0;
        return;
    }
    if (input->pressed & SCE_CTRL_CROSS && *selected_item == 20) {
        int res = vita_remap_browse_and_delete();
        if (res == 1)
            vita_show_message_box("Delete Remap Profile", "Selected remap profile deleted.", "OK (X)");
        else if (res == 0)
            vita_show_message_box("Delete Remap Profile", "Failed to delete selected remap profile.", "OK (X)");
        input->pressed = 0;
        return;
    }

    int dir = 0;
    if (input->pressed & (SCE_CTRL_RIGHT | SCE_CTRL_CROSS)) dir = 1;
    if (input->pressed & SCE_CTRL_LEFT) dir = -1;

    if (dir != 0) {
        switch (*selected_item) {
            case 0:
                s_custom_controls_modal_open = true;
                s_custom_modal_selected = 0;
                break;
            case 1:
                mainMenu_joyPort = (mainMenu_joyPort == 1) ? 2 : 1;
                break;
            case 2:
                mainMenu_mouseEmulation = 1 - mainMenu_mouseEmulation;
                break;
            case 3:
                mainMenu_leftStickMouse = 1 - mainMenu_leftStickMouse;
                break;
            case 4: {
                int cur_idx = 3;
                for (int m = 0; m < s_num_mouse_mults; m++) {
                    if (s_mouse_mult_table[m] == mainMenu_mouseMultiplier) {
                        cur_idx = m;
                        break;
                    }
                }
                cur_idx = (cur_idx + dir + s_num_mouse_mults) % s_num_mouse_mults;
                mainMenu_mouseMultiplier = s_mouse_mult_table[cur_idx];
                break;
            }
            case 5:
                mainMenu_touchControls = (mainMenu_touchControls + dir + 3) % 3;
                break;
            case 6:
                mainMenu_vkbdLanguage = (mainMenu_vkbdLanguage + dir + 4) % 4;
                vkbd_quit();
                vkbd_init();
                break;
            case 7:
                mainMenu_vkbdStyle = (mainMenu_vkbdStyle + dir + 4) % 4;
                vkbd_quit();
                vkbd_init();
                break;
            case 8:
                mainMenu_vkbdTransparency = (mainMenu_vkbdTransparency + dir + 4) % 4;
                vkbd_quit();
                vkbd_init();
                break;
            case 9:
                mainMenu_vkbdPosition = (mainMenu_vkbdPosition + dir + 3) % 3;
                vkbd_quit();
                vkbd_init();
                break;
            case 10:
                mainMenu_autofire = (mainMenu_autofire + dir + 4) % 4;
                if (mainMenu_autofire == 1) mainMenu_autofireRate = 12;
                else if (mainMenu_autofire == 2) mainMenu_autofireRate = 8;
                else if (mainMenu_autofire == 3) mainMenu_autofireRate = 4;
                switch_autofire = (mainMenu_autofire > 0);
                break;
            case 11:
                mainMenu_autofireMode = 1 - mainMenu_autofireMode;
                break;
            case 12:
                mainMenu_pinballMode = (mainMenu_pinballMode + dir + 3) % 3;
                break;
            case 13:
                mainMenu_diskSoundVolume += dir * 10;
                if (mainMenu_diskSoundVolume < 0) mainMenu_diskSoundVolume = 0;
                if (mainMenu_diskSoundVolume > 100) mainMenu_diskSoundVolume = 100;
                disk_sound_set_volume(mainMenu_diskSoundVolume);
                break;
            case 14:
                mainMenu_deadZone += dir * 500;
                if (mainMenu_deadZone < 0) mainMenu_deadZone = 0;
                if (mainMenu_deadZone > 8000) mainMenu_deadZone = 8000;
                break;
            case 15:
                mainMenu_autoEjectFloppy = 1 - mainMenu_autoEjectFloppy;
                break;
            case 21:
                mainMenu_autoLoadRemap = 1 - mainMenu_autoLoadRemap;
                break;
            case 22:
                mainMenu_rightStickAction = (mainMenu_rightStickAction + dir + 3) % 3;
                break;
        }
    }

    float card_x = 20.0f;
    float card_w = VITA_SCREEN_W - 40.0f;
    const float start_y = VITA_LIST_START_Y;
    const float item_h = 44.0f;
    const float item_gap = 6.0f;
    const int visible_items = vita_list_visible_rows(start_y, item_h, item_gap);
    int first_item = *selected_item >= visible_items ? *selected_item - visible_items + 1 : 0;

    const char *touch_modes[3] = { "Disabled", "Front Touchscreen Only", "Both (Front Touch + Rear Trackpad)" };
    const char *vkbd_lang_names[4] = { "US (QWERTY Standard)", "UK (English)", "German (QWERTZ)", "French (AZERTY)" };
    const char *vkbd_style_names[4] = {
        "Amiga 500 Classic (Two-Tone Beige)",
        "Amiga 1200 Pearl (Ivory & Slate)",
        "Workbench 1.3 Retro (Blue & Orange)",
        "CDTV Black Edition (Charcoal & Silver)"
    };
    const char *vkbd_trans_names[4] = { "25% Transparency", "50% (Balanced)", "75% (Subtle)", "100% (Solid Opaque)" };
    const char *vkbd_pos_names[3] = { "Bottom of Screen", "Top of Screen", "Center of Screen" };
    const char *autofire_names[4] = { "Off", "Slow (1)", "Medium (2)", "Turbo (3)" };
    const char *pinball_names[3] = { "Disabled", "L1 / R1 Flippers", "Dual (L1/Left + R1/Circle)" };

    char mouse_speed_buf[32];
    snprintf(mouse_speed_buf, sizeof(mouse_speed_buf), "%.2fx Speed (%d%%)", (float)mainMenu_mouseMultiplier / 100.0f, mainMenu_mouseMultiplier);

    char custom_status_buf[96];
    char active_remap[128];
    vita_remap_get_active_name(active_remap, sizeof(active_remap));
    snprintf(custom_status_buf, sizeof(custom_status_buf), "%s (Profile %d | Remap: %s)",
        mainMenu_customControls ? "Active" : "Disabled", mainMenu_custom_controlSet + 1, active_remap);
    char remap_game_buf[128];
    char remap_state_buf[160];
    char remap_browse_buf[160];
    vita_get_game_label(remap_game_buf, sizeof(remap_game_buf));
    if (vita_remap_exists())
        snprintf(remap_state_buf, sizeof(remap_state_buf), "Saved for %s", remap_game_buf);
    else
        snprintf(remap_state_buf, sizeof(remap_state_buf), "No auto remap for %s", remap_game_buf);
    snprintf(remap_browse_buf, sizeof(remap_browse_buf), "Active: %s (browse conf/ for HDF sub-games)", active_remap);

    for (int i = 0; i < visible_items; i++) {
        int item = first_item + i;
        if (item >= total_items) break;
        float y = start_y + (float)i * (item_h + item_gap);
        bool focused = (*selected_item == item);
        switch (item) {
            case 0:
                vita_draw_button_item(card_x, y, card_w, item_h, "Custom Controls (4 Pad Remap)", custom_status_buf, "REMAP", focused, false);
                break;
            case 1:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Joystick Port", (mainMenu_joyPort == 1) ? "Amiga Port 0 (Mouse Port)" : "Amiga Port 1 (Joystick Port)", focused);
                break;
            case 2:
                vita_draw_switch_item(card_x, y, card_w, item_h, "Amiga Mouse Emulation", mainMenu_mouseEmulation == 1, focused);
                break;
            case 3:
                vita_draw_switch_item(card_x, y, card_w, item_h, "Left Analog Stick as Amiga Mouse", mainMenu_leftStickMouse == 1, focused);
                break;
            case 4:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Mouse Speed / Sensitivity", mouse_speed_buf, focused);
                break;
            case 5:
                vita_draw_selector_item(card_x, y, card_w, item_h, "PS Vita Touch & Trackpad Mode", touch_modes[mainMenu_touchControls % 3], focused);
                break;
            case 6:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Virtual Keyboard Language", vkbd_lang_names[mainMenu_vkbdLanguage % 4], focused);
                break;
            case 7:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Virtual Keyboard Style", vkbd_style_names[mainMenu_vkbdStyle % 4], focused);
                break;
            case 8:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Virtual Keyboard Transparency", vkbd_trans_names[mainMenu_vkbdTransparency % 4], focused);
                break;
            case 9:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Virtual Keyboard Position", vkbd_pos_names[mainMenu_vkbdPosition % 3], focused);
                break;
            case 10:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Autofire Rate", autofire_names[mainMenu_autofire % 4], focused);
                break;
            case 11:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Autofire Trigger", (mainMenu_autofireMode == 1) ? "Continuous (Automatic / Always-On)" : "Hold Fire Button (X)", focused);
                break;
            case 12:
                vita_draw_selector_item(card_x, y, card_w, item_h, "Pinball Flippers (L1/R1)", pinball_names[mainMenu_pinballMode % 3], focused);
                break;
            case 13:
                vita_draw_slider_item(card_x, y, card_w, item_h, "Floppy Sound Volume", mainMenu_diskSoundVolume, 0, 100, "%", focused);
                break;
            case 14:
                vita_draw_slider_item(card_x, y, card_w, item_h, "Analog Stick Dead Zone", mainMenu_deadZone, 0, 8000, "", focused);
                break;
            case 15:
                vita_draw_switch_item(card_x, y, card_w, item_h, "WHDLoad Auto-Eject Floppy on Launch", mainMenu_autoEjectFloppy == 1, focused);
                break;
            case 16:
                vita_draw_button_item(card_x, y, card_w, item_h, "Save Remap For Active File", remap_state_buf, "SAVE", focused, false);
                break;
            case 17:
                vita_draw_button_item(card_x, y, card_w, item_h, "Save Remap Profile As (OSK)...", "Save named remap for HDF compilation games", "SAVE AS", focused, false);
                break;
            case 18:
                vita_draw_button_item(card_x, y, card_w, item_h, "Load Remap Profile...", remap_browse_buf, "BROWSE", focused, false);
                break;
            case 19:
                vita_draw_button_item(card_x, y, card_w, item_h, "Load Remap For Active File", remap_game_buf, "LOAD", focused, false);
                break;
            case 20:
                vita_draw_button_item(card_x, y, card_w, item_h, "Delete Saved Remap Profile...", "Browse and delete remap .cfg in conf/", "DELETE", focused, false);
                break;
            case 21:
                vita_draw_switch_item(card_x, y, card_w, item_h, "Auto-Load Per-Game Remap", mainMenu_autoLoadRemap == 1, focused);
                break;
            case 22: {
                const char *rstick_names[3] = {
                    "Disabled",
                    "Secondary Joystick (Port 0/2)",
                    "Quick Keys (Space/Return/Esc/F1)"
                };
                vita_draw_selector_item(card_x, y, card_w, item_h, "Right Stick (When Mouse Off)", rstick_names[mainMenu_rightStickAction % 3], focused);
                break;
            }
        }
    }
    vita_draw_list_page_indicator(*selected_item, total_items, visible_items);
}
static bool vita_savestate_file_exists(const char *path)
{
    if (!path || path[0] == '\0') return false;
    FILE *file = fopen(path, "rb");
    if (!file) return false;
    fclose(file);
    return true;
}

static const char *vita_get_active_game_path(void)
{
    if (is_cd32_mode() && current_cd_image[0] != '\0') return current_cd_image;
    if (uae4all_image_file0[0] != '\0') return uae4all_image_file0;
    if (mainMenu_bootHD == 2) {
        if (uae4all_hard_file0[0] != '\0') return uae4all_hard_file0;
        if (uae4all_hard_file1[0] != '\0') return uae4all_hard_file1;
        if (uae4all_hard_file2[0] != '\0') return uae4all_hard_file2;
        if (uae4all_hard_file3[0] != '\0') return uae4all_hard_file3;
    }
    if (mainMenu_bootHD == 1 && uae4all_hard_dir[0] != '\0') return uae4all_hard_dir;
    if (uae4all_image_file1[0] != '\0') return uae4all_image_file1;
    if (uae4all_image_file2[0] != '\0') return uae4all_image_file2;
    if (uae4all_image_file3[0] != '\0') return uae4all_image_file3;
    if (current_cd_image[0] != '\0') return current_cd_image;
    return "";
}

static void vita_get_game_label(char *destination, size_t destination_size)
{
    if (!destination || destination_size == 0) return;
    const char *path = vita_get_active_game_path();
    const char *name = get_filename_only(path);
    strncpy(destination, name, destination_size - 1);
    destination[destination_size - 1] = '\0';
    char *extension = strrchr(destination, '.');
    if (extension && extension != destination)
        *extension = '\0';
    if (destination[0] == '\0')
        strncpy(destination, "No game loaded", destination_size - 1);
    destination[destination_size - 1] = '\0';
}

static void vita_get_savestate_paths(int slot, char *state_path, char *thumb_path)
{
    int old_slot = saveMenu_n_savestate;
    saveMenu_n_savestate = slot;
    make_savestate_filenames(state_path, thumb_path);
    saveMenu_n_savestate = old_slot;
}

typedef struct {
    bool exists;
    char mtime_str[24];
    char path[256];
} VitaSaveSlotCache;

static VitaSaveSlotCache s_save_slot_cache[11];
static int s_save_cache_counter = 90;
static char s_save_cache_game[128] = "";

static void vita_savestates_refresh_cache(const char *game_label, int force)
{
    if (!force && strcmp(s_save_cache_game, game_label) == 0 && s_save_cache_counter < 90) {
        s_save_cache_counter++;
        return;
    }
    s_save_cache_counter = 0;
    strncpy(s_save_cache_game, game_label, sizeof(s_save_cache_game) - 1);
    s_save_cache_game[sizeof(s_save_cache_game) - 1] = '\0';
    for (int i = 0; i < 11; i++) {
        int slot_num = (i < 10) ? (i + 1) : 0;
        char state_path[256];
        char thumb_path[256];
        vita_get_savestate_paths(slot_num, state_path, thumb_path);
        strncpy(s_save_slot_cache[i].path, state_path, sizeof(s_save_slot_cache[i].path) - 1);
        s_save_slot_cache[i].path[sizeof(s_save_slot_cache[i].path) - 1] = '\0';
        SceIoStat st;
        if (state_path[0] != '\0' && sceIoGetstat(state_path, &st) >= 0) {
            s_save_slot_cache[i].exists = true;
            snprintf(s_save_slot_cache[i].mtime_str, sizeof(s_save_slot_cache[i].mtime_str),
                "%02d/%02d %02d:%02d", st.st_mtime.day, st.st_mtime.month, st.st_mtime.hour, st.st_mtime.minute);
        } else {
            s_save_slot_cache[i].exists = false;
            s_save_slot_cache[i].mtime_str[0] = '\0';
        }
    }
}

void vita_view_savestates(VitaInputState *input, int *selected_item)
{
    const int total_items = 11;
    if (*selected_item < 0) *selected_item = 0;
    if (*selected_item >= total_items) *selected_item = total_items - 1;

    static int s_savestate_subaction = 0;

    if (input->pressed & SCE_CTRL_LEFT) {
        (*selected_item)--;
        if (*selected_item < 0) *selected_item = total_items - 1;
    }
    if (input->pressed & SCE_CTRL_RIGHT) {
        (*selected_item)++;
        if (*selected_item >= total_items) *selected_item = 0;
    }

    if (input->pressed & SCE_CTRL_UP) {
        s_savestate_subaction--;
        if (s_savestate_subaction < 0) s_savestate_subaction = 4;
    }
    if (input->pressed & SCE_CTRL_DOWN) {
        s_savestate_subaction++;
        if (s_savestate_subaction > 4) s_savestate_subaction = 0;
    }

    int active_slot = (*selected_item < 10) ? (*selected_item + 1) : 0;

    static SDL_Surface *s_slot_thumbs[11] = { NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
    static char s_slot_thumb_paths[11][256] = { {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0}, {0} };

    bool do_save = (input->pressed & SCE_CTRL_CROSS && s_savestate_subaction == 0);
    bool do_load = (input->pressed & SCE_CTRL_SQUARE) || (input->pressed & SCE_CTRL_CROSS && s_savestate_subaction == 1);
    bool do_export = (input->pressed & SCE_CTRL_TRIANGLE) || (input->pressed & SCE_CTRL_CROSS && s_savestate_subaction == 2);
    bool do_import = (input->pressed & SCE_CTRL_SELECT) || (input->pressed & SCE_CTRL_CROSS && s_savestate_subaction == 3);
    bool do_delete = (input->pressed & SCE_CTRL_CROSS && s_savestate_subaction == 4);

    if (do_save) {
        if (emulating) {
            saveMenu_n_savestate = active_slot;
            make_savestate_filenames(savestate_filename, screenshot_filename);
            savestate_state = STATE_DOSAVE;
            vita_show_message_box("Save State", "Save queued. The state will be written when the game resumes.", "Resume (X)");
            mainMenu_case = MAIN_MENU_CASE_RUN;
        } else {
            vita_show_message_box("Savestate Notice", "You must launch a game before saving state.", "OK (X)");
        }
    }

    if (do_load) {
        if (emulating) {
            saveMenu_n_savestate = active_slot;
            make_savestate_filenames(savestate_filename, screenshot_filename);
            if (!vita_savestate_file_exists(savestate_filename)) {
                vita_show_message_box("Load State", "No save state exists in this slot.", "OK (X)");
            } else {
                savestate_state = STATE_DORESTORE;
                vita_show_message_box("Load State", "State queued. It will be restored when the game resumes.", "Resume (X)");
                mainMenu_case = MAIN_MENU_CASE_RUN;
            }
        } else {
            vita_show_message_box("Savestate Notice", "You must launch a game before loading state.", "OK (X)");
        }
    }

    /* Export state */
    if (do_export) {
        char state_path[256];
        char thumb_path[256];
        vita_get_savestate_paths(active_slot, state_path, thumb_path);
        if (!vita_savestate_file_exists(state_path)) {
            vita_show_message_box("Export State", "No save state found in this slot to export.", "OK (X)");
        } else {
            char *exp_name = kbdvita_get("Enter savestate export name:", "", 64, 0);
            if (exp_name && exp_name[0] != '\0') {
                char out_asf[300];
                char out_png[300];
                snprintf(out_asf, sizeof(out_asf), "ux0:/data/uae4all/saves/%s.asf", exp_name);
                snprintf(out_png, sizeof(out_png), "ux0:/data/uae4all/saves/%s.png", exp_name);
                vita_copy_file(state_path, out_asf);
                if (vita_savestate_file_exists(thumb_path))
                    vita_copy_file(thumb_path, out_png);
                vita_show_message_box("Export Complete", "Save state and preview exported to ux0:/data/uae4all/saves/", "OK (X)");
            }
        }
    }

    /* Import state */
    if (do_import) {
        char import_path[512];
        import_path[0] = '\0';
        int res = vita_gui_run_browser(import_path, "ux0:/data/uae4all/saves", 10);
        if (res == 1 && import_path[0] != '\0') {
            char state_path[256];
            char thumb_path[256];
            vita_get_savestate_paths(active_slot, state_path, thumb_path);
            vita_copy_file(import_path, state_path);

            char import_thumb[512];
            strncpy(import_thumb, import_path, sizeof(import_thumb) - 1);
            import_thumb[sizeof(import_thumb) - 1] = '\0';
            char *dot = strrchr(import_thumb, '.');
            if (dot) strcpy(dot, ".png");
            else strcat(import_thumb, ".png");
            if (vita_savestate_file_exists(import_thumb))
                vita_copy_file(import_thumb, thumb_path);

            if (s_slot_thumbs[*selected_item]) {
                SDL_FreeSurface(s_slot_thumbs[*selected_item]);
                s_slot_thumbs[*selected_item] = NULL;
            }
            s_slot_thumb_paths[*selected_item][0] = '\0';
            s_save_cache_counter = 90;
            vita_show_message_box("Import Complete", "Save state imported into current slot successfully.", "OK (X)");
        }
    }

    if (do_delete) {
        char state_path[256];
        char thumb_path[256];
        vita_get_savestate_paths(active_slot, state_path, thumb_path);
        if (!vita_savestate_file_exists(state_path)) {
            vita_show_message_box("Delete State", "No save state exists in this slot to delete.", "OK (X)");
        } else {
            if (vita_show_confirm_box("Delete Save State", "Delete save state and thumbnail for this slot?", "Delete", "Cancel")) {
                remove(state_path);
                if (vita_savestate_file_exists(thumb_path))
                    remove(thumb_path);
                if (s_slot_thumbs[*selected_item]) {
                    SDL_FreeSurface(s_slot_thumbs[*selected_item]);
                    s_slot_thumbs[*selected_item] = NULL;
                }
                s_slot_thumb_paths[*selected_item][0] = '\0';
                s_save_cache_counter = 90;
                vita_show_message_box("State Deleted", "Save state deleted successfully.", "OK (X)");
            }
        }
    }

    char game_label[128];
    if (mainMenu_whdload_game[0] != '\0') {
        strncpy(game_label, mainMenu_whdload_game, sizeof(game_label) - 1);
        game_label[sizeof(game_label) - 1] = '\0';
    } else {
        vita_get_game_label(game_label, sizeof(game_label));
    }

    vita_savestates_refresh_cache(game_label, (do_save || do_export || do_import || do_delete) ? 1 : 0);

    float slot_w = (VITA_SCREEN_W - 40.0f - 36.0f) / 4.0f;
    float slot_h = VITA_LIST_BOTTOM_Y - VITA_LIST_START_Y - 4.0f;
    if (slot_h > 320.0f) slot_h = 320.0f;
    if (slot_h < 260.0f) slot_h = 260.0f;
    float start_x = 20.0f;
    const float start_y = VITA_LIST_START_Y;

    int first_slot = *selected_item >= 4 ? *selected_item - 3 : 0;
    if (first_slot > total_items - 4) first_slot = total_items - 4;
    if (first_slot < 0) first_slot = 0;

    for (int i = 0; i < 4; i++) {
        int slot_idx = first_slot + i;
        if (slot_idx >= total_items) break;
        float sx = start_x + (float)i * (slot_w + 12.0f);
        bool focused = (*selected_item == slot_idx);
        int slot_num = (slot_idx < 10) ? (slot_idx + 1) : 0;
        char state_path[256];
        char thumb_path[256];
        vita_get_savestate_paths(slot_num, state_path, thumb_path);
        bool saved = s_save_slot_cache[slot_idx].exists;

        vita_draw_card(sx, start_y, slot_w, slot_h, focused, saved);

        char slot_tag[32];
        if (slot_idx < 10)
            snprintf(slot_tag, sizeof(slot_tag), "SLOT %d", slot_idx + 1);
        else
            snprintf(slot_tag, sizeof(slot_tag), "AUTO-SAVE");

        vita_draw_badge(sx + 14.0f, start_y + 14.0f, slot_tag, focused ? VITA_COLOR_AMIGA_RED : RGBA8(40, 50, 70, 255), VITA_COLOR_TEXT_WHITE);
        if (saved && s_save_slot_cache[slot_idx].mtime_str[0] != '\0') {
            vita_draw_text_right(sx + slot_w - 12.0f, start_y + 18.0f, VITA_COLOR_SUCCESS, 0.58f, s_save_slot_cache[slot_idx].mtime_str);
        }

        char game_label_buf[128];
        vita_truncate_text(game_label, slot_w - 24.0f, 0.62f, game_label_buf, sizeof(game_label_buf));
        vita_draw_text_centered(sx + (slot_w * 0.5f), start_y + 39.0f,
            VITA_COLOR_TEXT_MUTED, 0.62f, game_label_buf);

        float thumb_x = sx + 12.0f;
        float thumb_y = start_y + 56.0f;
        float thumb_w = slot_w - 24.0f;
        float thumb_h = 80.0f;

        vita_draw_rounded_rect(thumb_x, thumb_y, thumb_w, thumb_h, 6.0f, RGBA8(12, 15, 22, 255));

        if (saved && thumb_path[0] != '\0' &&
            (s_slot_thumb_paths[slot_idx][0] == '\0' || strcmp(s_slot_thumb_paths[slot_idx], thumb_path) != 0)) {
            if (s_slot_thumbs[slot_idx]) {
                SDL_FreeSurface(s_slot_thumbs[slot_idx]);
                s_slot_thumbs[slot_idx] = NULL;
            }
            strncpy(s_slot_thumb_paths[slot_idx], thumb_path, 255);
            s_slot_thumb_paths[slot_idx][255] = '\0';
            FILE *tf = fopen(thumb_path, "rb");
            if (tf) {
                fclose(tf);
                s_slot_thumbs[slot_idx] = IMG_Load(thumb_path);
            }
        }
        if (!saved) {
            if (s_slot_thumbs[slot_idx]) {
                SDL_FreeSurface(s_slot_thumbs[slot_idx]);
                s_slot_thumbs[slot_idx] = NULL;
            }
            s_slot_thumb_paths[slot_idx][0] = '\0';
        }

        if (s_slot_thumbs[slot_idx]) {
            float surf_w = (float)s_slot_thumbs[slot_idx]->w;
            float surf_h = (float)s_slot_thumbs[slot_idx]->h;
            float scale_x = thumb_w / surf_w;
            float scale_y = thumb_h / surf_h;
            float final_scale = (scale_x < scale_y) ? scale_x : scale_y;
            if (final_scale > 1.0f) final_scale = 1.0f;
            if (final_scale < 0.05f) final_scale = 0.05f;

            int draw_w = (int)(surf_w * final_scale);
            int draw_h = (int)(surf_h * final_scale);
            int draw_x = (int)(thumb_x + (thumb_w - draw_w) * 0.5f);
            int draw_y = (int)(thumb_y + (thumb_h - draw_h) * 0.5f);

            SDL_Rect dst_r = { (Sint16)draw_x, (Sint16)draw_y, (Uint16)draw_w, (Uint16)draw_h };
            SDL_SoftStretch(s_slot_thumbs[slot_idx], NULL, prSDLScreen, &dst_r);
        } else {
            vita_draw_boing_ball_icon(thumb_x + (thumb_w * 0.5f), thumb_y + 40.0f, 22.0f, 0.0f);
            vita_draw_text_centered(thumb_x + (thumb_w * 0.5f), thumb_y + 66.0f,
                saved ? VITA_COLOR_SUCCESS : VITA_COLOR_TEXT_MUTED, 0.80f,
                saved ? "SAVED" : "EMPTY");
        }

        float act_x = sx + 8.0f;
        float act_w = slot_w - 16.0f;
        float half_w = (act_w - 6.0f) * 0.5f;
        float row1_y = start_y + 142.0f;
        float row2_y = start_y + 176.0f;
        float row3_y = start_y + 210.0f;
        float btn_h = 30.0f;

        /* Row 1: SAVE (X) and LOAD ([]) */
        bool f_save = (focused && s_savestate_subaction == 0);
        bool f_load = (focused && s_savestate_subaction == 1);
        vita_draw_card(act_x, row1_y, half_w, btn_h, f_save, false);
        vita_draw_button_glyph(act_x + 6.0f, row1_y + 5.0f, VITA_BTN_CROSS);
        vita_draw_text(act_x + 36.0f, row1_y + 7.0f, f_save ? VITA_COLOR_TEXT_WHITE : VITA_COLOR_TEXT_MUTED, 0.70f, "SAVE");

        vita_draw_card(act_x + half_w + 6.0f, row1_y, half_w, btn_h, f_load, false);
        vita_draw_button_glyph(act_x + half_w + 8.0f, row1_y + 5.0f, VITA_BTN_SQUARE);
        vita_draw_text(act_x + half_w + 38.0f, row1_y + 7.0f, f_load ? VITA_COLOR_TEXT_WHITE : VITA_COLOR_TEXT_MUTED, 0.70f, "LOAD");

        /* Row 2: EXPORT (TRI) and IMPORT (SEL) */
        bool f_exp = (focused && s_savestate_subaction == 2);
        bool f_imp = (focused && s_savestate_subaction == 3);
        vita_draw_card(act_x, row2_y, half_w, btn_h, f_exp, false);
        vita_draw_button_glyph(act_x + 6.0f, row2_y + 5.0f, VITA_BTN_TRIANGLE);
        vita_draw_text(act_x + 36.0f, row2_y + 7.0f, f_exp ? VITA_COLOR_TEXT_WHITE : VITA_COLOR_TEXT_MUTED, 0.70f, "EXP");

        vita_draw_card(act_x + half_w + 6.0f, row2_y, half_w, btn_h, f_imp, false);
        vita_draw_text_centered(act_x + half_w + 6.0f + (half_w * 0.5f), row2_y + 7.0f,
            f_imp ? VITA_COLOR_TEXT_WHITE : VITA_COLOR_TEXT_MUTED, 0.70f, "IMP (SEL)");

        /* Row 3: DELETE STATE */
        bool f_del = (focused && s_savestate_subaction == 4);
        vita_draw_card(act_x, row3_y, act_w, btn_h, f_del, false);
        vita_draw_text_centered(act_x + (act_w * 0.5f), row3_y + 7.0f,
            f_del ? VITA_COLOR_AMIGA_RED : VITA_COLOR_TEXT_MUTED, 0.72f, "DELETE STATE");
    }

    vita_draw_list_page_indicator(*selected_item, total_items, 4);
}

void vita_view_ftp(VitaInputState *input, int *selected_item)
{
    (void)selected_item;
    char ip[32];
    char endpoint[96];
    vita_ftp_get_ip(ip, sizeof(ip));
    snprintf(endpoint, sizeof(endpoint), "ftp://%s:%d", ip, vita_ftp_get_port());

    if (!vita_ftp_is_running() && vita_ftp_start() != 0) {
        vita_show_message_box("FTP Server", "Unable to start FTP service. Check Wi-Fi connection.", "OK (X)");
        return;
    }
    if (input->pressed & SCE_CTRL_CIRCLE) {
        vita_ftp_stop();
        return;
    }
    sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);

    vita_draw_card_custom(100.0f, 115.0f, 760.0f, 260.0f, VITA_COLOR_CARD, VITA_COLOR_FOCUS_BORDER);
    vita_draw_text_centered(480.0f, 145.0f, VITA_COLOR_TEXT_WHITE, 1.25f, "FTP FILE TRANSFER");
    vita_draw_text_centered(480.0f, 190.0f, VITA_COLOR_SUCCESS, 1.10f, "FTP SERVER ACTIVE");
    vita_draw_text_centered(480.0f, 235.0f, VITA_COLOR_TEXT_WHITE, 1.00f, endpoint);
    vita_draw_text_centered(480.0f, 280.0f, VITA_COLOR_TEXT_MUTED, 0.85f, "Use FileZilla or VitaShell-compatible FTP client");
    vita_draw_text_centered(480.0f, 310.0f, VITA_COLOR_TEXT_MUTED, 0.85f, "Press O to stop FTP and return to System");
    vita_draw_footer("FTP ACTIVE", "CIRCLE STOP / BACK");
}

void vita_view_system(VitaInputState *input, int *selected_item)
{
    static bool s_ftp_modal_open = false;

    if (s_ftp_modal_open) {
        sceKernelPowerTick(SCE_KERNEL_POWER_TICK_DISABLE_AUTO_SUSPEND);
        char ip[32];
        char endpoint[128];
        vita_ftp_get_ip(ip, sizeof(ip));
        snprintf(endpoint, sizeof(endpoint), "ftp://%s:%d", ip, vita_ftp_get_port());

        if (input->pressed & (SCE_CTRL_CIRCLE | SCE_CTRL_CROSS)) {
            vita_ftp_stop();
            s_ftp_modal_open = false;
            return;
        }

        vita_draw_card_custom(80.0f, 95.0f, 800.0f, 330.0f, VITA_COLOR_CARD, VITA_COLOR_FOCUS_BORDER);
        vita_draw_text_centered(480.0f, 130.0f, VITA_COLOR_TEXT_WHITE, 1.30f, "FTP FILE TRANSFER");
        vita_draw_text_centered(480.0f, 175.0f, VITA_COLOR_SUCCESS, 1.15f, "FTP SERVER ACTIVE");
        vita_draw_text_centered(480.0f, 220.0f, VITA_COLOR_AMIGA_BLUE, 1.25f, endpoint);
        vita_draw_text_centered(480.0f, 265.0f, VITA_COLOR_TEXT_WHITE, 0.90f, "User: anonymous   Password: (empty)   Port: 1337");
        vita_draw_text_centered(480.0f, 295.0f, VITA_COLOR_TEXT_MUTED, 0.85f, "Full access to all partitions: ux0: / ur0: / uma0: / app0: / gro0:");
        vita_draw_text_centered(480.0f, 330.0f, VITA_COLOR_TEXT_MUTED, 0.85f, "Transfer your ADF, HDF, IPF and WHDLoad files via PC/Phone");
        vita_draw_text_centered(480.0f, 380.0f, VITA_COLOR_TEXT_WHITE, 0.95f, "Press O or X to Stop FTP Server and Close");
        vita_draw_footer("FTP SERVER RUNNING", "CIRCLE / CROSS STOP & CLOSE");
        return;
    }

    static const int simple_sys_map[9] = { 0, 1, 7, 8, 9, 10, 11, 14, 12 };
    const int total_items = mainMenu_vitaExpertMode ? 15 : 9;
    if (*selected_item < 0) *selected_item = 0;
    if (*selected_item >= total_items) *selected_item = total_items - 1;

    if (input->pressed & SCE_CTRL_UP) {
        (*selected_item)--;
        if (*selected_item < 0) *selected_item = total_items - 1;
    }
    if (input->pressed & SCE_CTRL_DOWN) {
        (*selected_item)++;
        if (*selected_item >= total_items) *selected_item = 0;
    }

    int cur_action = mainMenu_vitaExpertMode ? *selected_item : simple_sys_map[*selected_item];

    if ((input->pressed & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT)) && cur_action == 0) {
        mainMenu_vitaExpertMode = 1 - mainMenu_vitaExpertMode;
        vita_ui_mode_save();
    }
    if ((input->pressed & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT)) && cur_action == 13) {
        mainMenu_vitaCpuProfile = 1 - mainMenu_vitaCpuProfile;
        vita_apply_cpu_clock();
    }
    if (input->pressed & SCE_CTRL_CROSS) {
        switch (cur_action) {
            case 0:
                mainMenu_vitaExpertMode = 1 - mainMenu_vitaExpertMode;
                vita_ui_mode_save();
                break;
            case 1: {
                int has_game_media = uae4all_image_file0[0] != '\0' ||
                                     (mainMenu_bootHD == 2 && uae4all_hard_file0[0] != '\0') ||
                                     (mainMenu_bootHD == 1 && (mainMenu_whdload_game[0] != '\0' || uae4all_hard_dir[0] != '\0')) ||
                                     current_cd_image[0] != '\0';
                int ok = has_game_media ? saveconfig(0) : saveconfig(1);
                if (ok)
                    vita_show_message_box("Config Saved", "Configuration saved successfully for current game.", "OK (X)");
                else
                    vita_show_message_box("Save Error", "Failed to save game configuration.", "OK (X)");
                break;
            }
            case 2: {
                int res = saveconfig(4);
                if (res == 1)
                    vita_show_message_box("Config Saved", "Configuration saved successfully as custom file.", "OK (X)");
                break;
            }
            case 3: {
                char load_path[512];
                load_path[0] = '\0';
                int res = vita_gui_run_browser(load_path, "ux0:/data/uae4all/conf", 9);
                if (res == 1 && load_path[0] != '\0') {
                    strncpy(config_load_filename, load_path, sizeof(config_load_filename) - 1);
                    config_load_filename[sizeof(config_load_filename) - 1] = '\0';
                    loadconfig(5);
                    if (kickstart != 4 || uae4all_init_rom(romfile) == -1)
                        vita_set_kickstart(kickstart, 1);
                    bReloadKickstart = 1;
                    UpdateChipsetSettings();
                    UpdateCPUModelSettings();
                    UpdateMemorySettings();
                    getChanges();
                    check_all_prefs();
                    gui_update();
                    vita_show_message_box("Config Loaded", "Configuration loaded and applied successfully.", "OK (X)");
                }
                break;
            }
            case 4:
                if (saveconfig(1))
                    vita_show_message_box("Default Saved", "Configuration saved as default (uaeconfig.conf).", "OK (X)");
                else
                    vita_show_message_box("Save Error", "Failed to save uaeconfig.conf.", "OK (X)");
                break;
            case 5:
                loadconfig(1);
                if (kickstart != 4 || uae4all_init_rom(romfile) == -1)
                    vita_set_kickstart(kickstart, 1);
                bReloadKickstart = 1;
                UpdateChipsetSettings();
                UpdateCPUModelSettings();
                UpdateMemorySettings();
                getChanges();
                check_all_prefs();
                gui_update();
                vita_show_message_box("Default Loaded", "Default configuration reloaded from uaeconfig.conf.", "OK (X)");
                break;
            case 6:
                if (vita_show_confirm_box("Reset Settings", "Restore default settings for all parameters?", "Yes", "No")) {
                    SetDefaultMenuSettings(1);
                    vita_reset_config_preserved();
                    vita_library_autoscan_save();
                    vita_ui_mode_save();
                    vita_crt_curvature_save();
                    int default_kickstart_loaded = vita_set_kickstart(kickstart, 1);
                    bReloadKickstart = 1;
                    UpdateChipsetSettings();
                    UpdateCPUModelSettings();
                    UpdateMemorySettings();
                    getChanges();
                    check_all_prefs();
                    gui_update();
                    if (default_kickstart_loaded)
                        vita_show_message_box("Settings Reset", "Default settings restored successfully.", "OK (X)");
                    else if (!vita_show_kickstart_missing_box("Defaults restored, but the default Kickstart ROM is missing.", "kick13.rom / kick34005.A500", 0))
                        kickstart_warning = 1;
                }
                break;
            case 7:
                mainMenu_autosave = 1 - mainMenu_autosave;
                break;
            case 8:
                mainMenu_libraryAutoScan = 1 - mainMenu_libraryAutoScan;
                vita_library_autoscan_save();
                break;
            case 9:
                bReloadKickstart = 1;
                if (emulating || vita_start_action_restart())
                    mainMenu_case = MAIN_MENU_CASE_RESET;
                break;
            case 10:
                if (emulating) {
                    vita_screenshot_request = 1;
                    mainMenu_case = MAIN_MENU_CASE_RUN;
                } else {
                    vita_show_message_box("Screenshot", "Launch a game before taking a screenshot.", "OK (X)");
                }
                break;
            case 11:
                if (vita_ftp_start() == 0) {
                    s_ftp_modal_open = true;
                } else {
                    vita_show_message_box("FTP Server", "Unable to start FTP service. Check Wi-Fi connection.", "OK (X)");
                }
                break;
            case 12:
                if (vita_show_confirm_box("About", "Open UAE4All2 HD v1.19 and credits?", "Yes", "No")) {
                    vita_show_about_box();
                }
                break;
            case 13:
                mainMenu_vitaCpuProfile = 1 - mainMenu_vitaCpuProfile;
                vita_apply_cpu_clock();
                break;
            case 14:
                vita_show_update_popup(1);
                break;
        }
    }

    float card_x = 20.0f;
    float card_w = VITA_SCREEN_W - 40.0f;
    const float start_y = VITA_LIST_START_Y;
    const float item_h = 44.0f;
    const float item_gap = 6.0f;
    const int visible_items = vita_list_visible_rows(start_y, item_h, item_gap);
    int first_item = *selected_item >= visible_items ? *selected_item - visible_items + 1 : 0;

    static const char *system_titles[15] = {
        "Interface Mode",
        "Save Game Configuration",
        "Save Configuration As...",
        "Load Configuration...",
        "Save Default Configuration",
        "Load Default Configuration",
        "Restore Default Settings",
        "Auto-save on Exit",
        "Library Auto-Scan on Startup",
        "Reboot Amiga Emulation",
        "Take Screenshot",
        "FTP File Transfer",
        "About UAE4All2 HD v1.19",
        "PS Vita CPU Clock Profile",
        "Check for Updates"
    };
    static const char *system_subtitles[15] = {
        "Switch between Simple (5 essential tabs) and Expert (all 11 advanced tabs)",
        "Save all disk, display, and hardware settings for current game",
        "Save current configuration with a custom filename via on-screen keyboard",
        "Browse and load custom configuration from ux0:/data/uae4all/conf/",
        "Save current settings as emulator default (uaeconfig.conf)",
        "Reload default settings from uaeconfig.conf",
        "Reset all emulator configurations to factory defaults",
        "Automatically save state when exiting the emulator",
        "Scan the game library automatically when opening it",
        "Hard reset the Amiga virtual machine with current settings",
        "Capture the next emulated frame as a PNG in the screenshots folder",
        "Anonymous background FTP server for wireless file transfer",
        "Credits, original authors, contributors and project acknowledgements",
        "Switch between Maximum (444/222 MHz) and Balanced Battery (333/166 MHz)",
        "Check github.com/theheroGAC/UAE4ALL2-HD-VITA for a new VPK release"
    };
    static const char *system_badges[15] = { "MODE", "SAVE", "SAVE AS", "LOAD", "SAVE DEF", "LOAD DEF", "RESET", "AUTO", "SCAN", "REBOOT", "SHOT", "FTP", "ABOUT", "CLOCK", "UPDATE" };

    for (int i = 0; i < visible_items; i++) {
        int item = first_item + i;
        if (item >= total_items) break;
        int action = mainMenu_vitaExpertMode ? item : simple_sys_map[item];
        float y = start_y + (float)i * (item_h + item_gap);
        bool focused = (*selected_item == item);
        if (action == 0) {
            vita_draw_selector_item(card_x, y, card_w, item_h, system_titles[action],
                mainMenu_vitaExpertMode ? "Expert (All 11 Tabs)" : "Simple (5 Essential Tabs)", focused);
        } else if (action == 7) {
            vita_draw_switch_item(card_x, y, card_w, item_h, system_titles[action], mainMenu_autosave == 1, focused);
        } else if (action == 8) {
            vita_draw_switch_item(card_x, y, card_w, item_h, system_titles[action], mainMenu_libraryAutoScan == 1, focused);
        } else if (action == 11) {
            vita_draw_button_item(card_x, y, card_w, item_h, system_titles[action],
                vita_ftp_is_running() ? "Anonymous upload server active" : "Start anonymous upload server",
                vita_ftp_is_running() ? "ON" : "OFF", focused, vita_ftp_is_running());
        } else if (action == 13) {
            vita_draw_selector_item(card_x, y, card_w, item_h, system_titles[action],
                mainMenu_vitaCpuProfile == 1 ? "Balanced (333 / 166 MHz)" : "Maximum (444 / 222 MHz)", focused);
        } else if (action == 14 && vita_updater_has_update()) {
            char upd_sub[128];
            char upd_badge[32];
            snprintf(upd_sub, sizeof(upd_sub), "Nuova versione v%s disponibile! Press X to view & download", vita_updater_latest_version());
            snprintf(upd_badge, sizeof(upd_badge), "NEW v%s", vita_updater_latest_version());
            vita_draw_button_item_custom(card_x, y, card_w, item_h, system_titles[action],
                upd_sub, upd_badge, VITA_COLOR_SUCCESS, focused, true);
        } else {
            vita_draw_button_item(card_x, y, card_w, item_h, system_titles[action],
                system_subtitles[action], system_badges[action], focused, false);
        }
    }
    vita_draw_list_page_indicator(*selected_item, total_items, visible_items);
}

#define VITA_LIBRARY_WHD_MAX    256
#define VITA_LIBRARY_LABEL_LEN  96
#define VITA_LIBRARY_FILTERS    8

typedef struct {
    char label[VITA_LIBRARY_LABEL_LEN];
    int kind;
    int source;
    int index;
} VitaLibraryRow;

static VitaLibraryRow s_lib_rows[VITA_LIBRARY_MAX + VITA_LIBRARY_WHD_MAX];
static int s_lib_row_count = 0;
static int s_lib_rows_ready = 0;
static int s_lib_filter = 0;
static char s_lib_search[64] = "";
static int s_lib_cover_row = -1;
static int s_lib_watch_counter = 0;
static int s_lib_watch_alert = 0;
static char s_lib_status[160] = "";
static char s_lib_whd_names[VITA_LIBRARY_WHD_MAX][128];
static int s_lib_whd_count = 0;

static const char *s_lib_filter_names[VITA_LIBRARY_FILTERS] = {
    "ALL", "FAVOURITES", "RECENT", "FLOPPY", "WHDLOAD", "HARD DISK", "CD32", "LHA"
};

#define VITA_LIB_FILTER_ALL        0
#define VITA_LIB_FILTER_FAVOURITES 1
#define VITA_LIB_FILTER_RECENT     2
#define VITA_LIB_FILTER_FLOPPY     3
#define VITA_LIB_FILTER_WHDLOAD    4
#define VITA_LIB_FILTER_HDF        5
#define VITA_LIB_FILTER_CD         6
#define VITA_LIB_FILTER_LHA        7

static void vita_lib_show_scan_message(const char *message)
{
    if (!prSDLScreen)
        return;

    vita_draw_card_custom(0.0f, 0.0f, (float)VITA_SCREEN_W, (float)VITA_SCREEN_H,
        VITA_COLOR_BG, VITA_COLOR_BG);
    vita_draw_text_centered((float)VITA_SCREEN_W * 0.5f, 236.0f, VITA_COLOR_AMIGA_RED, 1.25f, "UAE4ALL2 LIBRARY");
    vita_draw_text_centered((float)VITA_SCREEN_W * 0.5f, 280.0f, VITA_COLOR_TEXT_WHITE, 0.95f, message);
    SDL_Flip(prSDLScreen);
}

static void vita_lib_badge_text(const VitaLibraryRow *row, char *out, size_t out_size)
{
    const char *label = "UNKNOWN";

    out[0] = '\0';
    if (!row)
        return;

    if (row->source == 1) {
        snprintf(out, out_size, "%s", "WHDLOAD");
        return;
    }

    const VitaLibraryEntry *entry = vita_library_entry(row->index);
    const char *ext = entry ? strrchr(entry->path, '.') : NULL;
    if (ext && ext[1] != '\0') {
        size_t i = 0;
        ext++;
        while (ext[i] != '\0' && i + 1 < out_size && i < 8) {
            char c = ext[i];
            if (c >= 'a' && c <= 'z')
                c = (char)(c - 'a' + 'A');
            out[i] = c;
            i++;
        }
        out[i] = '\0';
        return;
    }

    vita_library_kind_label_for(row->kind, &label);
    snprintf(out, out_size, "%s", label);
}

static unsigned int vita_lib_badge_color(int kind)
{
    switch (kind) {
    case VITA_LIB_KIND_FLOPPY:  return VITA_COLOR_AMIGA_RED;
    case VITA_LIB_KIND_HDF:     return RGBA8(0, 90, 150, 255);
    case VITA_LIB_KIND_WHDLOAD: return VITA_COLOR_AMIGA_GREEN;
    case VITA_LIB_KIND_LHA:     return VITA_COLOR_AMIGA_ORANGE;
    case VITA_LIB_KIND_CD:      return VITA_COLOR_ACCENT_GOLD;
    default:                    return VITA_COLOR_TEXT_MUTED;
    }
}

static void vita_lib_format_size(unsigned long long size, char *out, size_t out_size)
{
    if (size >= 1073741824ULL)
        snprintf(out, out_size, "%.2f GB", (double)size / 1073741824.0);
    else if (size >= 1048576ULL)
        snprintf(out, out_size, "%.1f MB", (double)size / 1048576.0);
    else if (size >= 1024ULL)
        snprintf(out, out_size, "%llu KB", size / 1024ULL);
    else
        snprintf(out, out_size, "%llu B", size);
}

static void vita_lib_label_for_path(const char *path, char *out, size_t out_size)
{
    const char *base = get_filename_only(path);
    char *dot;
    size_t len;

    out[0] = '\0';
    if (!base || base[0] == '\0')
        return;

    strncpy(out, base, out_size - 1);
    out[out_size - 1] = '\0';

    len = strlen(out);
    if (len == 0)
        return;

    dot = strrchr(out, '.');
    if (dot && dot != out)
        *dot = '\0';
}

static void vita_lib_dir_for_path(const char *path, char *out, size_t out_size)
{
    const char *slash;
    const char *prefix = VITA_LIBRARY_ROMS_DIR;
    size_t len, plen;

    out[0] = '\0';
    if (!path)
        return;

    slash = strrchr(path, '/');
    if (!slash)
        return;

    len = (size_t)(slash - path);
    if (len >= out_size)
        len = out_size - 1;
    memcpy(out, path, len);
    out[len] = '\0';

    plen = strlen(prefix);
    if (strncmp(out, prefix, plen) != 0)
        return;
    if (out[plen] == '\0')
        memcpy(out, "roms", 5);
    else
        memmove(out, out + plen + 1, strlen(out + plen + 1) + 1);
}

static int vita_lib_strcasestr(const char *haystack, const char *needle)
{
    if (!needle || needle[0] == '\0')
        return 1;
    if (!haystack)
        return 0;
    size_t nlen = strlen(needle);
    for (; *haystack; haystack++) {
        size_t i = 0;
        while (i < nlen && haystack[i] &&
               tolower((unsigned char)haystack[i]) == tolower((unsigned char)needle[i]))
            i++;
        if (i == nlen)
            return 1;
    }
    return 0;
}

static int vita_lib_row_matches_filter(int kind, const char *label)
{
    if (s_lib_search[0] != '\0' && !vita_lib_strcasestr(label, s_lib_search))
        return 0;
    switch (s_lib_filter) {
    case VITA_LIB_FILTER_FAVOURITES: return whdload_is_favorite(label);
    case VITA_LIB_FILTER_RECENT:     return whdload_is_recent(label);
    case VITA_LIB_FILTER_FLOPPY:     return kind == VITA_LIB_KIND_FLOPPY;
    case VITA_LIB_FILTER_WHDLOAD:    return kind == VITA_LIB_KIND_WHDLOAD;
    case VITA_LIB_FILTER_HDF:        return kind == VITA_LIB_KIND_HDF;
    case VITA_LIB_FILTER_CD:         return kind == VITA_LIB_KIND_CD;
    case VITA_LIB_FILTER_LHA:        return kind == VITA_LIB_KIND_LHA;
    default:                         return 1;
    }
}

static int vita_lib_compare_rows(const void *a, const void *b)
{
    const VitaLibraryRow *ra = (const VitaLibraryRow *)a;
    const VitaLibraryRow *rb = (const VitaLibraryRow *)b;

    return strcasecmp(ra->label, rb->label);
}

static void vita_lib_rebuild_rows(void)
{
    const int max_rows = (int)(sizeof(s_lib_rows) / sizeof(s_lib_rows[0]));
    int i;

    s_lib_row_count = 0;
    s_lib_whd_count = vita_whdload_list(s_lib_whd_names, VITA_LIBRARY_WHD_MAX);
    whdload_refresh_meta();

    for (i = 0; i < VITA_LIBRARY_MAX && s_lib_row_count < max_rows; i++) {
        const VitaLibraryEntry *entry = vita_library_entry(i);
        VitaLibraryRow *row;
        char label[VITA_LIBRARY_LABEL_LEN];

        if (!entry)
            break;

        vita_lib_label_for_path(entry->path, label, sizeof(label));
        if (label[0] == '\0')
            continue;
        if (!vita_lib_row_matches_filter(entry->kind, label))
            continue;

        row = &s_lib_rows[s_lib_row_count];
        snprintf(row->label, sizeof(row->label), "%s", label);
        row->kind = entry->kind;
        row->source = 0;
        row->index = i;
        s_lib_row_count++;
    }

    if (s_lib_filter == VITA_LIB_FILTER_ALL || s_lib_filter == VITA_LIB_FILTER_WHDLOAD ||
        s_lib_filter == VITA_LIB_FILTER_FAVOURITES || s_lib_filter == VITA_LIB_FILTER_RECENT) {
        for (i = 0; i < s_lib_whd_count && s_lib_row_count < max_rows; i++) {
            VitaLibraryRow *row;

            if (s_lib_search[0] != '\0' && !vita_lib_strcasestr(s_lib_whd_names[i], s_lib_search))
                continue;
            if (s_lib_filter == VITA_LIB_FILTER_FAVOURITES &&
                !whdload_is_favorite(s_lib_whd_names[i]))
                continue;
            if (s_lib_filter == VITA_LIB_FILTER_RECENT &&
                !whdload_is_recent(s_lib_whd_names[i]))
                continue;

            row = &s_lib_rows[s_lib_row_count];
            snprintf(row->label, sizeof(row->label), "%s", s_lib_whd_names[i]);
            row->kind = VITA_LIB_KIND_WHDLOAD;
            row->source = 1;
            row->index = i;
            s_lib_row_count++;
        }
    }

    if (s_lib_row_count > 1)
        qsort(s_lib_rows, s_lib_row_count, sizeof(VitaLibraryRow), vita_lib_compare_rows);

    s_lib_cover_row = -1;
    s_lib_rows_ready = 1;
}

static void vita_lib_rescan(void)
{
    vita_lib_show_scan_message("Building index... TRIANGLE cancels");
    vita_library_scan(1);
    if (vita_library_scan_aborted())
        snprintf(s_lib_status, sizeof(s_lib_status), "%s", "Scan cancelled, partial results");
    else
        s_lib_status[0] = '\0';
    vita_lib_rebuild_rows();
}

static int vita_lib_prepare_row(int row_index)
{
    const VitaLibraryRow *row;

    if (row_index < 0 || row_index >= s_lib_row_count)
        return 0;

    row = &s_lib_rows[row_index];

    if (row->source == 1) {
        const char *name = s_lib_whd_names[row->index];

        if (!vita_whdload_launch_game(name, 0))
            return -1;

        if (!has_media_config(2))
            vita_set_launch_media(2);
        snprintf(s_lib_status, sizeof(s_lib_status), "WHDLoad game ready: %s", name);
        return 1;
    }

    const VitaLibraryEntry *entry = vita_library_entry(row->index);
    if (!entry)
        return 0;

    if (row->kind == VITA_LIB_KIND_FLOPPY) {
        if (current_cd_image[0] != '\0' || cdrom_is_inserted) {
            cdrom_close_image();
            cdrom_audio_stop();
        }

        vita_eject_all_hdf();
        vita_eject_all_floppies();
        mainMenu_bootHD = 0;
        reset_hdConf();

        if (mainMenu_drives < 1)
            mainMenu_drives = DEFAULT_DRIVES;

        copy_drive_path(uae4all_image_file0, entry->path);
        mainMenu_whdload_game[0] = '\0';
        if (!vita_try_load_media_config(0))
            vita_set_launch_media(0);
        whdload_mark_recent(row->label);
        gui_update();
        snprintf(s_lib_status, sizeof(s_lib_status), "Inserted in DF0: %s", row->label);
        return 1;
    }

    if (row->kind == VITA_LIB_KIND_HDF) {
        if (current_cd_image[0] != '\0' || cdrom_is_inserted) {
            cdrom_close_image();
            cdrom_audio_stop();
        }

        vita_eject_all_hdf();
        copy_drive_path(uae4all_hard_file0, entry->path);
        uae4all_hard_file_ro[0] = 0;
        make_hard_file_cfg_line(uae4all_hard_file0);
        mainMenu_whdload_game[0] = '\0';
        mainMenu_bootHD = 2;
        reset_hdConf();
        if (!vita_try_load_media_config(1))
            vita_set_launch_media(1);
        else if (kickstart == 6 || (kickstart >= 2 && (mainMenu_fastMemory == 0 || changed_prefs.fastmem_size == 0))) {
            vita_apply_media_preset(1);
            bReloadKickstart = 1;
        }
        whdload_mark_recent(row->label);
        gui_update();
        snprintf(s_lib_status, sizeof(s_lib_status), "Mounted in HDF1: %s", row->label);
        return 1;
    }

    if (row->kind == VITA_LIB_KIND_CD) {
        if (!cdrom_open_image(entry->path))
            return -1;

        vita_eject_all_hdf();
        mainMenu_bootHD = 0;
        reset_hdConf();
        mainMenu_whdload_game[0] = '\0';
        vita_eject_all_floppies();
        if (!vita_try_load_media_config(3))
            vita_set_launch_media(3);
        whdload_mark_recent(row->label);
        gui_update();
        snprintf(s_lib_status, sizeof(s_lib_status), "CD32 image mounted: %s", row->label);
        return 1;
    }

    if (row->kind == VITA_LIB_KIND_LHA) {
        char installed[512];

        installed[0] = '\0';
        vita_lib_show_scan_message("Installing LHA archive...");

        if (!vita_whdload_install_lha(entry->path, installed, sizeof(installed)))
            return -1;
        if (!vita_whdload_launch_game(installed, 0))
            return -1;

        if (!has_media_config(2))
            vita_set_launch_media(2);
        snprintf(s_lib_status, sizeof(s_lib_status), "Installed and ready: %s", installed);
        return 1;
    }

    return 0;
}

void vita_view_library(VitaInputState *input, int *selected_item)
{
    if (!s_lib_rows_ready) {
        if (mainMenu_libraryAutoScan) {
            vita_lib_show_scan_message("Loading game library... TRIANGLE cancels");
            vita_library_scan(0);
            if (vita_library_scan_aborted())
                snprintf(s_lib_status, sizeof(s_lib_status), "%s", "Scan cancelled, partial results");
        } else {
            snprintf(s_lib_status, sizeof(s_lib_status), "%s", "Auto-scan off, press SQUARE to scan");
        }
        vita_lib_rebuild_rows();
    }

    s_lib_watch_counter++;
    if (s_lib_watch_counter >= 120) {
        s_lib_watch_counter = 0;
        s_lib_watch_alert = vita_library_check_stale();
    }

    if (input->pressed & SCE_CTRL_SQUARE) {
        vita_lib_rescan();
        s_lib_watch_alert = 0;
    }

    static const char *filter_pills[VITA_LIBRARY_FILTERS] = {
        "ALL", "FAV", "RECENT", "FLOPPY", "WHDLOAD", "HDF", "CD32", "LHA"
    };
    const float filter_bar_x = 20.0f;
    const float filter_bar_y = VITA_LIST_START_Y - 2.0f;
    const float filter_bar_w = (float)VITA_SCREEN_W - 40.0f;
    const float filter_gap = 6.0f;
    const float filter_pill_w = (filter_bar_w - (float)(VITA_LIBRARY_FILTERS - 1) * filter_gap) / (float)VITA_LIBRARY_FILTERS;
    const float filter_pill_h = 26.0f;

    if (input->pressed & SCE_CTRL_SELECT) {
        s_lib_filter = (s_lib_filter + 1) % VITA_LIBRARY_FILTERS;
        *selected_item = 0;
        vita_lib_rebuild_rows();
    }

    if (input->touch_tap && input->touch_y >= filter_bar_y - 2.0f && input->touch_y <= filter_bar_y + filter_pill_h + 2.0f) {
        for (int k = 0; k < VITA_LIBRARY_FILTERS; k++) {
            float px = filter_bar_x + (float)k * (filter_pill_w + filter_gap);
            if (input->touch_x >= px && input->touch_x <= px + filter_pill_w) {
                if (s_lib_filter != k) {
                    s_lib_filter = k;
                    *selected_item = 0;
                    vita_lib_rebuild_rows();
                }
                break;
            }
        }
    }

    for (int k = 0; k < VITA_LIBRARY_FILTERS; k++) {
        float px = filter_bar_x + (float)k * (filter_pill_w + filter_gap);
        bool active_pill = (s_lib_filter == k);
        unsigned int pill_bg = active_pill
            ? ((k == VITA_LIB_FILTER_LHA) ? VITA_COLOR_AMIGA_ORANGE : VITA_COLOR_ACTIVE_PILL)
            : VITA_COLOR_CARD;
        unsigned int pill_border = active_pill ? VITA_COLOR_TEXT_WHITE : VITA_COLOR_CARD_BORDER;
        unsigned int pill_txt = active_pill ? VITA_COLOR_TEXT_WHITE : VITA_COLOR_TEXT_MUTED;
        vita_draw_card_custom(px, filter_bar_y, filter_pill_w, filter_pill_h, pill_bg, pill_border);
        vita_draw_text_centered(px + filter_pill_w * 0.5f, filter_bar_y + 6.0f, pill_txt, 0.78f, filter_pills[k]);
    }

    int total_items = s_lib_row_count;
    if (*selected_item < 0) *selected_item = 0;
    if (*selected_item >= total_items) *selected_item = total_items > 0 ? total_items - 1 : 0;

    float card_x = 20.0f;
    float card_w = 560.0f;
    const float start_y = filter_bar_y + filter_pill_h + 6.0f;
    const float item_h = 44.0f;
    const float item_gap = 6.0f;
    const int visible_items = vita_list_visible_rows(start_y, item_h, item_gap);

    if (input->pressed & SCE_CTRL_UP) {
        (*selected_item)--;
        if (*selected_item < 0) *selected_item = total_items > 0 ? total_items - 1 : 0;
    }
    if (input->pressed & SCE_CTRL_DOWN) {
        (*selected_item)++;
        if (*selected_item >= total_items) *selected_item = 0;
    }
    if (input->pressed & SCE_CTRL_LEFT) {
        *selected_item -= visible_items;
        if (*selected_item < 0) *selected_item = 0;
    }
    if (input->pressed & SCE_CTRL_RIGHT) {
        *selected_item += visible_items;
        if (*selected_item >= total_items) *selected_item = total_items > 0 ? total_items - 1 : 0;
    }

    if (input->pressed & SCE_CTRL_CROSS) {
        int result = vita_lib_prepare_row(*selected_item);
        if (result < 0) {
            const char *err = vita_whdload_get_last_error();
            if (err && err[0]) {
                char msg[512];
                snprintf(msg, sizeof(msg), "Preparation failed:\n%s", err);
                vita_show_message_box("Library", msg, "OK (X)");
            } else {
                vita_show_message_box("Library", "The selected item could not be prepared.\nCheck the file and try again.", "OK (X)");
            }
        } else if (result > 0) {
            if (vita_start_action_restart())
                return;
        }
    }

    if (input->pressed & SCE_CTRL_CIRCLE) {
        char act_msg[160];
        const char *sel_name = (*selected_item >= 0 && *selected_item < total_items) ? s_lib_rows[*selected_item].label : "";
        if (s_lib_search[0] != '\0')
            snprintf(act_msg, sizeof(act_msg), "Active filter query: \"%s\"  |  Selected: %s", s_lib_search, sel_name[0] ? sel_name : "None");
        else
            snprintf(act_msg, sizeof(act_msg), "Selected game: %s", sel_name[0] ? sel_name : "None");

        int action = vita_show_choice4_box("Library Actions", act_msg, "Search (OSK)", "Get Cover", "Clear Query", "Cancel");
        if (action == 1) {
            char *q = kbdvita_get("Search Library (leave empty to show all):", s_lib_search, sizeof(s_lib_search) - 1, 0);
            if (q) {
                strncpy(s_lib_search, q, sizeof(s_lib_search) - 1);
                s_lib_search[sizeof(s_lib_search) - 1] = '\0';
                *selected_item = 0;
                vita_lib_rebuild_rows();
                total_items = s_lib_row_count;
            }
        } else if (action == 2) {
            if (sel_name[0] != '\0') {
                char out_path[512];
                out_path[0] = '\0';
                int rc = vita_cover_download(sel_name, out_path, sizeof(out_path));
                if (rc == 0) {
                    whdload_cover_load(sel_name);
                    snprintf(s_lib_status, sizeof(s_lib_status), "Cover downloaded: %s", sel_name);
                    vita_show_message_box("Cover Downloaded", "Boxart saved to:\nux0:/data/uae4all/covers/", "OK (X)");
                } else if (rc == -6) {
                    vita_show_message_box("Cover Not Found", "No boxart found for this title on the cover server.", "OK (X)");
                } else {
                    vita_show_message_box("Download Failed", "Network error or no internet connection.\nServer: ux0:/data/uae4all/covers/source.txt", "OK (X)");
                }
            } else {
                vita_show_message_box("Get Cover", "Select a game in the library first.", "OK (X)");
            }
        } else if (action == 3) {
            s_lib_search[0] = '\0';
            *selected_item = 0;
            vita_lib_rebuild_rows();
            total_items = s_lib_row_count;
        }
        input->pressed = 0;
    }

    if (input->pressed & SCE_CTRL_TRIANGLE) {
        if (*selected_item >= 0 && *selected_item < total_items) {
            const char *fav_label = s_lib_rows[*selected_item].label;
            int keep = *selected_item;

            whdload_toggle_favorite(fav_label);
            whdload_refresh_meta();

            if (whdload_is_favorite(fav_label))
                snprintf(s_lib_status, sizeof(s_lib_status), "Added to favourites: %s", fav_label);
            else
                snprintf(s_lib_status, sizeof(s_lib_status), "Removed from favourites: %s", fav_label);

            vita_lib_rebuild_rows();
            total_items = s_lib_row_count;
            if (keep >= total_items)
                keep = total_items > 0 ? total_items - 1 : 0;
            *selected_item = keep;
        }
    }

    int first_item = *selected_item >= visible_items ? *selected_item - visible_items + 1 : 0;

    for (int i = 0; i < visible_items; i++) {
        int item = first_item + i;
        if (item >= total_items) break;

        float y = start_y + (float)i * (item_h + item_gap);
        const VitaLibraryRow *row = &s_lib_rows[item];
        char kind_label[16];
        char subtitle[160];

        vita_lib_badge_text(row, kind_label, sizeof(kind_label));

        const char *fav_prefix = whdload_is_favorite(row->label) ? "* FAVOURITE  |  " : "";

        if (row->source == 1) {
            snprintf(subtitle, sizeof(subtitle), "%sInstalled WHDLoad game", fav_prefix);
        } else {
            const VitaLibraryEntry *entry = vita_library_entry(row->index);
            char dir[160];
            char size_buf[32];

            vita_lib_dir_for_path(entry ? entry->path : "", dir, sizeof(dir));
            vita_lib_format_size(entry ? entry->size : 0, size_buf, sizeof(size_buf));
            snprintf(subtitle, sizeof(subtitle), "%s%s  |  %s", fav_prefix, size_buf, dir);
        }

        vita_draw_button_item_custom(card_x, y, card_w, item_h, row->label, subtitle,
            kind_label, vita_lib_badge_color(row->kind), item == *selected_item, false);
    }

    if (total_items == 0) {
        char root_buf[128];
        const int root_count = vita_library_root_count();

        vita_draw_text(card_x + 16.0f, start_y + 14.0f, VITA_COLOR_TEXT_WHITE, 1.00f, "No games found in this filter");
        vita_draw_text(card_x + 16.0f, start_y + 44.0f, VITA_COLOR_TEXT_MUTED, 0.86f, "Folders scanned:");
        for (int i = 0; i < root_count && i < 4; i++) {
            vita_truncate_text(vita_library_root(i), card_w - 32.0f, 0.86f, root_buf, sizeof(root_buf));
            vita_draw_text(card_x + 16.0f, start_y + 66.0f + (float)i * 22.0f, VITA_COLOR_AMIGA_BLUE, 0.86f, root_buf);
        }
        vita_draw_text(card_x + 16.0f, start_y + 158.0f, VITA_COLOR_TEXT_DIM, 0.82f, "Add your own folders in:");
        vita_draw_text(card_x + 16.0f, start_y + 180.0f, VITA_COLOR_AMIGA_ORANGE, 0.82f, VITA_LIBRARY_ROOTS_FILE);
        vita_draw_text(card_x + 16.0f, start_y + 214.0f, VITA_COLOR_TEXT_DIM, 0.82f, "Then press SQUARE to rebuild the index.");
    } else if (s_lib_watch_alert) {
        vita_draw_text(card_x + 16.0f, VITA_LIST_BOTTOM_Y - 20.0f, VITA_COLOR_AMIGA_ORANGE, 0.82f,
            "Folder changed - press SQUARE to refresh");
    }

    vita_draw_list_page_indicator(*selected_item, total_items, visible_items);

    float preview_x = 596.0f;
    float preview_w = (float)VITA_SCREEN_W - 20.0f - preview_x;
    float preview_y = start_y;
    float preview_h = VITA_LIST_BOTTOM_Y - preview_y;

    vita_draw_card_custom(preview_x, preview_y, preview_w, preview_h, VITA_COLOR_CARD, VITA_COLOR_CARD_BORDER);

    char filter_buf[64];
    char filter_line[64];
    if (s_lib_search[0] != '\0')
        snprintf(filter_line, sizeof(filter_line), "\"%s\" | %d", s_lib_search, total_items);
    else
        snprintf(filter_line, sizeof(filter_line), "%s  |  %d ITEMS", s_lib_filter_names[s_lib_filter], total_items);
    vita_truncate_text(filter_line, preview_w * 0.53f, 0.85f, filter_buf, sizeof(filter_buf));
    vita_draw_badge(preview_x + 14.0f, preview_y + 12.0f, "GAME LIBRARY", VITA_COLOR_AMIGA_RED, VITA_COLOR_TEXT_WHITE);
    vita_draw_text_right(preview_x + preview_w - 14.0f, preview_y + 16.0f, VITA_COLOR_AMIGA_ORANGE, 0.85f, filter_buf);

    bool has_sel = (*selected_item >= 0 && *selected_item < total_items);
    const char *sel_title = has_sel ? s_lib_rows[*selected_item].label : "No selection";
    int sel_kind = has_sel ? s_lib_rows[*selected_item].kind : VITA_LIB_KIND_UNKNOWN;

    if (has_sel && s_lib_cover_row != *selected_item) {
        s_lib_cover_row = *selected_item;
        whdload_cover_load(sel_title);
    } else if (!has_sel && s_lib_cover_row != -1) {
        s_lib_cover_row = -1;
        whdload_cover_unload();
    }

    float art_x = preview_x + 16.0f;
    float art_y = preview_y + 44.0f;
    float art_w = preview_w - 32.0f;
    float art_h = 198.0f;

    if (s_whdload_cover) {
        float surf_w = (float)s_whdload_cover->w;
        float surf_h = (float)s_whdload_cover->h;
        float scale_x = art_w / surf_w;
        float scale_y = art_h / surf_h;
        float final_scale = (scale_x < scale_y) ? scale_x : scale_y;

        if (final_scale > 1.0f) final_scale = 1.0f;
        if (final_scale < 0.05f) final_scale = 0.05f;

        int draw_w = (int)(surf_w * final_scale);
        int draw_h = (int)(surf_h * final_scale);
        int draw_x = (int)(art_x + (art_w - draw_w) * 0.5f);
        int draw_y = (int)(art_y + (art_h - draw_h) * 0.5f);

        vita_draw_rounded_rect(art_x - 3.0f, art_y - 3.0f, art_w + 6.0f, art_h + 6.0f, 6.0f, RGBA8(10, 13, 20, 255));
        SDL_Rect dst_r = { (Sint16)draw_x, (Sint16)draw_y, (Uint16)draw_w, (Uint16)draw_h };
        SDL_SoftStretch(s_whdload_cover, NULL, prSDLScreen, &dst_r);
    } else {
        static float s_lib_art_angle = 0.0f;
        s_lib_art_angle += 0.07f;
        vita_draw_rounded_rect(art_x, art_y, art_w, art_h, 6.0f, RGBA8(18, 22, 32, 255));
        vita_draw_boing_ball_icon(art_x + (art_w * 0.5f), art_y + (art_h * 0.5f) - 8.0f, 32.0f, s_lib_art_angle);
        vita_draw_text_centered(art_x + (art_w * 0.5f), art_y + art_h - 24.0f, VITA_COLOR_TEXT_MUTED, 0.82f,
            has_sel ? "No boxart - covers/<name>.png" : "Select an item");
    }

    char title_buf[128];
    char type_buf[32];
    const char *type_label = "UNKNOWN";

    bool sel_fav = has_sel && whdload_is_favorite(sel_title);
    vita_draw_text(preview_x + 16.0f, preview_y + 248.0f, VITA_COLOR_TEXT_DIM, 0.75f,
        sel_fav ? "TITLE  -  FAVOURITE" : "TITLE");
    if (sel_fav) {
        vita_truncate_text(sel_title, preview_w - 46.0f, 0.98f, title_buf, sizeof(title_buf));
        vita_draw_text(preview_x + 16.0f, preview_y + 264.0f, VITA_COLOR_ACCENT_GOLD, 0.98f, "*");
        vita_draw_text(preview_x + 31.0f, preview_y + 264.0f, VITA_COLOR_TEXT_WHITE, 0.98f, title_buf);
    } else {
        vita_truncate_text(sel_title, preview_w - 32.0f, 0.98f, title_buf, sizeof(title_buf));
        vita_draw_text(preview_x + 16.0f, preview_y + 264.0f, VITA_COLOR_TEXT_WHITE, 0.98f, title_buf);
    }

    vita_library_kind_label_for(sel_kind, &type_label);
    snprintf(type_buf, sizeof(type_buf), "%s", type_label);
    vita_draw_badge(preview_x + 16.0f, preview_y + 304.0f, type_buf, vita_lib_badge_color(sel_kind), VITA_COLOR_TEXT_WHITE);
    vita_draw_hint_item(preview_x + preview_w - 160.0f, preview_y + 306.0f, VITA_BTN_CROSS, "LAUNCH");

    if (has_sel && s_lib_rows[*selected_item].source == 0) {
        const VitaLibraryEntry *entry = vita_library_entry(s_lib_rows[*selected_item].index);
        char size_buf[32];
        char info_buf[VITA_LIBRARY_PATH_LEN + 64];

        vita_lib_format_size(entry ? entry->size : 0, size_buf, sizeof(size_buf));
        snprintf(info_buf, sizeof(info_buf), "%s  |  %s", size_buf, entry ? entry->path : "");
        vita_truncate_text(info_buf, preview_w - 32.0f, 0.76f, title_buf, sizeof(title_buf));
        vita_draw_text(preview_x + 16.0f, preview_y + 334.0f, VITA_COLOR_TEXT_MUTED, 0.76f, title_buf);
    } else if (has_sel) {
        char info_buf[128];

        snprintf(info_buf, sizeof(info_buf), "Installed WHDLoad game  |  A1200 AGA Kickstart 3.1");
        vita_truncate_text(info_buf, preview_w - 32.0f, 0.76f, title_buf, sizeof(title_buf));
        vita_draw_text(preview_x + 16.0f, preview_y + 334.0f, VITA_COLOR_TEXT_MUTED, 0.76f, title_buf);
    }

    if (s_lib_status[0] != '\0') {
        char status_buf[160];
        vita_truncate_text(s_lib_status, preview_w - 32.0f, 0.78f, status_buf, sizeof(status_buf));
        vita_draw_text(preview_x + 16.0f, preview_y + 356.0f, VITA_COLOR_AMIGA_GREEN, 0.78f, status_buf);
    }
}

#endif
