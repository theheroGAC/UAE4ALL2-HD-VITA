#ifdef __PSP2__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <math.h>
#include <time.h>
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>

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
#include "cdrom.h"

#include "uae_gui_vita.h"
#include "vita_filters.h"
#include "vita_updater.h"
#include "ftp_server.h"
#include "psp2_kbdvita.h"
#include "library_manager.h"

static void ttf_shutdown_cleanup(void);
static int ttf_ensure_loaded(void);

extern int screenWidth;
extern int mainMenu_case;
extern int bReloadKickstart;
extern int oldkickstart;
extern int kickstart;
extern int emulating;
extern int inside_menu;
extern bool resetOnStartingApp;
extern char launchDir[300];
extern char currentDir[300];
extern char uae4all_image_file0[256];
extern char uae4all_image_file1[256];
extern char uae4all_image_file2[256];
extern char uae4all_image_file3[256];
extern char uae4all_hard_file0[256];
extern char uae4all_hard_file1[256];
extern char uae4all_hard_file2[256];
extern char uae4all_hard_file3[256];
extern char uae4all_hard_dir[256];
extern void setCpuSpeed(void);
extern int displaying_menu;
extern int kickstart_warning;
extern char romfile[256];
extern int uae4all_init_rom(const char *romfile);
extern "C" int SDL_VITA_SetScreenTextureShader(int shader_id, int num_params, const float *params);

extern SDL_Surface *prSDLScreen;

#ifndef PRIVATE_HW_DATA
#define PRIVATE_HW_DATA
typedef struct private_hwdata {
    vita2d_texture *texture;
    SDL_Rect dst;
} private_hwdata;
#endif

static void vita_gui_free_screen(void)
{
    if (prSDLScreen == NULL)
        return;

    write_log("[VITA] vita_gui_free_screen: freeing %dx%d\n", prSDLScreen->w, prSDLScreen->h);
    vita2d_wait_rendering_done();
    SDL_FreeSurface(prSDLScreen);
    prSDLScreen = NULL;
    write_log("[VITA] vita_gui_free_screen: done\n");
}

static bool s_gui_initialized = false;
static float s_boing_angle = 0.0f;
static VitaGuiTab s_active_tab = VITA_TAB_LIBRARY;
static int s_tab_selected_item[VITA_TAB_COUNT] = {0};
static int s_save_as_ime_active = 0;
static int s_save_as_ime_result = 0;
static char s_save_as_ime_name[100];
void vita_gui_save_as_started(void) { s_save_as_ime_active = 1; }
extern char *config_filename;
extern const char *config_save_as_name;
extern int buttonSelect[4];
extern int buttonStart[4];

static const unsigned char s_font_8x8[96][8] = {
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x18,0x3C,0x3C,0x18,0x18,0x00,0x18,0x00},
    {0x66,0x66,0x24,0x00,0x00,0x00,0x00,0x00},
    {0x6C,0x6C,0xFE,0x6C,0xFE,0x6C,0x6C,0x00},
    {0x18,0x7E,0x18,0x3C,0x66,0x3C,0x18,0x7E},
    {0x00,0xC6,0xCC,0x18,0x30,0x66,0xC6,0x00},
    {0x38,0x6C,0x38,0x76,0xDC,0xCC,0x76,0x00},
    {0x18,0x18,0x30,0x00,0x00,0x00,0x00,0x00},
    {0x0C,0x18,0x30,0x30,0x30,0x18,0x0C,0x00},
    {0x30,0x18,0x0C,0x0C,0x0C,0x18,0x30,0x00},
    {0x00,0x66,0x3C,0xFF,0x3C,0x66,0x00,0x00},
    {0x00,0x18,0x18,0x7E,0x18,0x18,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x30},
    {0x00,0x00,0x00,0x7E,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x00,0x18,0x18,0x00},
    {0x06,0x0C,0x18,0x30,0x60,0xC0,0x80,0x00},
    {0x3C,0x66,0x6E,0x76,0x66,0x66,0x3C,0x00},
    {0x18,0x38,0x18,0x18,0x18,0x18,0x7E,0x00},
    {0x3C,0x66,0x06,0x0C,0x18,0x30,0x7E,0x00},
    {0x3C,0x66,0x06,0x1C,0x06,0x66,0x3C,0x00},
    {0x0C,0x1C,0x34,0x64,0x7E,0x0C,0x0C,0x00},
    {0x7E,0x60,0x7C,0x06,0x06,0x66,0x3C,0x00},
    {0x1C,0x30,0x60,0x7C,0x66,0x66,0x3C,0x00},
    {0x7E,0x06,0x0C,0x18,0x30,0x30,0x30,0x00},
    {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00},
    {0x3C,0x66,0x66,0x3E,0x06,0x0C,0x38,0x00},
    {0x00,0x18,0x18,0x00,0x18,0x18,0x00,0x00},
    {0x00,0x18,0x18,0x00,0x18,0x18,0x30,0x00},
    {0x0C,0x18,0x30,0x60,0x30,0x18,0x0C,0x00},
    {0x00,0x00,0x7E,0x00,0x7E,0x00,0x00,0x00},
    {0x30,0x18,0x0C,0x06,0x0C,0x18,0x30,0x00},
    {0x3C,0x66,0x06,0x0C,0x18,0x00,0x18,0x00},
    {0x3C,0x66,0x6E,0x6E,0x60,0x62,0x3C,0x00},
    {0x18,0x3C,0x66,0x66,0x7E,0x66,0x66,0x00},
    {0x7C,0x66,0x66,0x7C,0x66,0x66,0x7C,0x00},
    {0x3C,0x66,0x60,0x60,0x60,0x66,0x3C,0x00},
    {0x78,0x6C,0x66,0x66,0x66,0x6C,0x78,0x00},
    {0x7E,0x60,0x60,0x7C,0x60,0x60,0x7E,0x00},
    {0x7E,0x60,0x60,0x7C,0x60,0x60,0x60,0x00},
    {0x3C,0x66,0x60,0x6E,0x66,0x66,0x3C,0x00},
    {0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x00},
    {0x7E,0x18,0x18,0x18,0x18,0x18,0x7E,0x00},
    {0x06,0x06,0x06,0x06,0x06,0x66,0x3C,0x00},
    {0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x00},
    {0x60,0x60,0x60,0x60,0x60,0x60,0x7E,0x00},
    {0x63,0x77,0x7F,0x6B,0x63,0x63,0x63,0x00},
    {0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66,0x00},
    {0x3C,0x66,0x66,0x66,0x66,0x66,0x3C,0x00},
    {0x7C,0x66,0x66,0x7C,0x60,0x60,0x60,0x00},
    {0x3C,0x66,0x66,0x66,0x6E,0x3C,0x0E,0x00},
    {0x7C,0x66,0x66,0x7C,0x78,0x6C,0x66,0x00},
    {0x3C,0x66,0x60,0x3C,0x06,0x66,0x3C,0x00},
    {0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x00},
    {0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x00},
    {0x66,0x66,0x66,0x66,0x66,0x3C,0x18,0x00},
    {0x63,0x63,0x63,0x6B,0x7F,0x77,0x63,0x00},
    {0x66,0x66,0x3C,0x18,0x3C,0x66,0x66,0x00},
    {0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x00},
    {0x7E,0x06,0x0C,0x18,0x30,0x60,0x7E,0x00},
    {0x3C,0x30,0x30,0x30,0x30,0x30,0x3C,0x00},
    {0xC0,0x60,0x30,0x18,0x0C,0x06,0x02,0x00},
    {0x3C,0x0C,0x0C,0x0C,0x0C,0x0C,0x3C,0x00},
    {0x18,0x3C,0x66,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x00,0x00,0xFF,0x00},
    {0x30,0x18,0x0C,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x3C,0x06,0x3E,0x66,0x3E,0x00},
    {0x60,0x60,0x7C,0x66,0x66,0x66,0x7C,0x00},
    {0x00,0x00,0x3C,0x66,0x60,0x66,0x3C,0x00},
    {0x06,0x06,0x3E,0x66,0x66,0x66,0x3E,0x00},
    {0x00,0x00,0x3C,0x66,0x7E,0x60,0x3C,0x00},
    {0x1C,0x30,0x7C,0x30,0x30,0x30,0x30,0x00},
    {0x00,0x00,0x3E,0x66,0x66,0x3E,0x06,0x3C},
    {0x60,0x60,0x7C,0x66,0x66,0x66,0x66,0x00},
    {0x18,0x00,0x38,0x18,0x18,0x18,0x3C,0x00},
    {0x0C,0x00,0x1C,0x0C,0x0C,0x0C,0x6C,0x38},
    {0x60,0x60,0x66,0x6C,0x78,0x6C,0x66,0x00},
    {0x38,0x18,0x18,0x18,0x18,0x18,0x3C,0x00},
    {0x00,0x00,0x66,0x7F,0x7B,0x63,0x63,0x00},
    {0x00,0x00,0x7C,0x66,0x66,0x66,0x66,0x00},
    {0x00,0x00,0x3C,0x66,0x66,0x66,0x3C,0x00},
    {0x00,0x00,0x7C,0x66,0x66,0x7C,0x60,0x60},
    {0x00,0x00,0x3E,0x66,0x66,0x3E,0x06,0x06},
    {0x00,0x00,0x7C,0x66,0x60,0x60,0x60,0x00},
    {0x00,0x00,0x3E,0x60,0x3C,0x06,0x7C,0x00},
    {0x18,0x18,0x7E,0x18,0x18,0x18,0x0C,0x00},
    {0x00,0x00,0x66,0x66,0x66,0x66,0x3E,0x00},
    {0x00,0x00,0x66,0x66,0x66,0x3C,0x18,0x00},
    {0x00,0x00,0x63,0x6B,0x7F,0x77,0x36,0x00},
    {0x00,0x00,0x66,0x3C,0x18,0x3C,0x66,0x00},
    {0x00,0x00,0x66,0x66,0x66,0x3E,0x06,0x3C},
    {0x00,0x00,0x7E,0x0C,0x18,0x30,0x7E,0x00},
    {0x0E,0x18,0x18,0x70,0x18,0x18,0x0E,0x00},
    {0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x00},
    {0x70,0x18,0x18,0x0E,0x18,0x18,0x70,0x00},
    {0x76,0xDC,0x00,0x00,0x00,0x00,0x00,0x00},
    {0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00} 
};

static const unsigned char s_char_widths[96] = {
    4, 3, 5, 7, 7, 7, 7, 3, 4, 4, 6, 7, 3, 6, 3, 6,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 3, 3, 5, 7, 5, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 4, 6, 7, 6, 8, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 8, 7, 7, 7, 4, 6, 4, 5, 7,
    3, 6, 6, 6, 6, 6, 5, 6, 3, 4, 6, 3, 8, 6, 6, 6,
    6, 5, 6, 5, 6, 6, 8, 6, 6, 6, 4, 3, 4, 7, 0     
};

static const char *s_tab_names[VITA_TAB_COUNT] = {
    "Lib",
    "Floppy",
    "HDD",
    "WHD",
    "Preset",
    "HW",
    "CD32",
    "Video",
    "Pad",
    "Save",
    "Sys"
};

static const VitaGuiTab s_all_tabs[VITA_TAB_COUNT] = {
    VITA_TAB_LIBRARY,
    VITA_TAB_FLOPPY,
    VITA_TAB_HARD_DISK,
    VITA_TAB_WHDLOAD,
    VITA_TAB_PRESETS,
    VITA_TAB_HARDWARE,
    VITA_TAB_CD32,
    VITA_TAB_DISPLAY,
    VITA_TAB_CONTROLS,
    VITA_TAB_SAVESTATES,
    VITA_TAB_SYSTEM
};

static const VitaGuiTab s_simple_tabs[5] = {
    VITA_TAB_LIBRARY,
    VITA_TAB_DISPLAY,
    VITA_TAB_CONTROLS,
    VITA_TAB_SAVESTATES,
    VITA_TAB_SYSTEM
};

static const char *s_simple_tab_names[5] = {
    "Library",
    "Display",
    "Controls",
    "Savestates",
    "System"
};

static const VitaGuiTab *vita_get_visible_tabs(int *count)
{
    if (mainMenu_vitaExpertMode) {
        if (count) *count = VITA_TAB_COUNT;
        return s_all_tabs;
    }
    if (count) *count = 5;
    return s_simple_tabs;
}

static int vita_find_visible_tab_index(VitaGuiTab tab, const VitaGuiTab *tabs, int count)
{
    for (int i = 0; i < count; i++) {
        if (tabs[i] == tab)
            return i;
    }
    return 0;
}

static const char *vita_visible_tab_label(VitaGuiTab tab, int vis_idx)
{
    if (!mainMenu_vitaExpertMode && vis_idx >= 0 && vis_idx < 5)
        return s_simple_tab_names[vis_idx];
    return s_tab_names[tab];
}

int vita_gui_init(void)
{
    write_log("[VITA] vita_gui_init: entry\n");
    vita_ui_mode_load();
    vita_crt_curvature_load();
    SDL_VITA_SetScreenTextureShader(-1, 0, NULL);
    if (s_gui_initialized && prSDLScreen != NULL && prSDLScreen->w == VITA_SCREEN_W && prSDLScreen->h == VITA_SCREEN_H)
        return 0;

    vita_gui_free_screen();
    write_log("[VITA] vita_gui_init: free_screen done\n");

    displaying_menu = 1;

    prSDLScreen = SDL_SetVideoMode(VITA_SCREEN_W, VITA_SCREEN_H, 16, SDL_HWSURFACE | SDL_DOUBLEBUF);
    if (prSDLScreen == NULL) {
        prSDLScreen = SDL_SetVideoMode(VITA_SCREEN_W, VITA_SCREEN_H, 16, SDL_SWSURFACE | SDL_DOUBLEBUF);
    }
    if (prSDLScreen == NULL) {
        write_log("[VITA] vita_gui_init: SDL_SetVideoMode failed\n");
        return -1;
    }
    SDL_SetVideoModeScaling(0, 0, VITA_SCREEN_W, VITA_SCREEN_H);
    SDL_SetVideoModeBilinear(1);
    vita_reset_auto_display_scaling();

    sceTouchSetSamplingState(SCE_TOUCH_PORT_FRONT, SCE_TOUCH_SAMPLING_STATE_START);
    sceCtrlSetSamplingMode(SCE_CTRL_MODE_ANALOG);

    vita_gui_show_boot_splash("Initializing interface", 0.25f);
    ttf_ensure_loaded();
    vita_gui_show_boot_splash("Loading interface assets", 0.55f);

    write_log("[VITA] vita_gui_init: menu screen ready (%dx%d)\n", prSDLScreen->w, prSDLScreen->h);
    s_gui_initialized = true;
    return 0;
}

void vita_gui_shutdown(void)
{
    s_gui_initialized = false;
}

static void vita_shutdown_glyph_cache(void);

void vita_gui_shutdown_final(void)
{
    vita_ftp_stop();
    vita_shutdown_glyph_cache();
    ttf_shutdown_cleanup();
    s_gui_initialized = false;
    vita_gui_free_screen();
    displaying_menu = 0;
}

void vita_gui_prepare_exit(void)
{
    if (prSDLScreen) {
        vita2d_wait_rendering_done();
        SDL_FreeSurface(prSDLScreen);
        prSDLScreen = NULL;
    }
    s_gui_initialized = false;
    displaying_menu = 0;
}

void vita_gui_update_input(VitaInputState *input)
{
    input->prev_pad = input->pad;
    sceCtrlPeekBufferPositive(0, &input->pad, 1);

    if (input->pad.ly < 50)  input->pad.buttons |= SCE_CTRL_UP;
    if (input->pad.ly > 205) input->pad.buttons |= SCE_CTRL_DOWN;
    if (input->pad.lx < 50)  input->pad.buttons |= SCE_CTRL_LEFT;
    if (input->pad.lx > 205) input->pad.buttons |= SCE_CTRL_RIGHT;

    input->pressed  = input->pad.buttons & ~input->prev_pad.buttons;
    input->released = ~input->pad.buttons & input->prev_pad.buttons;
    input->held     = input->pad.buttons;

    SceTouchData touch;
    sceTouchPeek(SCE_TOUCH_PORT_FRONT, &touch, 1);

    if (touch.reportNum > 0) {
        input->touch_x = (touch.report[0].x * VITA_SCREEN_W) / 1920;
        input->touch_y = (touch.report[0].y * VITA_SCREEN_H) / 1088;
        input->touch_active = 1;
        input->touch_hold_frames++;
        input->touch_tap = (input->touch_hold_frames == 1) ? 1 : 0;
    } else {
        input->touch_active = 0;
        input->touch_hold_frames = 0;
        input->touch_tap = 0;
    }
}

void vita_gui_update_system_info(VitaSystemInfo *sysinfo)
{
    SceDateTime dt;
    sceRtcGetCurrentClockLocalTime(&dt);
    snprintf(sysinfo->time_str, sizeof(sysinfo->time_str), "%02d:%02d", dt.hour, dt.minute);
    snprintf(sysinfo->date_str, sizeof(sysinfo->date_str), "%02d/%02d/%04d", dt.day, dt.month, dt.year);

    sysinfo->battery_percent = scePowerGetBatteryLifePercent();
    sysinfo->is_charging = (scePowerIsBatteryCharging() == 1);
}

static inline Uint32 to_sdl_color(unsigned int col)
{
    Uint8 r = (col >> 0) & 0xFF;
    Uint8 g = (col >> 8) & 0xFF;
    Uint8 b = (col >> 16) & 0xFF;
    return SDL_MapRGB(prSDLScreen->format, r, g, b);
}

#define TTF_PX_MIN 10
#define TTF_PX_MAX 36
#define TTF_FONT_SLOTS 12
#define TTF_CACHE_MAX 640

typedef struct {
    char text[192];
    int px;
    Uint32 col;
    SDL_Surface *surface;
} TtfStringCache;

static char s_ttf_path[256] = "";
static TTF_Font *s_ttf_fonts[TTF_FONT_SLOTS] = {0};
static int s_ttf_font_px[TTF_FONT_SLOTS] = {0};
static TtfStringCache s_ttf_cache[TTF_CACHE_MAX] = {{0}};
static int s_ttf_cache_next = 0;
static int s_ttf_ready = 0;
static int s_ttf_checked = 0;
static unsigned short s_ttf_adv[TTF_PX_MAX - TTF_PX_MIN + 1][128];
static unsigned char s_ttf_adv_valid[TTF_PX_MAX - TTF_PX_MIN + 1][128];

static void ttf_string_cache_clear(void)
{
    for (int i = 0; i < TTF_CACHE_MAX; i++) {
        if (s_ttf_cache[i].surface) {
            SDL_FreeSurface(s_ttf_cache[i].surface);
            s_ttf_cache[i].surface = NULL;
        }
    }
    s_ttf_cache_next = 0;
    memset(s_ttf_adv_valid, 0, sizeof(s_ttf_adv_valid));
}

static void ttf_shutdown_cleanup(void)
{
    for (int i = 0; i < TTF_FONT_SLOTS; i++) {
        if (s_ttf_fonts[i]) {
            TTF_CloseFont(s_ttf_fonts[i]);
            s_ttf_fonts[i] = NULL;
            s_ttf_font_px[i] = 0;
        }
    }
    ttf_string_cache_clear();
    s_ttf_checked = 0;
    s_ttf_ready = 0;
}

static int ttf_ensure_loaded(void)
{
    if (s_ttf_checked)
        return s_ttf_ready;
    s_ttf_checked = 1;

    if (TTF_Init() < 0) {
        write_log("[VITA] TTF_Init failed: %s\n", TTF_GetError());
        return 0;
    }

    const char *paths[2];
    paths[0] = "ux0:/data/uae4all/font.ttf";
    paths[1] = "app0:/data/font.ttf";
    for (int i = 0; i < 2; i++) {
        TTF_Font *probe = TTF_OpenFont(paths[i], 16);
        if (probe) {
            TTF_CloseFont(probe);
            strncpy(s_ttf_path, paths[i], sizeof(s_ttf_path) - 1);
            s_ttf_path[sizeof(s_ttf_path) - 1] = '\0';
            s_ttf_ready = 1;
            write_log("[VITA] TrueType font: %s\n", s_ttf_path);
            return 1;
        }
    }
    write_log("[VITA] No TTF font found; using built-in 8x8 font\n");
    return 0;
}

static TTF_Font *ttf_font_for_px(int px)
{
    for (int i = 0; i < TTF_FONT_SLOTS; i++) {
        if (s_ttf_font_px[i] == px && s_ttf_fonts[i])
            return s_ttf_fonts[i];
    }
    int slot = 0;
    for (int i = 0; i < TTF_FONT_SLOTS; i++) {
        if (!s_ttf_fonts[i]) { slot = i; break; }
    }
    if (s_ttf_fonts[slot]) {
        TTF_CloseFont(s_ttf_fonts[slot]);
        s_ttf_fonts[slot] = NULL;
        s_ttf_font_px[slot] = 0;
        ttf_string_cache_clear();
    }
    s_ttf_fonts[slot] = TTF_OpenFont(s_ttf_path, px);
    if (s_ttf_fonts[slot])
        s_ttf_font_px[slot] = px;
    return s_ttf_fonts[slot];
}

static int ttf_advance_char(TTF_Font *font, int px, unsigned char c)
{
    if (c >= 128)
        return (c >= 32 && c <= 126) ? s_char_widths[c - 32] : 6;
    int ri = px - TTF_PX_MIN;
    if (ri < 0 || ri > TTF_PX_MAX - TTF_PX_MIN)
        return 0;
    if (!s_ttf_adv_valid[ri][c]) {
        int minx, maxx, miny, maxy, adv;
        s_ttf_adv_valid[ri][c] = 1;
        if (TTF_GlyphMetrics(font, (Uint16)c, &minx, &maxx, &miny, &maxy, &adv) == 0 && adv > 0)
            s_ttf_adv[ri][c] = (unsigned short)adv;
    }
    return s_ttf_adv[ri][c];
}

static int ttf_px_for_scale(float scale)
{
    int raw = (int)(scale * 18.0f + 0.5f);
    if (raw <= 13) return 13;
    if (raw <= 16) return 16;
    if (raw <= 19) return 19;
    return 21;
}

static SDL_Surface *ttf_render_line(int px, Uint32 col, const char *line, int *out_width)
{
    size_t len = strlen(line);
    if (len == 0 || len >= sizeof(s_ttf_cache[0].text))
        return NULL;

    for (int i = 0; i < TTF_CACHE_MAX; i++) {
        TtfStringCache *e = &s_ttf_cache[i];
        if (e->surface && e->px == px && e->col == col && strcmp(e->text, line) == 0) {
            *out_width = e->surface->w;
            return e->surface;
        }
    }

    TTF_Font *font = ttf_font_for_px(px);
    if (!font)
        return NULL;

    SDL_Color c;
    c.r = (Uint8)((col >> 0) & 0xFF);
    c.g = (Uint8)((col >> 8) & 0xFF);
    c.b = (Uint8)((col >> 16) & 0xFF);
    SDL_Surface *s = TTF_RenderUTF8_Blended(font, (char *)line, c);
    if (!s)
        return NULL;

    TtfStringCache *e = &s_ttf_cache[s_ttf_cache_next];
    s_ttf_cache_next = (s_ttf_cache_next + 1) % TTF_CACHE_MAX;
    if (e->surface)
        SDL_FreeSurface(e->surface);
    e->surface = s;
    e->px = px;
    e->col = col;
    strncpy(e->text, line, sizeof(e->text) - 1);
    e->text[sizeof(e->text) - 1] = '\0';

    *out_width = s->w;
    return s;
}

static bool vita_draw_text_ttf(float x, float y, unsigned int color, float scale, const char *text)
{
    if (!prSDLScreen || !text)
        return text && text[0] == 0;
    if (!ttf_ensure_loaded() || text[0] == '\0')
        return false;

    int px = ttf_px_for_scale(scale);
    TTF_Font *font = ttf_font_for_px(px);
    if (!font)
        return false;

    int cur_x = (int)x;
    int cur_y = (int)y;
    const char *p = text;
    while (*p) {
        const char *nl = strchr(p, '\n');
        char line[192];
        if (nl) {
            size_t n = (size_t)(nl - p);
            if (n >= sizeof(line)) n = sizeof(line) - 1;
            memcpy(line, p, n);
            line[n] = '\0';
        } else {
            if (strlen(p) >= sizeof(line))
                return false;
            strcpy(line, p);
        }
        int w = 0;
        SDL_Surface *s = ttf_render_line(px, color, line, &w);
        if (!s)
            return false;
        SDL_Rect r = { (Sint16)cur_x, (Sint16)cur_y, (Uint16)s->w, (Uint16)s->h };
        SDL_BlitSurface(s, NULL, prSDLScreen, &r);
        if (!nl)
            break;
        cur_y += TTF_FontLineSkip(font);
        p = nl + 1;
    }
    return true;
}


void vita_draw_rounded_rect(float x, float y, float w, float h, float r, unsigned int color)
{
    if (!prSDLScreen || w <= 0 || h <= 0) return;
    Uint32 sdl_col = to_sdl_color(color);

    int xi = (int)x;
    int yi = (int)y;
    int wi = (int)w;
    int hi = (int)h;

    float rad = r;
    float min_half = ((wi < hi) ? (float)wi : (float)hi) * 0.5f;
    if (rad <= 0.0f || rad < 1.0f) {
        SDL_Rect full = { (Sint16)xi, (Sint16)yi, (Uint16)wi, (Uint16)hi };
        SDL_FillRect(prSDLScreen, &full, sdl_col);
        return;
    }
    if (rad > min_half) rad = min_half;
    int ri = (int)rad;
    if (ri < 1) ri = 1;

    int mid_y = yi + ri;
    int mid_h = hi - 2 * ri;
    if (mid_h > 0) {
        SDL_Rect mid = { (Sint16)xi, (Sint16)mid_y, (Uint16)wi, (Uint16)mid_h };
        SDL_FillRect(prSDLScreen, &mid, sdl_col);
    }

    float radius_sq = (float)ri * (float)ri;
    for (int row = 0; row < ri; row++) {
        float dist_y = (float)ri - (float)row - 0.5f;
        float chord = sqrtf(radius_sq - dist_y * dist_y);
        int inset = ri - (int)(chord + 0.5f);
        if (inset < 0) inset = 0;
        int row_w = wi - 2 * inset;
        if (row_w <= 0) continue;

        SDL_Rect top = { (Sint16)(xi + inset), (Sint16)(yi + row), (Uint16)row_w, 1 };
        SDL_FillRect(prSDLScreen, &top, sdl_col);

        int bot_y = yi + hi - 1 - row;
        if (bot_y > yi + row) {
            SDL_Rect bot = { (Sint16)(xi + inset), (Sint16)bot_y, (Uint16)row_w, 1 };
            SDL_FillRect(prSDLScreen, &bot, sdl_col);
        }
    }
}

void vita_draw_rounded_rect_outline(float x, float y, float w, float h, float r, float thickness, unsigned int color)
{
    if (!prSDLScreen || w <= 0 || h <= 0) return;
    Uint32 sdl_col = to_sdl_color(color);
    Uint16 th = (Uint16)(thickness > 1.0f ? thickness : 1.0f);

    SDL_Rect top = { (Sint16)x, (Sint16)y, (Uint16)w, th };
    SDL_Rect bot = { (Sint16)x, (Sint16)(y + h - th), (Uint16)w, th };
    SDL_Rect lft = { (Sint16)x, (Sint16)y, th, (Uint16)h };
    SDL_Rect rgt = { (Sint16)(x + w - th), (Sint16)y, th, (Uint16)h };

    SDL_FillRect(prSDLScreen, &top, sdl_col);
    SDL_FillRect(prSDLScreen, &bot, sdl_col);
    SDL_FillRect(prSDLScreen, &lft, sdl_col);
    SDL_FillRect(prSDLScreen, &rgt, sdl_col);
}

void vita_draw_card(float x, float y, float w, float h, bool focused, bool active)
{
    unsigned int bg_col = focused ? VITA_COLOR_CARD_FOCUSED : VITA_COLOR_CARD;
    unsigned int border_col = focused ? VITA_COLOR_FOCUS_BORDER : VITA_COLOR_CARD_BORDER;

    vita_draw_rounded_rect(x, y, w, h, 6.0f, bg_col);
    if (focused) {
        vita_draw_rounded_rect_outline(x, y, w, h, 6.0f, 2.0f, border_col);
        vita_draw_rounded_rect(x + 2.0f, y + 3.0f, 4.0f, h - 6.0f, 2.0f, VITA_COLOR_AMIGA_RED);
    } else {
        vita_draw_rounded_rect_outline(x, y, w, h, 6.0f, 1.0f, border_col);
    }
}

void vita_draw_card_custom(float x, float y, float w, float h, unsigned int bg_col, unsigned int border_col)
{
    vita_draw_rounded_rect(x, y, w, h, 6.0f, bg_col);
    vita_draw_rounded_rect_outline(x, y, w, h, 6.0f, 1.0f, border_col);
}


int vita_get_text_width(float scale, const char *text)
{
    if (!text || text[0] == '\0') return 0;

    if (ttf_ensure_loaded()) {
        char line[192];
        size_t n = 0;
        while (text[n] && text[n] != '\n' && n + 1 < sizeof(line)) {
            line[n] = text[n];
            n++;
        }
        line[n] = '\0';
        TTF_Font *font = ttf_font_for_px(ttf_px_for_scale(scale));
        if (font) {
            int w = 0, h = 0;
            if (TTF_SizeUTF8(font, line, &w, &h) == 0)
                return w;
        }
    }

    int total_w = 0;
    float factor = scale * 2.0f;
    for (int i = 0; text[i] != '\0'; i++) {
        unsigned char c = (unsigned char)text[i];
        if (c == '\n') break;
        int cw = (c >= 32 && c <= 126) ? s_char_widths[c - 32] : 6;
        total_w += (int)ceilf((float)(cw + 1) * factor);
    }
    return total_w;
}

int vita_get_text_height(float scale)
{
    return (int)ceilf(8.0f * scale * 2.0f);
}

void vita_truncate_text(const char *in_text, float max_w, float scale, char *out_buf, size_t out_size)
{
    if (!in_text || !out_buf || out_size == 0) return;
    int full_w = vita_get_text_width(scale, in_text);
    if (full_w <= (int)max_w) {
        strncpy(out_buf, in_text, out_size - 1);
        out_buf[out_size - 1] = '\0';
        return;
    }

    int dots_w = vita_get_text_width(scale, "...");
    int cur_w = 0;
    size_t out_idx = 0;
    float factor = scale * 2.0f;
    TTF_Font *tfont = NULL;
    int ttf_px = 0;
    if (ttf_ensure_loaded()) {
        ttf_px = ttf_px_for_scale(scale);
        tfont = ttf_font_for_px(ttf_px);
    }

    for (size_t i = 0; in_text[i] != '\0' && out_idx + 4 < out_size; i++) {
        unsigned char c = (unsigned char)in_text[i];
        int next_w;
        if (tfont) {
            next_w = cur_w + ttf_advance_char(tfont, ttf_px, c) + 2;
        } else {
            int cw = (c >= 32 && c <= 126) ? s_char_widths[c - 32] : 6;
            next_w = cur_w + (int)ceilf((float)(cw + 1) * factor);
        }
        if (next_w + dots_w > (int)max_w) {
            break;
        }
        out_buf[out_idx++] = in_text[i];
        cur_w = next_w;
    }

    out_buf[out_idx++] = '.';
    out_buf[out_idx++] = '.';
    out_buf[out_idx++] = '.';
    out_buf[out_idx] = '\0';
}

void vita_draw_text(float x, float y, unsigned int color, float scale, const char *text)
{
    if (!prSDLScreen || !text || text[0] == '\0') return;

    if (vita_draw_text_ttf(x, y, color, scale, text))
        return;

    Uint32 sdl_col = to_sdl_color(color);
    int cur_x = (int)x;
    int cur_y = (int)y;

    float factor = scale * 2.0f;
    int dot_w = (int)ceilf(factor);
    int dot_h = (int)ceilf(factor);
    if (dot_w < 2) dot_w = 2;
    if (dot_h < 2) dot_h = 2;

    for (int idx = 0; text[idx] != '\0'; idx++) {
        unsigned char c = (unsigned char)text[idx];
        if (c == '\n') {
            cur_x = (int)x;
            cur_y += (int)(10.0f * factor) + 4;
            continue;
        }

        if (c >= 32 && c <= 126) {
            const unsigned char *glyph = s_font_8x8[c - 32];
            int char_w = s_char_widths[c - 32];

            for (int r = 0; r < 8; r++) {
                unsigned char row = glyph[r];
                for (int col = 0; col < 8; col++) {
                    if (row & (0x80 >> col)) {
                        SDL_Rect p = {
                            (Sint16)(cur_x + (int)(col * factor)),
                            (Sint16)(cur_y + (int)(r * factor)),
                            (Uint16)dot_w,
                            (Uint16)dot_h
                        };
                        SDL_FillRect(prSDLScreen, &p, sdl_col);
                    }
                }
            }
            cur_x += (int)ceilf((float)(char_w + 1) * factor);
        } else {
            cur_x += (int)ceilf(7.0f * factor);
        }
    }
}

void vita_draw_textf(float x, float y, unsigned int color, float scale, const char *fmt, ...)
{
    char buf[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    vita_draw_text(x, y, color, scale, buf);
}

void vita_draw_text_centered(float cx, float y, unsigned int color, float scale, const char *text)
{
    int w = vita_get_text_width(scale, text);
    vita_draw_text(cx - ((float)w * 0.5f), y, color, scale, text);
}

void vita_draw_text_right(float rx, float y, unsigned int color, float scale, const char *text)
{
    int w = vita_get_text_width(scale, text);
    vita_draw_text(rx - (float)w, y, color, scale, text);
}

void vita_draw_text_wrapped(float x, float y, float max_w, unsigned int color, float scale, const char *text)
{
    if (!text || text[0] == '\0') return;

    char line_buf[256];
    line_buf[0] = '\0';
    float cur_y = y;
    float line_h = (8.0f * scale * 2.0f) + 6.0f;

    const char *p = text;
    while (*p != '\0') {
        char word[128];
        int w_idx = 0;
        while (*p == ' ') p++;
        if (*p == '\n') {
            if (line_buf[0] != '\0') {
                vita_draw_text(x, cur_y, color, scale, line_buf);
                cur_y += line_h;
                line_buf[0] = '\0';
            }
            p++;
            continue;
        }

        while (*p != '\0' && *p != ' ' && *p != '\n' && w_idx < 120) {
            word[w_idx++] = *p++;
        }
        word[w_idx] = '\0';

        char test_line[256];
        if (line_buf[0] == '\0') {
            snprintf(test_line, sizeof(test_line), "%s", word);
        } else {
            snprintf(test_line, sizeof(test_line), "%s %s", line_buf, word);
        }

        if (vita_get_text_width(scale, test_line) <= (int)max_w) {
            strncpy(line_buf, test_line, sizeof(line_buf) - 1);
        } else {
            if (line_buf[0] != '\0') {
                vita_draw_text(x, cur_y, color, scale, line_buf);
                cur_y += line_h;
            }
            strncpy(line_buf, word, sizeof(line_buf) - 1);
        }
    }

    if (line_buf[0] != '\0') {
        vita_draw_text(x, cur_y, color, scale, line_buf);
    }
}


static SDL_Surface *s_glyph_cache[10] = { NULL };
static SDL_Surface *s_rom_chip_surf = NULL;

static void vita_shutdown_glyph_cache(void)
{
    for (int i = 0; i < 10; i++) {
        if (s_glyph_cache[i]) {
            SDL_FreeSurface(s_glyph_cache[i]);
            s_glyph_cache[i] = NULL;
        }
    }
    if (s_rom_chip_surf) {
        SDL_FreeSurface(s_rom_chip_surf);
        s_rom_chip_surf = NULL;
    }
}

static float glyph_clamp01(float v)
{
    return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

static float glyph_smoothstep(float e0, float e1, float x)
{
    float t = glyph_clamp01((x - e0) / (e1 - e0));
    return t * t * (3.0f - 2.0f * t);
}

static float sd_segment(float px, float py, float ax, float ay, float bx, float by)
{
    float pax = px - ax, pay = py - ay;
    float bax = bx - ax, bay = by - ay;
    float denom = bax * bax + bay * bay;
    float h = denom > 0.0001f ? glyph_clamp01((pax * bax + pay * bay) / denom) : 0.0f;
    float dx = pax - bax * h;
    float dy = pay - bay * h;
    return sqrtf(dx * dx + dy * dy);
}

static float sd_round_box(float px, float py, float cx, float cy, float hx, float hy, float r)
{
    float dx = fabsf(px - cx) - (hx - r);
    float dy = fabsf(py - cy) - (hy - r);
    float mx = dx > 0.0f ? dx : 0.0f;
    float my = dy > 0.0f ? dy : 0.0f;
    float out_d = sqrtf(mx * mx + my * my);
    float in_d = (dx > dy ? dx : dy);
    if (in_d > 0.0f) in_d = 0.0f;
    return out_d + in_d - r;
}

static void mix_rgba(float *dr, float *dg, float *db, float *da,
                     float sr, float sg, float sb, float sa)
{
    if (sa <= 0.0f) return;
    float inv = 1.0f - sa;
    *dr = sr * sa + (*dr) * inv;
    *dg = sg * sa + (*dg) * inv;
    *db = sb * sa + (*db) * inv;
    *da = sa + (*da) * inv;
}

static SDL_Surface *build_glyph_surface(VitaButtonGlyph glyph)
{
    int w = 22, h = 22;
    if (glyph == VITA_BTN_L || glyph == VITA_BTN_R) w = 30;
    else if (glyph == VITA_BTN_START) w = 64;
    else if (glyph == VITA_BTN_SELECT) w = 70;

    SDL_Surface *surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32,
        0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000);
    if (!surf) return NULL;
    SDL_SetAlpha(surf, SDL_SRCALPHA, 255);

    Uint32 *pixels = (Uint32 *)surf->pixels;
    int pitch_px = surf->pitch / 4;

    for (int py = 0; py < h; py++) {
        float y = (float)py + 0.5f;
        for (int px = 0; px < w; px++) {
            float x = (float)px + 0.5f;
            float r = 0.0f, g = 0.0f, b = 0.0f, a = 0.0f;

            if (glyph <= VITA_BTN_TRIANGLE || glyph == VITA_BTN_DPAD || glyph == VITA_BTN_ANALOG) {
                float cx = 11.0f, cy = 11.0f;
                float d_outer = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)) - 10.2f;
                float bg_a = 1.0f - glyph_smoothstep(-0.7f, 0.7f, d_outer);
                if (bg_a > 0.0f) {
                    float t_grad = glyph_clamp01(y / (float)h);
                    float br = 44.0f - 22.0f * t_grad;
                    float bg = 56.0f - 28.0f * t_grad;
                    float bb = 78.0f - 36.0f * t_grad;

                    if (d_outer < -1.0f && d_outer > -4.0f && y < 10.0f) {
                        float gleam = (1.0f - glyph_clamp01((y - 2.0f) / 7.5f)) * 0.25f;
                        br += 160.0f * gleam;
                        bg += 180.0f * gleam;
                        bb += 210.0f * gleam;
                    }
                    mix_rgba(&r, &g, &b, &a, br, bg, bb, bg_a);

                    float rr = 120.0f, rg = 140.0f, rb = 175.0f;
                    if (glyph == VITA_BTN_CROSS) { rr = 75.0f; rg = 165.0f; rb = 255.0f; }
                    else if (glyph == VITA_BTN_CIRCLE) { rr = 255.0f; rg = 92.0f; rb = 108.0f; }
                    else if (glyph == VITA_BTN_SQUARE) { rr = 240.0f; rg = 115.0f; rb = 210.0f; }
                    else if (glyph == VITA_BTN_TRIANGLE) { rr = 52.0f; rg = 224.0f; rb = 150.0f; }

                    float d_rim = fabsf(d_outer + 0.65f);
                    float rim_a = (1.0f - glyph_smoothstep(0.3f, 1.1f, d_rim)) * bg_a * 0.85f;
                    mix_rgba(&r, &g, &b, &a, rr, rg, rb, rim_a);

                    float d_sym = 99.0f;
                    float sr = 240.0f, sg = 245.0f, sb = 255.0f;
                    if (glyph == VITA_BTN_CROSS) {
                        float d1 = sd_segment(x, y, 6.8f, 6.8f, 15.2f, 15.2f);
                        float d2 = sd_segment(x, y, 15.2f, 6.8f, 6.8f, 15.2f);
                        d_sym = (d1 < d2 ? d1 : d2) - 1.15f;
                        sr = 105.0f; sg = 195.0f; sb = 255.0f;
                    } else if (glyph == VITA_BTN_CIRCLE) {
                        float dc = fabsf(sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)) - 4.8f);
                        d_sym = dc - 1.1f;
                        sr = 255.0f; sg = 105.0f; sb = 118.0f;
                    } else if (glyph == VITA_BTN_SQUARE) {
                        float ds = fabsf(sd_round_box(x, y, cx, cy, 4.4f, 4.4f, 0.9f));
                        d_sym = ds - 1.05f;
                        sr = 246.0f; sg = 135.0f; sb = 220.0f;
                    } else if (glyph == VITA_BTN_TRIANGLE) {
                        float d1 = sd_segment(x, y, 11.0f, 5.7f, 6.0f, 14.7f);
                        float d2 = sd_segment(x, y, 6.0f, 14.7f, 16.0f, 14.7f);
                        float d3 = sd_segment(x, y, 16.0f, 14.7f, 11.0f, 5.7f);
                        d_sym = d1 < d2 ? d1 : d2;
                        if (d3 < d_sym) d_sym = d3;
                        d_sym -= 1.0f;
                        sr = 66.0f; sg = 236.0f; sb = 160.0f;
                    } else if (glyph == VITA_BTN_DPAD) {
                        float dh = sd_round_box(x, y, cx, cy, 5.8f, 1.9f, 0.7f);
                        float dv = sd_round_box(x, y, cx, cy, 1.9f, 5.8f, 0.7f);
                        d_sym = (dh < dv ? dh : dv);
                        sr = 226.0f; sg = 235.0f; sb = 250.0f;
                    } else {
                        float da = sqrtf((x - cx) * (x - cx) + (y - cy) * (y - cy)) - 4.8f;
                        d_sym = da;
                        sr = 210.0f; sg = 222.0f; sb = 240.0f;
                    }

                    float sym_a = (1.0f - glyph_smoothstep(-0.6f, 0.6f, d_sym)) * bg_a;
                    mix_rgba(&r, &g, &b, &a, sr, sg, sb, sym_a);
                }
            } else if (glyph == VITA_BTN_L || glyph == VITA_BTN_R) {
                float shift_x = (glyph == VITA_BTN_L) ? 1.5f : -1.5f;
                float d_box = sd_round_box(x + shift_x, y, (float)w * 0.5f + shift_x, 11.0f, (float)w * 0.5f - 1.2f, 9.2f, 5.5f);
                float bg_a = 1.0f - glyph_smoothstep(-0.7f, 0.7f, d_box);
                if (bg_a > 0.0f) {
                    float t_grad = glyph_clamp01(y / (float)h);
                    float br = 54.0f - 24.0f * t_grad;
                    float bg = 68.0f - 30.0f * t_grad;
                    float bb = 94.0f - 40.0f * t_grad;
                    mix_rgba(&r, &g, &b, &a, br, bg, bb, bg_a);

                    float d_rim = fabsf(d_box + 0.6f);
                    float rim_a = (1.0f - glyph_smoothstep(0.2f, 1.0f, d_rim)) * bg_a * 0.9f;
                    mix_rgba(&r, &g, &b, &a, 140.0f, 162.0f, 196.0f, rim_a);

                    float d_txt = 99.0f;
                    if (glyph == VITA_BTN_L) {
                        float d1 = sd_segment(x, y, 12.2f, 6.2f, 12.2f, 15.8f);
                        float d2 = sd_segment(x, y, 12.2f, 15.8f, 18.2f, 15.8f);
                        d_txt = (d1 < d2 ? d1 : d2) - 1.05f;
                    } else {
                        float d1 = sd_segment(x, y, 11.8f, 6.2f, 11.8f, 15.8f);
                        float d2 = sd_segment(x, y, 11.8f, 6.2f, 16.5f, 6.2f);
                        float d3 = sd_segment(x, y, 16.5f, 6.2f, 17.5f, 8.6f);
                        float d4 = sd_segment(x, y, 17.5f, 8.6f, 16.5f, 11.0f);
                        float d5 = sd_segment(x, y, 16.5f, 11.0f, 11.8f, 11.0f);
                        float d6 = sd_segment(x, y, 14.4f, 11.0f, 17.8f, 15.8f);
                        d_txt = d1;
                        if (d2 < d_txt) d_txt = d2;
                        if (d3 < d_txt) d_txt = d3;
                        if (d4 < d_txt) d_txt = d4;
                        if (d5 < d_txt) d_txt = d5;
                        if (d6 < d_txt) d_txt = d6;
                        d_txt -= 1.0f;
                    }
                    float txt_a = (1.0f - glyph_smoothstep(-0.55f, 0.55f, d_txt)) * bg_a;
                    mix_rgba(&r, &g, &b, &a, 245.0f, 248.0f, 255.0f, txt_a);
                }
            } else {
                float d_pill = sd_round_box(x, y, (float)w * 0.5f, 11.0f, (float)w * 0.5f - 1.0f, 9.2f, 6.5f);
                float bg_a = 1.0f - glyph_smoothstep(-0.7f, 0.7f, d_pill);
                if (bg_a > 0.0f) {
                    float t_grad = glyph_clamp01(y / (float)h);
                    float br = 44.0f - 18.0f * t_grad;
                    float bg = 56.0f - 24.0f * t_grad;
                    float bb = 78.0f - 32.0f * t_grad;
                    mix_rgba(&r, &g, &b, &a, br, bg, bb, bg_a);

                    float d_rim = fabsf(d_pill + 0.6f);
                    float rim_a = (1.0f - glyph_smoothstep(0.2f, 1.0f, d_rim)) * bg_a * 0.9f;
                    mix_rgba(&r, &g, &b, &a, 115.0f, 136.0f, 168.0f, rim_a);
                }
            }

            Uint8 ir = (Uint8)(r < 0.0f ? 0 : (r > 255.0f ? 255 : r + 0.5f));
            Uint8 ig = (Uint8)(g < 0.0f ? 0 : (g > 255.0f ? 255 : g + 0.5f));
            Uint8 ib = (Uint8)(b < 0.0f ? 0 : (b > 255.0f ? 255 : b + 0.5f));
            Uint8 ia = (Uint8)(a <= 0.0f ? 0 : (a >= 1.0f ? 255 : a * 255.0f + 0.5f));
            pixels[py * pitch_px + px] = SDL_MapRGBA(surf->format, ir, ig, ib, ia);
        }
    }

    return surf;
}

void vita_draw_button_glyph(float x, float y, VitaButtonGlyph glyph)
{
    if (!prSDLScreen || glyph < 0 || glyph >= 10) return;

    if (!s_glyph_cache[glyph])
        s_glyph_cache[glyph] = build_glyph_surface(glyph);

    if (s_glyph_cache[glyph]) {
        SDL_Rect dst = { (Sint16)(x + 0.5f), (Sint16)(y + 0.5f),
                         (Uint16)s_glyph_cache[glyph]->w, (Uint16)s_glyph_cache[glyph]->h };
        SDL_BlitSurface(s_glyph_cache[glyph], NULL, prSDLScreen, &dst);
        if (glyph == VITA_BTN_START)
            vita_draw_text_centered(x + 32.0f, y + 3.0f, VITA_COLOR_TEXT_WHITE, 0.80f, "START");
        else if (glyph == VITA_BTN_SELECT)
            vita_draw_text_centered(x + 35.0f, y + 3.0f, VITA_COLOR_TEXT_WHITE, 0.80f, "SELECT");
    }
}

static float vita_hint_offset_x(VitaButtonGlyph glyph)
{
    if (glyph == VITA_BTN_START) return 72.0f;
    if (glyph == VITA_BTN_SELECT) return 78.0f;
    if (glyph == VITA_BTN_L || glyph == VITA_BTN_R) return 38.0f;
    return 30.0f;
}

static float vita_hint_label_scale(const char *label)
{
    return (label && strcmp(label, "RESUME/START") == 0) ? 0.65f : 0.90f;
}

float vita_hint_item_end_x(float x, VitaButtonGlyph glyph, const char *label)
{
    float offset_x = vita_hint_offset_x(glyph);

    if (!label || label[0] == '\0')
        return x + offset_x;
    return x + offset_x + (float)vita_get_text_width(vita_hint_label_scale(label), label);
}

void vita_draw_hint_item(float x, float y, VitaButtonGlyph glyph, const char *label)
{
    vita_draw_button_glyph(x, y, glyph);
    float offset_x = vita_hint_offset_x(glyph);
    if (label && label[0] != '\0') {
        vita_draw_text(x + offset_x, y + 4.0f, RGBA8(220, 230, 245, 255), vita_hint_label_scale(label), label);
    }
}

void vita_draw_badge(float x, float y, const char *label, unsigned int bg_col, unsigned int text_col)
{
    if (!label) return;
    int text_w = vita_get_text_width(0.80f, label);
    float badge_w = (float)text_w + 14.0f;
    float badge_h = 22.0f;

    vita_draw_rounded_rect(x, y, badge_w, badge_h, 4.0f, bg_col);
    vita_draw_text_centered(x + (badge_w * 0.5f), y + 4.0f, text_col, 0.80f, label);
}

void vita_draw_led(float x, float y, const char *label, bool state, unsigned int led_col)
{
    unsigned int active_col = state ? led_col : RGBA8(50, 50, 50, 255);
    SDL_Rect led_r = { (Sint16)x, (Sint16)(y + 3.0f), 10, 10 };
    SDL_FillRect(prSDLScreen, &led_r, to_sdl_color(active_col));

    if (label) {
        vita_draw_text(x + 16.0f, y + 1.0f, state ? VITA_COLOR_TEXT_WHITE : VITA_COLOR_TEXT_MUTED, 0.85f, label);
    }
}

void vita_draw_header(const char *title, VitaGuiTab current_tab, const VitaSystemInfo *sysinfo)
{
    SDL_Rect hdr_r = { 0, 0, VITA_SCREEN_W, 48 };
    SDL_FillRect(prSDLScreen, &hdr_r, to_sdl_color(VITA_COLOR_HEADER));
    vita_draw_rounded_rect_outline(0, 0, VITA_SCREEN_W, 48, 0.0f, 1.0f, VITA_COLOR_CARD_BORDER);

    s_boing_angle += 0.03f;
    vita_draw_boing_ball_icon(24.0f, 24.0f, 14.0f, s_boing_angle);

    const float title_x = 46.0f;
    const float title_scale = 1.10f;
    vita_draw_text(title_x, 15.0f, VITA_COLOR_TEXT_WHITE, title_scale, "UAE4ALL2");
    float hd_x = title_x + (float)vita_get_text_width(title_scale, "UAE4ALL2") + 10.0f;
    vita_draw_badge(hd_x, 13.0f, "HD VITA", VITA_COLOR_AMIGA_RED, VITA_COLOR_TEXT_WHITE);

    const char *model_str;
    int chipset_type = mainMenu_chipset & 0xff;
    if (kickstart == 6 || (changed_prefs.cpu_level == M68020 && chipset_type == 2 && mainMenu_fastMemory == 0 && (current_cd_image[0] != '\0' || cdrom_is_inserted)))
        model_str = "Amiga CD32";
    else if (kickstart == 15 || kickstart == 16)
        model_str = "Amiga 4000 (AGA)";
    else if (kickstart == 3 || kickstart == 13 || kickstart == 14 || changed_prefs.cpu_level == M68020 || chipset_type == 2)
        model_str = "Amiga 1200 (AGA)";
    else if (kickstart == 11 || kickstart == 12)
        model_str = "Amiga 600 (ECS)";
    else if (kickstart == 2 || kickstart == 10 || chipset_type == 1)
        model_str = "Amiga 500+ (ECS)";
    else if (kickstart == 17)
        model_str = "Amiga CDTV";
    else if (kickstart == 4)
        model_str = "Custom ROM";
    else if (kickstart == 5)
        model_str = "AROS 68k";
    else
        model_str = "Amiga 500 (OCS)";
    int hd_width = vita_get_text_width(0.80f, "HD VITA") + 14;
    float model_x = hd_x + (float)hd_width + 14.0f;
    vita_draw_badge(model_x, 13.0f, model_str, RGBA8(30, 41, 59, 255), VITA_COLOR_TEXT_MUTED);

    if (vita_updater_has_update()) {
        int m_width = vita_get_text_width(0.80f, model_str) + 14;
        float upd_x = model_x + (float)m_width + 10.0f;
        char upd_lbl[32];
        snprintf(upd_lbl, sizeof(upd_lbl), "NEW v%s", vita_updater_latest_version());
        vita_draw_badge(upd_x, 13.0f, upd_lbl, VITA_COLOR_SUCCESS, VITA_COLOR_BG);
    }

    if (sysinfo) {
        char bat_str[32];
        snprintf(bat_str, sizeof(bat_str), "%d%%", sysinfo->battery_percent);
        unsigned int bat_col = sysinfo->battery_percent < 20 ? VITA_COLOR_DANGER : (sysinfo->is_charging ? VITA_COLOR_SUCCESS : VITA_COLOR_TEXT_MUTED);

        vita_draw_text_right(VITA_SCREEN_W - 130.0f, 15.0f, bat_col, 0.90f, bat_str);
        vita_draw_text_right(VITA_SCREEN_W - 16.0f, 15.0f, VITA_COLOR_TEXT_WHITE, 0.95f, sysinfo->time_str);
    }
}

void vita_draw_tab_bar(VitaGuiTab current_tab, float y)
{
    int vis_count = 0;
    const VitaGuiTab *vis_tabs = vita_get_visible_tabs(&vis_count);
    float tab_w = (float)VITA_SCREEN_W / (float)vis_count;
    SDL_Rect bar_r = { 0, (Sint16)y, VITA_SCREEN_W, 36 };
    SDL_FillRect(prSDLScreen, &bar_r, to_sdl_color(RGBA8(18, 22, 32, 255)));

    for (int i = 0; i < vis_count; i++) {
        VitaGuiTab tab = vis_tabs[i];
        const char *label = vita_visible_tab_label(tab, i);
        float tx = (float)i * tab_w;
        bool active = (tab == current_tab);

        float tab_scale = active ? 0.90f : 0.85f;
        while (tab_scale > 0.60f && vita_get_text_width(tab_scale, label) > (int)(tab_w - 10.0f))
            tab_scale -= 0.02f;

        if (active) {
            vita_draw_rounded_rect(tx + 4.0f, y + 4.0f, tab_w - 8.0f, 28.0f, 5.0f, VITA_COLOR_AMIGA_RED);
            vita_draw_text_centered(tx + (tab_w * 0.5f), y + 7.0f, VITA_COLOR_TEXT_WHITE, tab_scale, label);
        } else {
            vita_draw_text_centered(tx + (tab_w * 0.5f), y + 7.0f, VITA_COLOR_TEXT_MUTED, tab_scale, label);
        }
    }
}

void vita_draw_footer(const char *left_hint, const char *right_hint)
{
    SDL_Rect ftr_r = { 0, VITA_SCREEN_H - 42, VITA_SCREEN_W, 42 };
    SDL_FillRect(prSDLScreen, &ftr_r, to_sdl_color(VITA_COLOR_FOOTER));
    vita_draw_rounded_rect_outline(0, VITA_SCREEN_H - 42, VITA_SCREEN_W, 42, 0.0f, 1.0f, VITA_COLOR_CARD_BORDER);

    float btn_y = VITA_SCREEN_H - 32.0f;

    if (s_active_tab == VITA_TAB_WHDLOAD) {
        vita_draw_hint_item(20.0f, btn_y, VITA_BTN_CROSS, "LAUNCH");
        vita_draw_hint_item(175.0f, btn_y, VITA_BTN_SQUARE, "INSTALL LHA");
        vita_draw_hint_item(360.0f, btn_y, VITA_BTN_TRIANGLE, "REBOOT");
    } else {
        vita_draw_hint_item(20.0f, btn_y, VITA_BTN_CROSS,
            (s_active_tab == VITA_TAB_LIBRARY) ? "LAUNCH" : "SELECT");

        if (s_active_tab == VITA_TAB_FLOPPY) {
            vita_draw_hint_item(145.0f, btn_y, VITA_BTN_TRIANGLE, "EJECT");
            vita_draw_hint_item(275.0f, btn_y, VITA_BTN_SQUARE, "REBOOT");
        } else if (s_active_tab == VITA_TAB_HARD_DISK) {
            vita_draw_hint_item(145.0f, btn_y, VITA_BTN_TRIANGLE, "EJECT");
            vita_draw_hint_item(275.0f, btn_y, VITA_BTN_SQUARE, "MANAGER");
        } else if (s_active_tab == VITA_TAB_CD32) {
            vita_draw_hint_item(145.0f, btn_y, VITA_BTN_TRIANGLE, "EJECT");
            vita_draw_hint_item(275.0f, btn_y, VITA_BTN_SQUARE, "PRESET");
        } else if (s_active_tab == VITA_TAB_SAVESTATES) {
            vita_draw_hint_item(145.0f, btn_y, VITA_BTN_SQUARE, "LOAD");
        } else if (s_active_tab == VITA_TAB_LIBRARY) {
            float lib_hint_x = 135.0f;

            vita_draw_hint_item(lib_hint_x, btn_y, VITA_BTN_CIRCLE, "SEARCH");
            lib_hint_x = vita_hint_item_end_x(lib_hint_x, VITA_BTN_CIRCLE, "SEARCH") + 16.0f;
            vita_draw_hint_item(lib_hint_x, btn_y, VITA_BTN_SQUARE, "RESCAN");
            lib_hint_x = vita_hint_item_end_x(lib_hint_x, VITA_BTN_SQUARE, "RESCAN") + 16.0f;
            vita_draw_hint_item(lib_hint_x, btn_y, VITA_BTN_SELECT, "FILTER");
            lib_hint_x = vita_hint_item_end_x(lib_hint_x, VITA_BTN_SELECT, "FILTER") + 16.0f;
            vita_draw_hint_item(lib_hint_x, btn_y, VITA_BTN_TRIANGLE, "FAV");
        }
    }

    vita_draw_hint_item(610.0f, btn_y, VITA_BTN_L,     "");
    vita_draw_hint_item(660.0f, btn_y, VITA_BTN_R,     "TAB");
    const char *start_label = emulating ? "RESUME" : "START";
    float start_x = emulating ? 780.0f : 790.0f;
    vita_draw_hint_item(start_x, btn_y, VITA_BTN_START, start_label);
}

void vita_draw_button_item_custom(float x, float y, float w, float h, const char *title, const char *subtitle, const char *badge, unsigned int badge_col, bool focused, bool active)
{
    vita_draw_card(x, y, w, h, focused, active);

    char title_buf[128];
    float max_title_w = badge ? (w - 180.0f) : (w - 40.0f);
    vita_truncate_text(title, max_title_w, 0.95f, title_buf, sizeof(title_buf));

    bool has_sub = (subtitle != NULL && subtitle[0] != '\0');
    float text_y = has_sub ? (y + (h * 0.5f) - 13.0f) : (y + (h - 14.0f) * 0.5f);
    unsigned int title_col = focused ? VITA_COLOR_TEXT_WHITE : RGBA8(220, 230, 245, 255);
    vita_draw_text(x + 16.0f, text_y, title_col, 0.95f, title_buf);

    if (has_sub) {
        char sub_buf[256];
        float sub_max_w = badge ? (w - 40.0f - 140.0f) : (w - 40.0f);
        vita_truncate_text(subtitle, sub_max_w, 0.72f, sub_buf, sizeof(sub_buf));
        float sub_y = y + (h * 0.5f) + 5.0f;
        vita_draw_text(x + 16.0f, sub_y, VITA_COLOR_TEXT_MUTED, 0.72f, sub_buf);
    }

    if (badge) {
        int bw = vita_get_text_width(0.80f, badge) + 14;
        float badge_y = y + (h - 22.0f) * 0.5f;
        vita_draw_badge(x + w - (float)bw - 16.0f, badge_y, badge, badge_col, VITA_COLOR_TEXT_WHITE);
    }
}

void vita_draw_button_item(float x, float y, float w, float h, const char *title, const char *subtitle, const char *badge, bool focused, bool active)
{
    unsigned int badge_col = focused ? VITA_COLOR_AMIGA_BLUE : RGBA8(40, 52, 75, 255);
    vita_draw_button_item_custom(x, y, w, h, title, subtitle, badge, badge_col, focused, active);
}

int vita_list_visible_rows(float start_y, float item_h, float gap)
{
    float available = VITA_LIST_BOTTOM_Y - start_y;
    if (available < item_h)
        return 1;
    int rows = (int)((available + gap) / (item_h + gap));
    if (rows < 1)
        rows = 1;
    while (rows > 1) {
        float used = (float)rows * item_h + (float)(rows - 1) * gap;
        if (start_y + used <= VITA_LIST_BOTTOM_Y)
            break;
        rows--;
    }
    return rows;
}

void vita_draw_list_page_indicator(int selected_item, int total_items, int visible_items)
{
    if (total_items <= visible_items)
        return;
    char page_buf[24];
    snprintf(page_buf, sizeof(page_buf), "%d / %d", selected_item + 1, total_items);
    vita_draw_text_right(VITA_SCREEN_W - 20.0f, VITA_LIST_BOTTOM_Y - 18.0f, VITA_COLOR_TEXT_MUTED, 0.80f, page_buf);
}

void vita_draw_selector_item(float x, float y, float w, float h, const char *title, const char *current_value, bool focused)
{
    vita_draw_card(x, y, w, h, focused, false);
    float text_y = y + (h - 14.0f) * 0.5f;

    char title_buf[128];
    vita_truncate_text(title, w * 0.50f, 0.95f, title_buf, sizeof(title_buf));
    int title_w = vita_get_text_width(0.95f, title_buf);
    vita_draw_text(x + 16.0f, text_y, focused ? VITA_COLOR_TEXT_WHITE : RGBA8(220, 230, 245, 255), 0.95f, title_buf);

    char value_buf[128];
    char val_str[128];
    const char *value = current_value ? current_value : "None";
    float max_val_w = w - (float)title_w - (focused ? 80.0f : 50.0f);
    if (max_val_w < 120.0f) max_val_w = 120.0f;
    vita_truncate_text(value, max_val_w, focused ? 0.95f : 0.90f, value_buf, sizeof(value_buf));

    if (focused) {
        snprintf(val_str, sizeof(val_str), "<  %s  >", value_buf);
        vita_draw_text_right(x + w - 16.0f, text_y, VITA_COLOR_FOCUS_BORDER, 0.95f, val_str);
    } else {
        snprintf(val_str, sizeof(val_str), "%s", value_buf);
        vita_draw_text_right(x + w - 16.0f, text_y, VITA_COLOR_TEXT_MUTED, 0.90f, val_str);
    }
}

void vita_draw_switch_item(float x, float y, float w, float h, const char *title, bool enabled, bool focused)
{
    vita_draw_card(x, y, w, h, focused, false);
    float text_y = y + (h - 14.0f) * 0.5f;
    vita_draw_text(x + 16.0f, text_y, focused ? VITA_COLOR_TEXT_WHITE : RGBA8(220, 230, 245, 255), 0.95f, title);

    float sw_w = 48.0f;
    float sw_h = 24.0f;
    float sw_x = x + w - sw_w - 18.0f;
    float sw_y = y + (h - sw_h) * 0.5f;

    unsigned int track_col = enabled ? VITA_COLOR_SUCCESS : RGBA8(45, 55, 75, 255);
    vita_draw_rounded_rect(sw_x, sw_y, sw_w, sw_h, 6.0f, track_col);

    float knob_x = enabled ? (sw_x + sw_w - 20.0f) : (sw_x + 4.0f);
    SDL_Rect knob = { (Sint16)knob_x, (Sint16)(sw_y + 4.0f), 16, 16 };
    SDL_FillRect(prSDLScreen, &knob, to_sdl_color(VITA_COLOR_TEXT_WHITE));
}

void vita_draw_slider_item(float x, float y, float w, float h, const char *title, int val, int min, int max, const char *suffix, bool focused)
{
    vita_draw_card(x, y, w, h, focused, false);

    char label_buf[128];
    snprintf(label_buf, sizeof(label_buf), "%s: %d%s", title, val, suffix ? suffix : "");
    vita_draw_text(x + 16.0f, y + 8.0f, focused ? VITA_COLOR_TEXT_WHITE : RGBA8(220, 230, 245, 255), 0.90f, label_buf);

    float bar_x = x + 16.0f;
    float bar_y = y + 28.0f;
    float bar_w = w - 32.0f;
    float bar_h = 8.0f;

    float progress = (float)(val - min) / (float)(max - min);
    if (progress < 0.0f) progress = 0.0f;
    if (progress > 1.0f) progress = 1.0f;

    vita_draw_rounded_rect(bar_x, bar_y, bar_w, bar_h, 4.0f, RGBA8(40, 50, 70, 255));
    unsigned int fill_col = focused ? VITA_COLOR_AMIGA_RED : VITA_COLOR_AMIGA_BLUE;
    vita_draw_rounded_rect(bar_x, bar_y, bar_w * progress, bar_h, 4.0f, fill_col);
}

static void vita_draw_text_f(float x, float y, unsigned int color, float scale, const char *text)
{
    if (!prSDLScreen || !text || text[0] == '\0') return;

    if (ttf_ensure_loaded()) {
        vita_draw_text_ttf((float)(int)(x + 0.5f), (float)(int)(y + 0.5f), color, scale, text);
        return;
    }

    Uint32 sdl_col = to_sdl_color(color);
    float factor = scale * 2.0f;
    int dot_w = (int)ceilf(factor);
    int dot_h = dot_w;
    if (dot_w < 2) dot_w = 2;
    if (dot_h < 2) dot_h = 2;

    float cur_x = x;
    for (int idx = 0; text[idx] != '\0'; idx++) {
        unsigned char c = (unsigned char)text[idx];
        if (c == '\n') {
            cur_x = x;
            y += 10.0f * factor + 4.0f;
            continue;
        }
        if (c >= 32 && c <= 126) {
            const unsigned char *glyph = s_font_8x8[c - 32];
            int char_w = s_char_widths[c - 32];
            for (int r = 0; r < 8; r++) {
                unsigned char row = glyph[r];
                if (!row) continue;
                int row_y = (int)(y + (float)r * factor);
                for (int col = 0; col < 8; col++) {
                    if (row & (0x80 >> col)) {
                        SDL_Rect p = {
                            (Sint16)(int)(cur_x + (float)col * factor),
                            (Sint16)row_y,
                            (Uint16)dot_w,
                            (Uint16)dot_h
                        };
                        SDL_FillRect(prSDLScreen, &p, sdl_col);
                    }
                }
            }
            cur_x += ceilf((float)(char_w + 1) * factor);
        } else {
            cur_x += ceilf(7.0f * factor);
        }
    }
}

static SDL_Surface *s_boing3d_surf = NULL;

static void vita_draw_boing_ball_3d(float cx, float cy, float radius, float rot_x, float rot_y)
{
    if (!prSDLScreen || radius < 2.0f) return;

    int size = (int)(radius * 2.0f) + 4;
    if (!s_boing3d_surf || s_boing3d_surf->w != size || s_boing3d_surf->h != size) {
        if (s_boing3d_surf)
            SDL_FreeSurface(s_boing3d_surf);
        s_boing3d_surf = SDL_CreateRGBSurface(0, size, size, 32,
            0x00FF0000, 0x0000FF00, 0x000000FF, 0);
        if (s_boing3d_surf)
            SDL_SetColorKey(s_boing3d_surf, SDL_SRCCOLORKEY, 0x00000000);
    }
    if (!s_boing3d_surf)
        return;

    SDL_Surface *surf = s_boing3d_surf;
    SDL_LockSurface(surf);
    int pitch = surf->pitch / 4;
    Uint32 *pix = (Uint32 *)surf->pixels;

    float r = radius;
    float r2 = r * r;
    float center = (float)size * 0.5f;
    float cosx = cosf(rot_x), sinx = sinf(rot_x);
    float cosy = cosf(rot_y), siny = sinf(rot_y);

    for (int row = 0; row < size; row++) {
        for (int col = 0; col < size; col++) {
            float nx = ((float)col - center) / r;
            float ny = ((float)row - center) / r;
            float nz2 = 1.0f - nx * nx - ny * ny;
            if (nz2 < 0.0f) {
                pix[row * pitch + col] = 0x00000000;
                continue;
            }
            float nz = sqrtf(nz2);

            float x1 = nx * cosy + nz * siny;
            float z1 = -nx * siny + nz * cosy;
            float y1 = ny;
            float y2 = y1 * cosx - z1 * sinx;
            float z2 = y1 * sinx + z1 * cosx;
            float x2 = x1;

            float u = atan2f(z2, x2) / 6.2831853f + 0.5f;
            float v = asinf(y2) / 3.14159265f + 0.5f;
            int cu = (int)(u * 4.0f) & 1;
            int cv = (int)(v * 4.0f) & 1;
            bool is_red = ((cu + cv) & 1) != 0;

            float shade = nx * -0.35f + ny * -0.45f + nz * 0.82f;
            if (shade < 0.15f) shade = 0.15f;
            if (shade > 1.0f) shade = 1.0f;

            if (is_red)
                pix[row * pitch + col] = ((Uint32)(229 * shade) << 16) |
                                         ((Uint32)(37 * shade) << 8) |
                                         (Uint32)(33 * shade);
            else
                pix[row * pitch + col] = ((Uint32)(238 * shade) << 16) |
                                         ((Uint32)(238 * shade) << 8) |
                                         (Uint32)(240 * shade);
        }
    }

    SDL_UnlockSurface(surf);

    SDL_Rect dst = {
        (Sint16)(int)(cx - center),
        (Sint16)(int)(cy - center),
        (Uint16)size,
        (Uint16)size
    };
    SDL_BlitSurface(surf, NULL, prSDLScreen, &dst);
}

typedef enum {
    CR_EMPTY = 0,
    CR_TITLE,  
    CR_SUBTITLE,
    CR_TEXT,   
    CR_DIM,    
    CR_LINK,   
    CR_SECTION,
    CR_RED     
} CreditStyle;

typedef struct {
    const char *text;
    CreditStyle style;
} CreditLine;

void vita_show_about_box(void)
{
    static const CreditLine credits[] = {
        { "UAE4ALL2 HD Vita", CR_TITLE },
        { "Version 1.19 - Amiga Emulator for PS Vita", CR_SUBTITLE },
        { "", CR_EMPTY },
        { "A high-definition port of the classic UAE4ALL Amiga emulator,", CR_TEXT },
        { "now with WHDLoad, HDF, IPF and CD32 support on the Vita.", CR_TEXT },
        { "github.com/theheroGAC/UAE4ALL2-HD-VITA", CR_LINK },
        { "", CR_EMPTY },
        { "=====  WHDLoad Support  =====", CR_SECTION },
        { "WHDLoad by Bert Jahn (Wepl)", CR_TEXT },
        { "The legendary hard-disk loader system for Amiga games.", CR_DIM },
        { "Official website: www.whdload.de", CR_LINK },
        { "Game packages & patches: aminet.net", CR_LINK },
        { "Thanks to the WHDLoad team and every slave author.", CR_DIM },
        { "", CR_EMPTY },
        { "=====  Hardware Tribute  =====", CR_SECTION },
        { "In memory of the engineers who made the Amiga possible:", CR_TEXT },
        { "Jay Miner - father of the Amiga chipset", CR_RED },
        { "Dave Needle - Amiga chipset co-designer", CR_RED },
        { "RJ Mical - system software & creator of the Boing Ball demo", CR_RED },
        { "And to every Amiga user, past and present.", CR_DIM },
        { "", CR_EMPTY },
        { "=====  Original Authors & Credits  =====", CR_SECTION },
        { "This project is a derivative work of UAE4All and would not", CR_DIM },
        { "exist without the original authors and contributors:", CR_DIM },
        { "Chui, john4p, TomB, notaz, Bernd Schneider, Toni Wilen,", CR_TEXT },
        { "Pickle, smoku, AnotherGuest, Anonymous engineer, finkel,", CR_TEXT },
        { "Lubomyr, pelya", CR_TEXT },
        { "", CR_EMPTY },
        { "Cpasjuste - original Vita port, SDL-Vita, shader support", CR_TEXT },
        { "rsn8887 - Vita/Switch work and UAE4ALL2 improvements", CR_TEXT },
        { "github.com/rsn8887/uae4all2", CR_LINK },
        { "ScHlAuChi - testing, ideas, virtual keyboard", CR_TEXT },
        { "wronghands - menu font, keyboard styles and design", CR_TEXT },
        { "Menu font: Fira Sans (Mozilla/Telefonica, SIL OFL 1.1)", CR_DIM },
        { "CrashMidnick - French virtual keyboard", CR_TEXT },
        { "Xerpi & frangarCJ - Vita2D and shader library", CR_TEXT },
        { "The VitaSDK Team and all beta testers", CR_TEXT },
        { "", CR_EMPTY },
        { "=====  Display & CRT Shaders  =====", CR_SECTION },
        { "Timothy Lottes - CRT Lottes scanlines & shadow mask design", CR_TEXT },
        { "Hyllian (Sergio Moreira) - CRT Hyllian shader design", CR_TEXT },
        { "Andrea Mazzoleni - Scale2x (AdvanceMAME) algorithm", CR_TEXT },
        { "Gigaherz & libretro - LCD3x, Aperture Grille & CRT presets", CR_TEXT },
        { "rsn8887 & Cpasjuste - Sharp Bilinear & Vita shader integration", CR_TEXT },
        { "", CR_EMPTY },
        { "Thank you for playing!", CR_RED },
    };
    const int total_lines = (int)(sizeof(credits) / sizeof(credits[0]));
    const float line_h = 27.0f;
    const float content_h = (float)total_lines * line_h;

    float scroll = 0.0f;
    float speed = 1.0f;
    int paused = 0;
    int frame_count = 0;
    int hold_counter = 0;
    float rot_x = 0.0f, rot_y = 0.0f;

    VitaInputState input;
    memset(&input, 0, sizeof(input));
    vita_gui_init();

    while (1) {
        vita_gui_update_input(&input);
        frame_count++;

        if (frame_count > 6 && (input.pressed & (SCE_CTRL_CIRCLE | SCE_CTRL_CROSS | SCE_CTRL_START)))
            break;

        if (input.pressed & SCE_CTRL_SQUARE)
            paused = !paused;

        bool up_held = (input.held & SCE_CTRL_UP) != 0;
        bool down_held = (input.held & SCE_CTRL_DOWN) != 0;
        if (input.pressed & SCE_CTRL_UP)
            speed -= 0.5f;
        if (input.pressed & SCE_CTRL_DOWN)
            speed += 0.5f;
        if (up_held || down_held) {
            hold_counter++;
            if ((hold_counter & 3) == 0) {
                if (up_held) speed -= 0.25f;
                if (down_held) speed += 0.25f;
            }
        } else {
            hold_counter = 0;
            if (speed < 1.0f) speed += 0.25f;
            else if (speed > 1.0f) speed -= 0.25f;
        }
        if (speed < -5.0f) speed = -5.0f;
        if (speed > 8.0f) speed = 8.0f;

        if (!paused && speed != 0.0f) {
            scroll += speed;
            if (scroll >= content_h) scroll -= content_h;
            if (scroll < 0.0f) scroll += content_h;
        }

        SDL_FillRect(prSDLScreen, NULL, to_sdl_color(VITA_COLOR_OVERLAY_BG));
        float dx = 24.0f;
        float dy = 14.0f;
        float dw = VITA_SCREEN_W - 48.0f;
        float dh = VITA_SCREEN_H - 28.0f;
        vita_draw_card_custom(dx, dy, dw, dh, VITA_COLOR_HEADER, VITA_COLOR_FOCUS_BORDER);

        rot_x += 0.045f;
        rot_y += 0.065f;
        vita_draw_boing_ball_3d(dx + 46.0f, dy + 40.0f, 24.0f, rot_x, rot_y);
        vita_draw_text(dx + 92.0f, dy + 20.0f, VITA_COLOR_AMIGA_RED, 1.15f, "UAE4ALL2 HD Vita v1.19");
        vita_draw_text(dx + 92.0f, dy + 44.0f, VITA_COLOR_AMIGA_ORANGE, 0.85f, "About & Credits - WHDLoad Edition");

        vita_draw_rounded_rect_outline(dx + 16.0f, dy + 76.0f, dw - 32.0f, 1.0f, 0.0f, 1.0f, VITA_COLOR_CARD_BORDER);

        float area_top = dy + 90.0f;
        float area_bottom = dy + dh - 44.0f;
        for (int i = 0; i < total_lines; i++) {
            float y = area_top + (float)i * line_h - scroll;
            if (y < area_top - line_h || y > area_bottom)
                continue;

            const CreditLine *line = &credits[i];
            if (line->style == CR_EMPTY)
                continue;

            float scale;
            unsigned int color;
            switch (line->style) {
                case CR_TITLE:    scale = 1.00f; color = VITA_COLOR_AMIGA_RED; break;
                case CR_SUBTITLE: scale = 0.80f; color = VITA_COLOR_AMIGA_ORANGE; break;
                case CR_SECTION:  scale = 0.85f; color = VITA_COLOR_AMIGA_ORANGE; break;
                case CR_LINK:     scale = 0.75f; color = VITA_COLOR_AMIGA_BLUE; break;
                case CR_DIM:      scale = 0.75f; color = VITA_COLOR_TEXT_MUTED; break;
                case CR_RED:      scale = 0.78f; color = VITA_COLOR_AMIGA_RED; break;
                default:          scale = 0.78f; color = VITA_COLOR_TEXT_WHITE; break;
            }

            float cx = VITA_SCREEN_W * 0.5f;
            float x = cx - (float)vita_get_text_width(scale, line->text) * 0.5f;
            vita_draw_text_f(x, y, color, scale, line->text);
        }

        char footer[96];
        if (paused)
            snprintf(footer, sizeof(footer), "[] RESUME   %d%%   O/X/START CLOSE", (int)(speed * 100.0f));
        else
            snprintf(footer, sizeof(footer), "UP REWIND  DOWN ACCELERATE  [] PAUSE  O/X/START CLOSE");
        vita_draw_text_centered(VITA_SCREEN_W * 0.5f, VITA_SCREEN_H - 32.0f,
            paused ? VITA_COLOR_AMIGA_ORANGE : VITA_COLOR_TEXT_MUTED, 0.72f, footer);

        SDL_Flip(prSDLScreen);
        SDL_Delay(16);
    }
}

void vita_show_message_box(const char *title, const char *message, const char *btn_label)
{
    vita_gui_init();
    VitaInputState input;
    memset(&input, 0, sizeof(input));
    int frame_count = 0;

    while (1) {
        vita_gui_update_input(&input);
        frame_count++;

        if (frame_count > 6 && (input.pressed & (SCE_CTRL_CROSS | SCE_CTRL_CIRCLE | SCE_CTRL_START))) {
            break;
        }

        SDL_FillRect(prSDLScreen, NULL, to_sdl_color(VITA_COLOR_OVERLAY_BG));

        float dw = 640.0f, dh = 270.0f;
        float dx = (VITA_SCREEN_W - dw) * 0.5f;
        float dy = (VITA_SCREEN_H - dh) * 0.5f;
        vita_draw_card_custom(dx, dy, dw, dh, VITA_COLOR_HEADER, VITA_COLOR_FOCUS_BORDER);

        vita_draw_text_centered(dx + (dw * 0.5f), dy + 22.0f, VITA_COLOR_AMIGA_RED, 1.10f, title ? title : "Message");
        vita_draw_text_wrapped(dx + 30.0f, dy + 70.0f, dw - 60.0f, VITA_COLOR_TEXT_WHITE, 0.90f, message ? message : "");

        float bw = 180.0f, bh = 38.0f;
        float bx = dx + (dw - bw) * 0.5f;
        float by = dy + dh - 54.0f;
        vita_draw_rounded_rect(bx, by, bw, bh, 6.0f, VITA_COLOR_AMIGA_RED);

        char clean_label[64];
        const char *source_label = btn_label ? btn_label : "OK";
        strncpy(clean_label, source_label, sizeof(clean_label) - 1);
        clean_label[sizeof(clean_label) - 1] = '\0';
        char *paren = strchr(clean_label, '(');
        if (paren) *paren = '\0';
        size_t label_len = strlen(clean_label);
        while (label_len > 0 && clean_label[label_len - 1] == ' ')
            clean_label[--label_len] = '\0';
        vita_draw_button_glyph(bx + 28.0f, by + 8.0f, VITA_BTN_CROSS);
        vita_draw_text(bx + 62.0f, by + 11.0f, VITA_COLOR_TEXT_WHITE, 0.95f, clean_label);

        SDL_Flip(prSDLScreen);
        SDL_Delay(20);
    }
}

static SDL_Surface *build_rom_chip_surface(void)
{
    if (s_rom_chip_surf)
        return s_rom_chip_surf;

    const int w = 68;
    const int h = 68;
    SDL_Surface *surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 32,
        0x000000FF, 0x0000FF00, 0x00FF0000, 0xFF000000);
    if (!surf)
        return NULL;
    SDL_SetAlpha(surf, SDL_SRCALPHA, 255);

    Uint32 *pixels = (Uint32 *)surf->pixels;
    int pitch_px = surf->pitch / 4;

    for (int py = 0; py < h; py++) {
        for (int px = 0; px < w; px++) {
            float x = (float)px + 0.5f;
            float y = (float)py + 0.5f;
            float r = 0.0f, g = 0.0f, b = 0.0f, a = 0.0f;

            float d_shadow = sd_round_box(x - 1.5f, y - 2.5f, 32.0f, 34.0f, 17.0f, 24.0f, 4.0f);
            float sh_a = (1.0f - glyph_smoothstep(-2.0f, 5.0f, d_shadow)) * 0.55f;
            mix_rgba(&r, &g, &b, &a, 4.0f, 6.0f, 14.0f, sh_a);

            for (int p = 0; p < 7; p++) {
                float py_pin = 15.0f + (float)p * 6.3f;
                float d_lpin = sd_round_box(x, y, 10.0f, py_pin, 4.2f, 1.5f, 0.7f);
                float d_rpin = sd_round_box(x, y, 54.0f, py_pin, 4.2f, 1.5f, 0.7f);
                float d_pin = d_lpin < d_rpin ? d_lpin : d_rpin;
                float pin_a = 1.0f - glyph_smoothstep(-0.6f, 0.6f, d_pin);
                if (pin_a > 0.0f) {
                    float sheen = 1.0f - glyph_clamp01(fabsf(y - py_pin + 0.4f) / 1.5f);
                    float pr = 145.0f + 85.0f * sheen;
                    float pg = 158.0f + 82.0f * sheen;
                    float pb = 182.0f + 70.0f * sheen;
                    mix_rgba(&r, &g, &b, &a, pr, pg, pb, pin_a);
                }
            }

            float d_body = sd_round_box(x, y, 32.0f, 34.0f, 16.5f, 23.5f, 3.5f);
            float body_a = 1.0f - glyph_smoothstep(-0.7f, 0.7f, d_body);
            if (body_a > 0.0f) {
                float grad = glyph_clamp01((y - 10.0f) / 48.0f);
                float cr = 46.0f - 22.0f * grad;
                float cg = 54.0f - 24.0f * grad;
                float cb = 74.0f - 30.0f * grad;
                mix_rgba(&r, &g, &b, &a, cr, cg, cb, body_a);

                float d_inner = sd_round_box(x, y, 32.0f, 34.0f, 13.5f, 20.0f, 2.2f);
                float inner_a = (1.0f - glyph_smoothstep(-0.6f, 0.6f, d_inner)) * body_a;
                mix_rgba(&r, &g, &b, &a, 24.0f, 29.0f, 42.0f, inner_a * 0.75f);

                float d_stripe = sd_round_box(x, y, 32.0f, 22.5f, 11.5f, 2.3f, 1.0f);
                float stripe_a = (1.0f - glyph_smoothstep(-0.5f, 0.5f, d_stripe)) * body_a;
                mix_rgba(&r, &g, &b, &a, 230.0f, 58.0f, 70.0f, stripe_a);

                float d_bar2 = sd_round_box(x, y, 32.0f, 29.0f, 9.5f, 1.1f, 0.5f);
                float d_bar3 = sd_round_box(x, y, 29.5f, 34.0f, 7.0f, 1.1f, 0.5f);
                float d_bars = d_bar2 < d_bar3 ? d_bar2 : d_bar3;
                float bars_a = (1.0f - glyph_smoothstep(-0.5f, 0.5f, d_bars)) * body_a * 0.85f;
                mix_rgba(&r, &g, &b, &a, 195.0f, 212.0f, 236.0f, bars_a);

                float d_notch = sqrtf((x - 32.0f) * (x - 32.0f) + (y - 10.5f) * (y - 10.5f)) - 4.0f;
                float notch_a = (1.0f - glyph_smoothstep(-0.6f, 0.6f, d_notch)) * body_a;
                mix_rgba(&r, &g, &b, &a, 14.0f, 17.0f, 26.0f, notch_a);

                float d_dot = sqrtf((x - 21.0f) * (x - 21.0f) + (y - 51.0f) * (y - 51.0f)) - 1.8f;
                float dot_a = (1.0f - glyph_smoothstep(-0.5f, 0.5f, d_dot)) * body_a;
                mix_rgba(&r, &g, &b, &a, 245.0f, 178.0f, 52.0f, dot_a);

                float d_rim = fabsf(d_body + 0.6f);
                float rim_a = (1.0f - glyph_smoothstep(0.15f, 0.95f, d_rim)) * body_a * 0.85f;
                mix_rgba(&r, &g, &b, &a, 118.0f, 142.0f, 182.0f, rim_a);
            }

            float bx = 52.5f, by = 52.5f;
            float d_bshad = sqrtf((x - bx) * (x - bx) + (y - by - 1.2f) * (y - by - 1.2f)) - 12.2f;
            mix_rgba(&r, &g, &b, &a, 0.0f, 0.0f, 0.0f, (1.0f - glyph_smoothstep(-1.5f, 2.0f, d_bshad)) * 0.5f);

            float d_badge = sqrtf((x - bx) * (x - bx) + (y - by) * (y - by)) - 11.2f;
            float b_a = 1.0f - glyph_smoothstep(-0.7f, 0.7f, d_badge);
            if (b_a > 0.0f) {
                float bg_grad = glyph_clamp01((y - (by - 11.0f)) / 22.0f);
                mix_rgba(&r, &g, &b, &a, 238.0f - 45.0f * bg_grad, 58.0f - 18.0f * bg_grad, 68.0f - 18.0f * bg_grad, b_a);

                float d_bring = fabsf(d_badge + 0.8f);
                mix_rgba(&r, &g, &b, &a, 255.0f, 210.0f, 214.0f, (1.0f - glyph_smoothstep(0.2f, 0.9f, d_bring)) * b_a * 0.9f);

                float d_excl1 = sd_segment(x, y, bx, by - 5.4f, bx, by + 1.0f) - 1.45f;
                float d_excl2 = sqrtf((x - bx) * (x - bx) + (y - (by + 4.8f)) * (y - (by + 4.8f))) - 1.65f;
                float d_excl = d_excl1 < d_excl2 ? d_excl1 : d_excl2;
                mix_rgba(&r, &g, &b, &a, 255.0f, 255.0f, 255.0f, (1.0f - glyph_smoothstep(-0.55f, 0.55f, d_excl)) * b_a);
            }

            Uint8 ir = (Uint8)(r < 0.0f ? 0 : (r > 255.0f ? 255 : r + 0.5f));
            Uint8 ig = (Uint8)(g < 0.0f ? 0 : (g > 255.0f ? 255 : g + 0.5f));
            Uint8 ib = (Uint8)(b < 0.0f ? 0 : (b > 255.0f ? 255 : b + 0.5f));
            Uint8 ia = (Uint8)(a <= 0.0f ? 0 : (a >= 1.0f ? 255 : a * 255.0f + 0.5f));
            pixels[py * pitch_px + px] = SDL_MapRGBA(surf->format, ir, ig, ib, ia);
        }
    }

    s_rom_chip_surf = surf;
    return s_rom_chip_surf;
}

int vita_show_kickstart_missing_box(const char *subtitle, const char *required_hint, int highlight_model)
{
    vita_gui_init();
    VitaInputState input;
    memset(&input, 0, sizeof(input));
    sceCtrlPeekBufferPositive(0, &input.pad, 1);
    input.prev_pad = input.pad;

    int choice = 1;
    int frame_count = 0;

    typedef struct {
        const char *tag;
        const char *model;
        const char *roms;
        unsigned int accent;
    } KickstartRef;

    static const KickstartRef refs[6] = {
        { "A500", "Amiga 500 / 2000 (KS 1.3)", "kick13.rom  /  kick34005.A500", (unsigned int)RGBA8(245, 158, 11, 255) },
        { "A500+", "Amiga 500+ (KS 2.04)", "kick20.rom  /  kick37175.A500", (unsigned int)RGBA8(56, 189, 248, 255) },
        { "A600", "Amiga 600 (KS 2.05 / 3.1)", "kick37350.A600  /  kick40063.A600", (unsigned int)RGBA8(168, 85, 247, 255) },
        { "A1200", "Amiga 1200 AGA (KS 3.1)", "kick31.rom  /  kick40068.A1200", (unsigned int)RGBA8(34, 197, 94, 255) },
        { "CD32", "Amiga CD32 (BIOS + Ext)", "kick40060.CD32  +  .ext", (unsigned int)RGBA8(239, 68, 68, 255) },
        { "CUSTOM", "CDTV / Custom Kickstart", "kick34005.CDTV  /  kickcustom.rom", (unsigned int)RGBA8(99, 102, 241, 255) }
    };

    const char *sub_line = (subtitle && subtitle[0]) ? subtitle : "Compatible Amiga Kickstart BIOS file was not found.";
    const char *req_line = (required_hint && required_hint[0]) ? required_hint : "Any supported Kickstart ROM";
    SDL_Surface *chip = build_rom_chip_surface();

    float dw = 840.0f, dh = 468.0f;
    float dx = (VITA_SCREEN_W - dw) * 0.5f;
    float dy = (VITA_SCREEN_H - dh) * 0.5f;
    float by = dy + dh - 56.0f;
    float bh = 40.0f;
    float close_w = 196.0f;
    float browse_w = 256.0f;
    float gap_b = 24.0f;
    float start_bx = dx + (dw - (close_w + browse_w + gap_b)) * 0.5f;
    float br_x = start_bx + close_w + gap_b;

    while (1) {
        vita_gui_update_input(&input);
        frame_count++;

        if (frame_count > 6) {
            if (input.pressed & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT))
                choice = 1 - choice;
            if (input.pressed & SCE_CTRL_CIRCLE)
                return 0;

            bool tap_close = input.touch_tap &&
                input.touch_x >= start_bx && input.touch_x <= start_bx + close_w &&
                input.touch_y >= by && input.touch_y <= by + bh;
            bool tap_browse = input.touch_tap &&
                input.touch_x >= br_x && input.touch_x <= br_x + browse_w &&
                input.touch_y >= by && input.touch_y <= by + bh;

            if (tap_close || ((input.pressed & (SCE_CTRL_CROSS | SCE_CTRL_START)) && choice == 0))
                return 0;

            bool do_browse = tap_browse ||
                             ((input.pressed & SCE_CTRL_SQUARE) != 0) ||
                             ((input.pressed & SCE_CTRL_CROSS) != 0 && choice == 1);
            if (do_browse) {
                char rom_path[512];
                rom_path[0] = '\0';
                if (vita_gui_run_browser(rom_path, "ux0:/data/uae4all/kickstarts", 12) == 1 && rom_path[0] != '\0') {
                    if (uae4all_init_rom(rom_path) != -1) {
                        strncpy(romfile, rom_path, sizeof(romfile) - 1);
                        romfile[sizeof(romfile) - 1] = '\0';
                        strncpy(custom_kickrom, rom_path, sizeof(custom_kickrom) - 1);
                        custom_kickrom[sizeof(custom_kickrom) - 1] = '\0';
                        if (highlight_model == 4 || kickstart == 6) {
                            kickstart = 6;
                            if (vita_set_kickstart(6, 1))
                                return 1;
                        } else {
                            kickstart = 4;
                            kickstart_warning = 0;
                            return 1;
                        }
                    } else {
                        vita_show_message_box("Invalid Kickstart", "Selected file could not be loaded as an Amiga Kickstart ROM.", "OK (X)");
                    }
                }
                sceCtrlPeekBufferPositive(0, &input.pad, 1);
                input.prev_pad = input.pad;
                continue;
            }
        }

        SDL_FillRect(prSDLScreen, NULL, to_sdl_color(RGBA8(7, 10, 18, 240)));

        vita_draw_rounded_rect(dx - 3.0f, dy - 3.0f, dw + 6.0f, dh + 6.0f, 12.0f, RGBA8(220, 42, 62, 55));
        vita_draw_rounded_rect(dx, dy, dw, dh, 10.0f, RGBA8(15, 20, 34, 255));
        vita_draw_rounded_rect_outline(dx, dy, dw, dh, 10.0f, 1.5f, RGBA8(68, 86, 122, 255));

        vita_draw_rounded_rect(dx + 2.0f, dy + 2.0f, dw - 4.0f, 84.0f, 8.0f, RGBA8(22, 30, 50, 255));
        vita_draw_rounded_rect(dx + 2.0f, dy + 2.0f, 6.0f, 84.0f, 3.0f, VITA_COLOR_AMIGA_RED);
        SDL_Rect hdr_div = { (Sint16)(dx + 14.0f), (Sint16)(dy + 86.0f), (Uint16)(dw - 28.0f), 1 };
        SDL_FillRect(prSDLScreen, &hdr_div, to_sdl_color(RGBA8(44, 58, 88, 255)));

        if (chip) {
            SDL_Rect dst_chip = { (Sint16)(dx + 22.0f), (Sint16)(dy + 10.0f), 0, 0 };
            SDL_BlitSurface(chip, NULL, prSDLScreen, &dst_chip);
        }

        const char *alert_badge = (highlight_model == 4) ? "CD32 BIOS REQUIRED" : "SYSTEM BIOS ALERT";
        vita_draw_badge(dx + 106.0f, dy + 16.0f, alert_badge, VITA_COLOR_AMIGA_RED, VITA_COLOR_TEXT_WHITE);
        vita_draw_text(dx + 286.0f, dy + 17.0f, VITA_COLOR_TEXT_WHITE, 1.18f, "KICKSTART ROM MISSING");
        vita_draw_text_right(dx + dw - 24.0f, dy + 20.0f, RGBA8(130, 152, 188, 255), 0.78f, "AMIGA SYSTEM ROM");

        char sub_buf[140];
        vita_truncate_text(sub_line, dw - 134.0f, 0.88f, sub_buf, sizeof(sub_buf));
        vita_draw_text(dx + 106.0f, dy + 50.0f, RGBA8(210, 224, 245, 255), 0.88f, sub_buf);

        float px = dx + 22.0f;
        float py = dy + 98.0f;
        float pw = dw - 44.0f;
        float ph = 46.0f;
        vita_draw_rounded_rect(px, py, pw, ph, 7.0f, RGBA8(19, 27, 44, 255));
        vita_draw_rounded_rect_outline(px, py, pw, ph, 7.0f, 1.0f, RGBA8(48, 68, 108, 255));
        vita_draw_rounded_rect(px, py + 4.0f, 4.0f, ph - 8.0f, 2.0f, VITA_COLOR_AMIGA_BLUE);
        vita_draw_badge(px + 14.0f, py + 12.0f, "COPY TO", VITA_COLOR_AMIGA_BLUE, VITA_COLOR_TEXT_WHITE);
        vita_draw_text(px + 94.0f, py + 14.0f, VITA_COLOR_AMIGA_ORANGE, 0.88f, "ux0:/data/uae4all/kickstarts/");

        char req_buf[64];
        vita_truncate_text(req_line, 290.0f, 0.80f, req_buf, sizeof(req_buf));
        vita_draw_badge(px + pw - (float)vita_get_text_width(0.80f, req_buf) - 28.0f, py + 12.0f,
            req_buf, RGBA8(38, 52, 82, 255), RGBA8(225, 238, 255, 255));

        vita_draw_text(px + 2.0f, dy + 154.0f, RGBA8(145, 165, 198, 255), 0.76f, "SUPPORTED KICKSTART ROM IMAGES BY MODEL:");

        float col_w = (pw - 14.0f) * 0.5f;
        float row_h = 64.0f;
        float grid_y = dy + 174.0f;

        for (int m = 0; m < 6; m++) {
            int col = m % 2;
            int row = m / 2;
            float cx = px + (float)col * (col_w + 14.0f);
            float cy = grid_y + (float)row * (row_h + 9.0f);
            bool active = (m == highlight_model);

            unsigned int cbg = active ? RGBA8(28, 42, 68, 255) : RGBA8(20, 27, 42, 255);
            unsigned int cbdr = active ? refs[m].accent : RGBA8(42, 54, 78, 255);
            vita_draw_rounded_rect(cx, cy, col_w, row_h, 7.0f, cbg);
            vita_draw_rounded_rect_outline(cx, cy, col_w, row_h, 7.0f, active ? 1.8f : 1.0f, cbdr);
            vita_draw_rounded_rect(cx + 2.0f, cy + 6.0f, 4.0f, row_h - 12.0f, 2.0f, refs[m].accent);

            vita_draw_badge(cx + 14.0f, cy + 9.0f, refs[m].tag, refs[m].accent, RGBA8(10, 14, 22, 255));
            int tag_w = vita_get_text_width(0.80f, refs[m].tag) + 18;
            vita_draw_text(cx + 18.0f + (float)tag_w, cy + 11.0f,
                active ? VITA_COLOR_TEXT_WHITE : RGBA8(224, 232, 246, 255), 0.84f, refs[m].model);
            if (active) {
                vita_draw_badge(cx + col_w - 86.0f, cy + 9.0f, "NEEDED", VITA_COLOR_AMIGA_RED, VITA_COLOR_TEXT_WHITE);
            }

            char rom_buf[96];
            vita_truncate_text(refs[m].roms, col_w - 28.0f, 0.76f, rom_buf, sizeof(rom_buf));
            vita_draw_text(cx + 14.0f, cy + 37.0f,
                active ? RGBA8(190, 226, 255, 255) : VITA_COLOR_TEXT_MUTED, 0.76f, rom_buf);
        }

        vita_draw_rounded_rect(start_bx, by, close_w, bh, 7.0f,
            choice == 0 ? VITA_COLOR_AMIGA_RED : RGBA8(26, 35, 54, 255));
        vita_draw_rounded_rect_outline(start_bx, by, close_w, bh, 7.0f, 1.2f,
            choice == 0 ? VITA_COLOR_TEXT_WHITE : RGBA8(56, 72, 102, 255));
        vita_draw_button_glyph(start_bx + 24.0f, by + 9.0f, VITA_BTN_CIRCLE);
        vita_draw_text(start_bx + 56.0f, by + 12.0f, VITA_COLOR_TEXT_WHITE, 0.90f, "Close");

        vita_draw_rounded_rect(br_x, by, browse_w, bh, 7.0f,
            choice == 1 ? VITA_COLOR_AMIGA_BLUE : RGBA8(26, 35, 54, 255));
        vita_draw_rounded_rect_outline(br_x, by, browse_w, bh, 7.0f, 1.2f,
            choice == 1 ? VITA_COLOR_TEXT_WHITE : RGBA8(56, 72, 102, 255));
        vita_draw_button_glyph(br_x + 22.0f, by + 9.0f, choice == 1 ? VITA_BTN_CROSS : VITA_BTN_SQUARE);
        vita_draw_text(br_x + 54.0f, by + 12.0f, VITA_COLOR_TEXT_WHITE, 0.90f, "Browse ROM...");

        SDL_Flip(prSDLScreen);
        SDL_Delay(16);
    }
}

int vita_show_update_popup(int manual_trigger)
{
    vita_gui_init();

    if (manual_trigger || !vita_updater_has_update()) {
        if (manual_trigger) {
            vita_gui_draw_progress("Checking for Updates", "github.com/theheroGAC/UAE4ALL2-HD-VITA", 0.35f, "v" UAE4ALL_VITA_VERSION);
            int st = vita_updater_check_now();
            if (st == VITA_UPD_NO_NET) {
                vita_show_message_box("Check for Updates", "Wi-Fi is not connected.\nConnect to a wireless network and try again.", "OK (X)");
                return 0;
            }
            if (st == VITA_UPD_UP_TO_DATE) {
                vita_show_message_box("Up to Date", "No update available.\nCurrent installed version: v" UAE4ALL_VITA_VERSION, "OK (X)");
                return 0;
            }
            if (st == VITA_UPD_ERROR) {
                char msg[320];
                snprintf(msg, sizeof(msg), "Unable to reach GitHub Releases:\n%s",
                    vita_updater_last_error()[0] ? vita_updater_last_error() : "Connection error");
                vita_show_message_box("Update Check Failed", msg, "OK (X)");
                return 0;
            }
        } else if (!vita_updater_has_update()) {
            return 0;
        }
    }

    char lines[96][112];
    int total_lines = 0;
    const char *raw = vita_updater_release_notes();
    if (!raw || !raw[0])
        raw = "New release available on github.com/theheroGAC/UAE4ALL2-HD-VITA.";

    const float max_notes_w = 724.0f;
    const char *p = raw;
    while (*p && total_lines < 96) {
        if (*p == '\r') {
            p++;
            continue;
        }
        if (*p == '\n') {
            lines[total_lines++][0] = '\0';
            p++;
            continue;
        }
        char cur_line[112] = "";
        while (*p && *p != '\n' && *p != '\r') {
            while (*p == ' ' || *p == '\t')
                p++;
            if (!*p || *p == '\n' || *p == '\r')
                break;
            char word[96];
            int wi = 0;
            while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r' && wi < 92)
                word[wi++] = *p++;
            word[wi] = '\0';

            char cand[112];
            if (cur_line[0])
                snprintf(cand, sizeof(cand), "%s %s", cur_line, word);
            else
                snprintf(cand, sizeof(cand), "%s", word);

            if (vita_get_text_width(0.80f, cand) <= (int)max_notes_w) {
                snprintf(cur_line, sizeof(cur_line), "%s", cand);
            } else {
                if (cur_line[0] && total_lines < 96)
                    snprintf(lines[total_lines++], sizeof(lines[0]), "%s", cur_line);
                snprintf(cur_line, sizeof(cur_line), "%s", word);
            }
        }
        if (cur_line[0] && total_lines < 96)
            snprintf(lines[total_lines++], sizeof(lines[0]), "%s", cur_line);
        if (*p == '\n' || *p == '\r')
            p++;
    }
    if (total_lines == 0) {
        snprintf(lines[0], sizeof(lines[0]), "New release available on GitHub.");
        total_lines = 1;
    }

    VitaInputState input;
    memset(&input, 0, sizeof(input));
    sceCtrlPeekBufferPositive(0, &input.pad, 1);
    input.prev_pad = input.pad;

    int choice = 0;
    int scroll = 0;
    const int vis_lines = 8;
    int frame_count = 0;
    float rot_x = 0.0f;
    float rot_y = 0.0f;

    float dw = 820.0f, dh = 456.0f;
    float dx = (VITA_SCREEN_W - dw) * 0.5f;
    float dy = (VITA_SCREEN_H - dh) * 0.5f;
    float by = dy + dh - 56.0f;
    float bh = 40.0f;
    float dl_w = 244.0f;
    float lat_w = 186.0f;
    float gap_b = 24.0f;
    float dl_x = dx + (dw - (dl_w + lat_w + gap_b)) * 0.5f;
    float lat_x = dl_x + dl_w + gap_b;

    const char *latest_v = vita_updater_latest_version();

    while (1) {
        vita_gui_update_input(&input);
        frame_count++;
        rot_x += 0.04f;
        rot_y += 0.06f;

        if (frame_count > 6) {
            if (input.pressed & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT))
                choice = 1 - choice;
            if ((input.pressed & SCE_CTRL_UP) && scroll > 0)
                scroll--;
            if ((input.pressed & SCE_CTRL_DOWN) && scroll + vis_lines < total_lines)
                scroll++;

            bool tap_dl = input.touch_tap &&
                input.touch_x >= dl_x && input.touch_x <= dl_x + dl_w &&
                input.touch_y >= by && input.touch_y <= by + bh;
            bool tap_later = input.touch_tap &&
                input.touch_x >= lat_x && input.touch_x <= lat_x + lat_w &&
                input.touch_y >= by && input.touch_y <= by + bh;

            if (tap_later || (input.pressed & SCE_CTRL_CIRCLE) || ((input.pressed & SCE_CTRL_CROSS) && choice == 1)) {
                vita_updater_mark_seen(latest_v);
                return 0;
            }

            if (tap_dl || ((input.pressed & SCE_CTRL_CROSS) && choice == 0)) {
                char saved_vpk[256] = "";
                char err_buf[256] = "";
                if (vita_updater_download_vpk(saved_vpk, sizeof(saved_vpk), err_buf, sizeof(err_buf))) {
                    vita_updater_mark_seen(latest_v);
                    char ok_msg[384];
                    snprintf(ok_msg, sizeof(ok_msg),
                        "Update v%s downloaded successfully!\nSaved to: %s\n\nOpen VitaShell and install the VPK to complete the update.",
                        latest_v, saved_vpk);
                    vita_show_message_box("Download Complete", ok_msg, "OK (X)");
                    return 1;
                } else {
                    vita_show_message_box("Update Download", err_buf[0] ? err_buf : "Download cancelled or failed.", "OK (X)");
                }
                sceCtrlPeekBufferPositive(0, &input.pad, 1);
                input.prev_pad = input.pad;
                continue;
            }
        }

        SDL_FillRect(prSDLScreen, NULL, to_sdl_color(RGBA8(7, 10, 18, 240)));

        vita_draw_rounded_rect(dx - 3.0f, dy - 3.0f, dw + 6.0f, dh + 6.0f, 12.0f, RGBA8(34, 197, 94, 52));
        vita_draw_rounded_rect(dx, dy, dw, dh, 10.0f, RGBA8(15, 20, 34, 255));
        vita_draw_rounded_rect_outline(dx, dy, dw, dh, 10.0f, 1.5f, VITA_COLOR_AMIGA_BLUE);

        vita_draw_rounded_rect(dx + 2.0f, dy + 2.0f, dw - 4.0f, 74.0f, 8.0f, RGBA8(20, 29, 48, 255));
        vita_draw_rounded_rect(dx + 2.0f, dy + 2.0f, 6.0f, 74.0f, 3.0f, VITA_COLOR_SUCCESS);
        vita_draw_boing_ball_3d(dx + 44.0f, dy + 39.0f, 20.0f, rot_x, rot_y);

        vita_draw_badge(dx + 78.0f, dy + 14.0f, "NEW UPDATE", VITA_COLOR_SUCCESS, RGBA8(10, 16, 24, 255));
        vita_draw_text(dx + 196.0f, dy + 15.0f, VITA_COLOR_TEXT_WHITE, 1.18f, "Nuova versione disponibile!");
        vita_draw_text(dx + 78.0f, dy + 44.0f, RGBA8(175, 205, 245, 255), 0.82f,
            "github.com/theheroGAC/UAE4ALL2-HD-VITA");

        float vx = dx + 22.0f;
        float vy = dy + 86.0f;
        float vw = dw - 44.0f;
        float vh = 50.0f;
        vita_draw_rounded_rect(vx, vy, vw, vh, 7.0f, RGBA8(19, 27, 44, 255));
        vita_draw_rounded_rect_outline(vx, vy, vw, vh, 7.0f, 1.0f, RGBA8(46, 66, 102, 255));
        vita_draw_badge(vx + 14.0f, vy + 14.0f, "INSTALLED", RGBA8(45, 58, 84, 255), VITA_COLOR_TEXT_MUTED);
        vita_draw_text(vx + 112.0f, vy + 16.0f, VITA_COLOR_TEXT_WHITE, 0.94f, "v" UAE4ALL_VITA_VERSION);
        vita_draw_text(vx + 188.0f, vy + 16.0f, VITA_COLOR_AMIGA_ORANGE, 0.94f, "->");
        vita_draw_badge(vx + 226.0f, vy + 14.0f, "LATEST", VITA_COLOR_SUCCESS, RGBA8(10, 16, 24, 255));
        char lat_ver_lbl[48];
        snprintf(lat_ver_lbl, sizeof(lat_ver_lbl), "v%s", latest_v);
        vita_draw_text(vx + 306.0f, vy + 16.0f, VITA_COLOR_SUCCESS, 0.96f, lat_ver_lbl);
        vita_draw_text_right(vx + vw - 14.0f, vy + 17.0f, RGBA8(145, 168, 205, 255), 0.78f, "Packages saved to ux0:/pkgs/");

        vita_draw_text(vx + 2.0f, dy + 146.0f, RGBA8(148, 170, 205, 255), 0.76f, "RELEASE NOTES (UP / DOWN TO SCROLL):");

        float nx = vx;
        float ny = dy + 166.0f;
        float nw = vw;
        float nh = 216.0f;
        vita_draw_rounded_rect(nx, ny, nw, nh, 7.0f, RGBA8(12, 17, 29, 255));
        vita_draw_rounded_rect_outline(nx, ny, nw, nh, 7.0f, 1.0f, RGBA8(40, 54, 82, 255));

        for (int i = 0; i < vis_lines; i++) {
            int li = scroll + i;
            if (li >= total_lines)
                break;
            unsigned int col = (lines[li][0] == '-' || lines[li][0] == '*' || lines[li][0] == '#')
                ? RGBA8(165, 220, 255, 255) : RGBA8(224, 232, 246, 255);
            vita_draw_text(nx + 16.0f, ny + 12.0f + (float)i * 24.0f, col, 0.80f, lines[li]);
        }

        if (total_lines > vis_lines) {
            float track_h = nh - 20.0f;
            float thumb_h = track_h * ((float)vis_lines / (float)total_lines);
            if (thumb_h < 22.0f) thumb_h = 22.0f;
            float max_s = (float)(total_lines - vis_lines);
            float thumb_y = ny + 10.0f + (track_h - thumb_h) * ((float)scroll / max_s);
            vita_draw_rounded_rect(nx + nw - 10.0f, ny + 10.0f, 4.0f, track_h, 2.0f, RGBA8(32, 42, 64, 255));
            vita_draw_rounded_rect(nx + nw - 10.0f, thumb_y, 4.0f, thumb_h, 2.0f, VITA_COLOR_AMIGA_BLUE);
        }

        vita_draw_rounded_rect(dl_x, by, dl_w, bh, 7.0f,
            choice == 0 ? VITA_COLOR_SUCCESS : RGBA8(26, 35, 54, 255));
        vita_draw_rounded_rect_outline(dl_x, by, dl_w, bh, 7.0f, 1.2f,
            choice == 0 ? VITA_COLOR_TEXT_WHITE : RGBA8(56, 72, 102, 255));
        vita_draw_button_glyph(dl_x + 22.0f, by + 9.0f, VITA_BTN_CROSS);
        vita_draw_text(dl_x + 54.0f, by + 12.0f,
            choice == 0 ? RGBA8(10, 16, 24, 255) : VITA_COLOR_TEXT_WHITE, 0.90f, "Download VPK");

        vita_draw_rounded_rect(lat_x, by, lat_w, bh, 7.0f,
            choice == 1 ? VITA_COLOR_AMIGA_RED : RGBA8(26, 35, 54, 255));
        vita_draw_rounded_rect_outline(lat_x, by, lat_w, bh, 7.0f, 1.2f,
            choice == 1 ? VITA_COLOR_TEXT_WHITE : RGBA8(56, 72, 102, 255));
        vita_draw_button_glyph(lat_x + 24.0f, by + 9.0f, VITA_BTN_CIRCLE);
        vita_draw_text(lat_x + 56.0f, by + 12.0f, VITA_COLOR_TEXT_WHITE, 0.90f, "Later");

        SDL_Flip(prSDLScreen);
        SDL_Delay(16);
    }
}

void vita_gui_draw_progress(const char *title, const char *subtitle, float fraction, const char *item_name)
{
    vita_gui_init();
    if (fraction < 0.0f) fraction = 0.0f;
    if (fraction > 1.0f) fraction = 1.0f;

    SDL_FillRect(prSDLScreen, NULL, to_sdl_color(VITA_COLOR_OVERLAY_BG));

    float dw = 640.0f, dh = 240.0f;
    float dx = (VITA_SCREEN_W - dw) * 0.5f;
    float dy = (VITA_SCREEN_H - dh) * 0.5f;
    vita_draw_card_custom(dx, dy, dw, dh, VITA_COLOR_HEADER, VITA_COLOR_FOCUS_BORDER);

    vita_draw_text_centered(dx + (dw * 0.5f), dy + 22.0f, VITA_COLOR_AMIGA_RED, 1.10f, title ? title : "Processing...");
    vita_draw_text(dx + 30.0f, dy + 66.0f, VITA_COLOR_TEXT_WHITE, 0.95f, subtitle ? subtitle : "");

    float bar_x = dx + 30.0f;
    float bar_y = dy + 105.0f;
    float bar_w = dw - 60.0f;
    float bar_h = 24.0f;

    vita_draw_rounded_rect(bar_x, bar_y, bar_w, bar_h, 4.0f, VITA_COLOR_CARD_BORDER);
    vita_draw_rounded_rect(bar_x + 1.0f, bar_y + 1.0f, bar_w - 2.0f, bar_h - 2.0f, 3.0f, VITA_COLOR_BG);

    float fill_w = (bar_w - 4.0f) * fraction;
    if (fill_w > 0.0f) {
        vita_draw_rounded_rect(bar_x + 2.0f, bar_y + 2.0f, fill_w, bar_h - 4.0f, 2.0f, VITA_COLOR_AMIGA_RED);
    }

    if (item_name && item_name[0]) {
        char item_buf[80];
        strncpy(item_buf, item_name, sizeof(item_buf) - 1);
        item_buf[sizeof(item_buf) - 1] = '\0';
        vita_draw_text(dx + 30.0f, dy + 145.0f, VITA_COLOR_TEXT_DIM, 0.80f, item_buf);
    }

    SDL_Flip(prSDLScreen);
}

void vita_gui_show_launch_loading(const char *game_name)
{
    if (!prSDLScreen) return;
    vita_gui_init();
    SDL_SetVideoModeScaling(0, 0, VITA_SCREEN_W, VITA_SCREEN_H);
    SDL_SetVideoModeBilinear(1);
    vita_reset_auto_display_scaling();

    const char *title = "Caricamento in corso...";
    const char *sub = (game_name && game_name[0]) ? game_name : "Avvio Amiga...";

    float dw = 580.0f, dh = 180.0f;
    float dx = (VITA_SCREEN_W - dw) * 0.5f;
    float dy = (VITA_SCREEN_H - dh) * 0.5f;
    float bar_x = dx + 36.0f;
    float bar_y = dy + 114.0f;
    float bar_w = dw - 72.0f;
    float bar_h = 18.0f;

    for (int flip = 0; flip < 3; flip++) {
        SDL_FillRect(prSDLScreen, NULL, 0);
        vita_draw_card_custom(dx, dy, dw, dh, VITA_COLOR_CARD, VITA_COLOR_AMIGA_ORANGE);
        vita_draw_text_centered(dx + (dw * 0.5f), dy + 24.0f, VITA_COLOR_AMIGA_RED, 1.15f, title);
        vita_draw_text_centered(dx + (dw * 0.5f), dy + 68.0f, VITA_COLOR_TEXT_WHITE, 1.00f, sub);

        vita_draw_rounded_rect(bar_x, bar_y, bar_w, bar_h, 4.0f, VITA_COLOR_CARD_BORDER);
        vita_draw_rounded_rect(bar_x + 1.0f, bar_y + 1.0f, bar_w - 2.0f, bar_h - 2.0f, 3.0f, VITA_COLOR_BG);
        vita_draw_rounded_rect(bar_x + 2.0f, bar_y + 2.0f, bar_w - 4.0f, bar_h - 4.0f, 2.0f, VITA_COLOR_AMIGA_ORANGE);

        SDL_Flip(prSDLScreen);
    }
}

bool vita_show_confirm_box(const char *title, const char *message, const char *yes_label, const char *no_label)
{
    if (title && strcmp(title, "About") == 0) {
        vita_show_about_box();
        return false;
    }
    if (title && strcmp(title, "Exit") == 0)
        return true;

    vita_gui_init();
    VitaInputState input;
    memset(&input, 0, sizeof(input));
    int choice = 0;
    int frame_count = 0;

    while (1) {
        vita_gui_update_input(&input);
        frame_count++;

        if (frame_count > 6) {
            if (input.pressed & (SCE_CTRL_LEFT | SCE_CTRL_RIGHT)) {
                choice = 1 - choice;
            }
            if (input.pressed & SCE_CTRL_CROSS) {
                return (choice == 0);
            }
            if (input.pressed & SCE_CTRL_CIRCLE) {
                return false;
            }
        }

        SDL_FillRect(prSDLScreen, NULL, to_sdl_color(VITA_COLOR_OVERLAY_BG));

        float dw = 640.0f, dh = 270.0f;
        float dx = (VITA_SCREEN_W - dw) * 0.5f;
        float dy = (VITA_SCREEN_H - dh) * 0.5f;
        vita_draw_card_custom(dx, dy, dw, dh, VITA_COLOR_HEADER, VITA_COLOR_FOCUS_BORDER);

        vita_draw_text_centered(dx + (dw * 0.5f), dy + 22.0f, VITA_COLOR_AMIGA_RED, 1.10f, title ? title : "Confirm");
        vita_draw_text_wrapped(dx + 30.0f, dy + 70.0f, dw - 60.0f, VITA_COLOR_TEXT_WHITE, 0.90f, message ? message : "");

        float bh = 38.0f;
        float by = dy + dh - 54.0f;

        char yes_text[64], no_text[64];
        const char *src_yes = yes_label ? yes_label : "Yes";
        const char *src_no = no_label ? no_label : "No";
        strncpy(yes_text, src_yes, sizeof(yes_text) - 1);
        yes_text[sizeof(yes_text) - 1] = '\0';
        strncpy(no_text, src_no, sizeof(no_text) - 1);
        no_text[sizeof(no_text) - 1] = '\0';
        char *paren = strchr(yes_text, '(');
        if (paren) *paren = '\0';
        paren = strchr(no_text, '(');
        if (paren) *paren = '\0';
        size_t label_len = strlen(yes_text);
        while (label_len > 0 && yes_text[label_len - 1] == ' ')
            yes_text[--label_len] = '\0';
        label_len = strlen(no_text);
        while (label_len > 0 && no_text[label_len - 1] == ' ')
            no_text[--label_len] = '\0';

        float yes_w = 62.0f + (float)vita_get_text_width(0.95f, yes_text) + 18.0f;
        float no_w = 62.0f + (float)vita_get_text_width(0.95f, no_text) + 18.0f;
        if (yes_w < 140.0f) yes_w = 140.0f;
        if (no_w < 140.0f) no_w = 140.0f;
        float btn_gap = 24.0f;
        float b1_x = dx + ((dw - (yes_w + btn_gap + no_w)) * 0.5f);
        float b2_x = b1_x + yes_w + btn_gap;

        vita_draw_rounded_rect(b1_x, by, yes_w, bh, 6.0f, choice == 0 ? VITA_COLOR_AMIGA_RED : VITA_COLOR_CARD);
        vita_draw_button_glyph(b1_x + 24.0f, by + 8.0f, VITA_BTN_CROSS);
        vita_draw_text(b1_x + 62.0f, by + 11.0f, VITA_COLOR_TEXT_WHITE, 0.95f, yes_text);

        vita_draw_rounded_rect(b2_x, by, no_w, bh, 6.0f, choice == 1 ? VITA_COLOR_AMIGA_RED : VITA_COLOR_CARD);
        vita_draw_button_glyph(b2_x + 24.0f, by + 8.0f, VITA_BTN_CIRCLE);
        vita_draw_text(b2_x + 62.0f, by + 11.0f, VITA_COLOR_TEXT_WHITE, 0.95f, no_text);

        SDL_Flip(prSDLScreen);
        SDL_Delay(20);
    }
    return false;
}

int vita_show_choice4_box(const char *title, const char *message, const char *b1_label, const char *b2_label, const char *b3_label, const char *b4_label)
{
    vita_gui_init();
    VitaInputState input;
    memset(&input, 0, sizeof(input));
    int choice = 0;
    int frame_count = 0;
    int count = b4_label ? 4 : 3;

    char t1[64], t2[64], t3[64], t4[64];
    strncpy(t1, b1_label ? b1_label : "Option 1", sizeof(t1) - 1);
    t1[sizeof(t1) - 1] = '\0';
    strncpy(t2, b2_label ? b2_label : "Option 2", sizeof(t2) - 1);
    t2[sizeof(t2) - 1] = '\0';
    if (count == 4) {
        strncpy(t3, b3_label ? b3_label : "Option 3", sizeof(t3) - 1);
        t3[sizeof(t3) - 1] = '\0';
        strncpy(t4, b4_label ? b4_label : "Cancel", sizeof(t4) - 1);
        t4[sizeof(t4) - 1] = '\0';
    } else {
        strncpy(t3, b3_label ? b3_label : "Cancel", sizeof(t3) - 1);
        t3[sizeof(t3) - 1] = '\0';
        t4[0] = '\0';
    }

    char *p = strchr(t1, '(');
    if (p) *p = '\0';
    p = strchr(t2, '(');
    if (p) *p = '\0';
    p = strchr(t3, '(');
    if (p) *p = '\0';
    p = strchr(t4, '(');
    if (p) *p = '\0';

    size_t l = strlen(t1);
    while (l > 0 && t1[l - 1] == ' ') t1[--l] = '\0';
    l = strlen(t2);
    while (l > 0 && t2[l - 1] == ' ') t2[--l] = '\0';
    l = strlen(t3);
    while (l > 0 && t3[l - 1] == ' ') t3[--l] = '\0';
    l = strlen(t4);
    while (l > 0 && t4[l - 1] == ' ') t4[--l] = '\0';

    while (1) {
        vita_gui_update_input(&input);
        frame_count++;

        if (frame_count > 6) {
            if (input.pressed & SCE_CTRL_LEFT) {
                choice = (choice + count - 1) % count;
            }
            if (input.pressed & SCE_CTRL_RIGHT) {
                choice = (choice + 1) % count;
            }
            if (input.pressed & SCE_CTRL_CROSS) {
                if (count == 4) {
                    if (choice == 0) return 1;
                    if (choice == 1) return 2;
                    if (choice == 2) return 3;
                    return 0;
                } else {
                    if (choice == 0) return 1;
                    if (choice == 1) return 2;
                    return 0;
                }
            }
            if (input.pressed & SCE_CTRL_SQUARE) {
                return 2;
            }
            if (count == 4 && (input.pressed & SCE_CTRL_TRIANGLE)) {
                return 3;
            }
            if (input.pressed & SCE_CTRL_CIRCLE) {
                return 0;
            }
        }

        SDL_FillRect(prSDLScreen, NULL, to_sdl_color(VITA_COLOR_OVERLAY_BG));

        float dw = 780.0f, dh = 270.0f;
        float dx = (VITA_SCREEN_W - dw) * 0.5f;
        float dy = (VITA_SCREEN_H - dh) * 0.5f;
        vita_draw_card_custom(dx, dy, dw, dh, VITA_COLOR_HEADER, VITA_COLOR_FOCUS_BORDER);

        vita_draw_text_centered(dx + (dw * 0.5f), dy + 22.0f, VITA_COLOR_AMIGA_RED, 1.10f, title ? title : "Choice");
        vita_draw_text_wrapped(dx + 30.0f, dy + 70.0f, dw - 60.0f, VITA_COLOR_TEXT_WHITE, 0.90f, message ? message : "");

        float bh = 38.0f;
        float by = dy + dh - 54.0f;
        float gap = count == 4 ? 12.0f : 16.0f;
        float scale = count == 4 ? 0.78f : 0.85f;

        float w1 = 50.0f + (float)vita_get_text_width(scale, t1) + 16.0f;
        float w2 = 50.0f + (float)vita_get_text_width(scale, t2) + 16.0f;
        float w3 = 50.0f + (float)vita_get_text_width(scale, t3) + 16.0f;
        float w4 = count == 4 ? (50.0f + (float)vita_get_text_width(scale, t4) + 16.0f) : 0.0f;

        if (count == 4) {
            if (w1 < 140.0f) w1 = 140.0f;
            if (w2 < 140.0f) w2 = 140.0f;
            if (w3 < 95.0f) w3 = 95.0f;
            if (w4 < 120.0f) w4 = 120.0f;
        } else {
            if (w1 < 160.0f) w1 = 160.0f;
            if (w2 < 160.0f) w2 = 160.0f;
            if (w3 < 120.0f) w3 = 120.0f;
        }

        float total_w = w1 + w2 + w3 + (count == 4 ? (w4 + gap * 3.0f) : (gap * 2.0f));
        float b1_x = dx + ((dw - total_w) * 0.5f);
        float b2_x = b1_x + w1 + gap;
        float b3_x = b2_x + w2 + gap;
        float b4_x = count == 4 ? (b3_x + w3 + gap) : 0.0f;

        vita_draw_rounded_rect(b1_x, by, w1, bh, 6.0f, choice == 0 ? VITA_COLOR_AMIGA_RED : VITA_COLOR_CARD);
        vita_draw_button_glyph(b1_x + 18.0f, by + 8.0f, VITA_BTN_CROSS);
        vita_draw_text(b1_x + 48.0f, by + 11.0f, VITA_COLOR_TEXT_WHITE, scale, t1);

        vita_draw_rounded_rect(b2_x, by, w2, bh, 6.0f, choice == 1 ? VITA_COLOR_AMIGA_RED : VITA_COLOR_CARD);
        vita_draw_button_glyph(b2_x + 18.0f, by + 8.0f, VITA_BTN_SQUARE);
        vita_draw_text(b2_x + 48.0f, by + 11.0f, VITA_COLOR_TEXT_WHITE, scale, t2);

        if (count == 4) {
            vita_draw_rounded_rect(b3_x, by, w3, bh, 6.0f, choice == 2 ? VITA_COLOR_AMIGA_RED : VITA_COLOR_CARD);
            vita_draw_button_glyph(b3_x + 18.0f, by + 8.0f, VITA_BTN_TRIANGLE);
            vita_draw_text(b3_x + 48.0f, by + 11.0f, VITA_COLOR_TEXT_WHITE, scale, t3);

            vita_draw_rounded_rect(b4_x, by, w4, bh, 6.0f, choice == 3 ? VITA_COLOR_AMIGA_RED : VITA_COLOR_CARD);
            vita_draw_button_glyph(b4_x + 18.0f, by + 8.0f, VITA_BTN_CIRCLE);
            vita_draw_text(b4_x + 48.0f, by + 11.0f, VITA_COLOR_TEXT_WHITE, scale, t4);
        } else {
            vita_draw_rounded_rect(b3_x, by, w3, bh, 6.0f, choice == 2 ? VITA_COLOR_AMIGA_RED : VITA_COLOR_CARD);
            vita_draw_button_glyph(b3_x + 18.0f, by + 8.0f, VITA_BTN_CIRCLE);
            vita_draw_text(b3_x + 48.0f, by + 11.0f, VITA_COLOR_TEXT_WHITE, scale, t3);
        }

        SDL_Flip(prSDLScreen);
        SDL_Delay(20);
    }
    return 0;
}

int vita_show_choice3_box(const char *title, const char *message, const char *b1_label, const char *b2_label, const char *b3_label)
{
    return vita_show_choice4_box(title, message, b1_label, b2_label, b3_label, NULL);
}

void vita_draw_boing_ball_icon(float cx, float cy, float radius, float rot_angle)
{
    (void)rot_angle;
    if (!prSDLScreen || radius < 2.0f) return;

    Uint32 white_col  = to_sdl_color(RGBA8(240, 240, 240, 255));
    Uint32 red_col    = to_sdl_color(VITA_COLOR_AMIGA_RED);
    Uint32 border_col = to_sdl_color(RGBA8(16, 20, 30, 255));

    int ri = (int)radius;
    float r2 = (float)ri * (float)ri;

    float r_out = (float)ri + 1.0f;
    float r_out2 = r_out * r_out;
    for (int row = -ri - 1; row <= ri + 1; row++) {
        float chord = sqrtf(r_out2 - (float)(row * row));
        int half = (int)(chord + 0.5f);
        if (half < 0) half = 0;
        SDL_Rect seg = { (Sint16)(cx - half), (Sint16)(cy + row), (Uint16)(half * 2), 1 };
        SDL_FillRect(prSDLScreen, &seg, border_col);
    }

    int grid = 4;
    float cell = (radius * 2.0f) / (float)grid;
    for (int row = -ri; row <= ri; row++) {
        float chord = sqrtf(r2 - (float)(row * row));
        int half = (int)(chord + 0.5f);
        if (half < 0) half = 0;

        int gy = (int)(((float)row + radius) / cell);
        if (gy < 0) gy = 0;
        if (gy >= grid) gy = grid - 1;

        int col = -half;
        while (col < half) {
            int gx = (int)(((float)col + radius) / cell);
            if (gx < 0) gx = 0;
            if (gx >= grid) gx = grid - 1;

            bool is_red = ((gx + gy) & 1) != 0;

            int next_x = (int)((float)(gx + 1) * cell) - ri;
            if (next_x > half) next_x = half;
            if (next_x <= col) next_x = col + 1;

            SDL_Rect seg = { (Sint16)(cx + col), (Sint16)(cy + row), (Uint16)(next_x - col), 1 };
            SDL_FillRect(prSDLScreen, &seg, is_red ? red_col : white_col);
            col = next_x;
        }
    }
}

static int s_boot_splash_state = 0;
static int s_boot_splash_frame = 0;
static float s_boot_splash_progress = 0.0f;

void vita_gui_show_boot_splash(const char *stage, float progress)
{
    if (!prSDLScreen || s_boot_splash_state == 2)
        return;

    if (progress > 1.0f) progress = 1.0f;
    if (progress < 0.0f) progress = 0.0f;

    int frames = (progress >= 1.0f) ? 20 : 10;
    const float floor_y = 250.0f;
    const float radius = 66.0f;

    for (int f = 0; f < frames; f++) {
        s_boot_splash_frame++;
        s_boot_splash_progress += (progress - s_boot_splash_progress) * 0.32f;

        const float t = (float)s_boot_splash_frame;
        float phase = fmodf(t * 0.019f, 1.0f);
        float sweep = (phase < 0.5f) ? phase * 2.0f : (1.0f - phase) * 2.0f;
        float cx = 110.0f + sweep * ((float)VITA_SCREEN_W - 220.0f);
        float arc = fabsf(sinf(t * 0.085f));
        float cy = floor_y - radius - 108.0f * arc;
        float shadow_w = 132.0f - 48.0f * arc;

        SDL_FillRect(prSDLScreen, NULL, to_sdl_color(VITA_COLOR_BG));

        for (int col = 0; col < 10; col++) {
            for (int row = 0; row < 2; row++) {
                if (((col + row) & 1) == 0)
                    continue;
                SDL_Rect tile = { (Sint16)(col * 96), (Sint16)(486 + row * 29), 96, 29 };
                SDL_FillRect(prSDLScreen, &tile, to_sdl_color(RGBA8(22, 27, 39, 255)));
            }
        }

        vita_draw_rounded_rect(cx - (shadow_w * 0.5f), floor_y - 3.0f, shadow_w, 12.0f, 6.0f, RGBA8(9, 11, 18, 255));
        vita_draw_boing_ball_3d(cx, cy, radius, t * 0.045f, t * 0.031f);

        {
            const float logo_scale = 2.00f;
            const float logo_y = 272.0f;
            int logo_w = vita_get_text_width(logo_scale, "UAE4ALL2");
            int badge_w = vita_get_text_width(0.80f, "HD VITA") + 14;
            float group_x = ((float)VITA_SCREEN_W - (float)(logo_w + 12 + badge_w)) * 0.5f;

            vita_draw_text(group_x, logo_y, VITA_COLOR_TEXT_WHITE, logo_scale, "UAE4ALL2");
            vita_draw_badge(group_x + (float)logo_w + 12.0f, logo_y + 6.0f, "HD VITA",
                VITA_COLOR_AMIGA_RED, VITA_COLOR_TEXT_WHITE);
        }
        vita_draw_text_centered((float)VITA_SCREEN_W * 0.5f, 318.0f, VITA_COLOR_AMIGA_RED, 1.05f,
            "Amiga Emulator for PlayStation Vita");

        vita_draw_text(180.0f, 366.0f, VITA_COLOR_AMIGA_ORANGE, 0.85f, stage ? stage : "Starting up");
        char pct_buf[16];
        snprintf(pct_buf, sizeof(pct_buf), "%d%%", (int)(s_boot_splash_progress * 100.0f + 0.5f));
        vita_draw_text_right(780.0f, 366.0f, VITA_COLOR_TEXT_MUTED, 0.85f, pct_buf);

        vita_draw_rounded_rect(180.0f, 392.0f, 600.0f, 20.0f, 5.0f, VITA_COLOR_CARD_BORDER);
        vita_draw_rounded_rect(182.0f, 394.0f, 596.0f, 16.0f, 4.0f, VITA_COLOR_BG);

        {
            float fill_w = 596.0f * s_boot_splash_progress;
            if (fill_w > 4.0f)
                vita_draw_rounded_rect(182.0f, 394.0f, fill_w, 16.0f, 4.0f, VITA_COLOR_AMIGA_RED);
        }

        vita_draw_text_centered((float)VITA_SCREEN_W * 0.5f, 440.0f, VITA_COLOR_TEXT_DIM, 0.85f,
            "WHDLoad  -  HDF  -  CD32  -  ADF  -  IPF  -  Zip  -  LHA");

        SDL_Flip(prSDLScreen);
        SDL_Delay(26);
    }

    s_boot_splash_progress = progress;
    s_boot_splash_state = (progress >= 1.0f) ? 2 : 1;
}

int run_overlay_vita(void)
{
    if (vita_gui_init() != 0)
        return 1;

    VitaInputState input;
    VitaSystemInfo sysinfo;
    extern int vita_turbo_toggle;
    extern int vita_fast_forward;
    extern char *savestate_filename;
    extern char *screenshot_filename;
    extern int vkbd_mode;
    extern int mainMenu_joyPort;
    extern int mainMenu_customControls;
    extern int mainMenu_custom_controlSet;
    extern int mainMenu_shader;
    extern int saveMenu_n_savestate;
    extern int mainMenu_case;
    static int s_quick_slot = 1;
    if (saveMenu_n_savestate >= 1 && saveMenu_n_savestate <= 10)
        s_quick_slot = saveMenu_n_savestate;

    const int total_items = 18;
    int selected = 0;
    int exit_mode = 1;
    memset(&input, 0, sizeof(input));
    sceCtrlPeekBufferPositive(0, &input.pad, 1);
    input.prev_pad = input.pad;
    memset(&sysinfo, 0, sizeof(sysinfo));
    buttonSelect[0] = 0;
    inside_menu = 1;

    while (1) {
        vita_gui_update_input(&input);
        vita_gui_update_system_info(&sysinfo);

        if (input.pressed & (SCE_CTRL_CIRCLE | SCE_CTRL_START)) {
            buttonStart[0] = 0;
            buttonSelect[0] = 0;
            mainMenu_case = MAIN_MENU_CASE_RUN;
            exit_mode = 1;
            break;
        }
        if (input.pressed & SCE_CTRL_UP) {
            selected--;
            if (selected < 0) selected = total_items - 1;
        }
        if (input.pressed & SCE_CTRL_DOWN) {
            selected++;
            if (selected >= total_items) selected = 0;
        }

        int dir = 0;
        if (input.pressed & SCE_CTRL_RIGHT) dir = 1;
        if (input.pressed & SCE_CTRL_LEFT) dir = -1;

        if (dir != 0) {
            if (selected == 2) {
                vita_turbo_toggle = !vita_turbo_toggle;
                vita_fast_forward = vita_turbo_toggle;
            } else if (selected == 3) {
                s_quick_slot += dir;
                if (s_quick_slot < 1) s_quick_slot = 10;
                if (s_quick_slot > 10) s_quick_slot = 1;
            } else if (selected == 8 && cdrom_get_disc_count() > 1) {
                int count = cdrom_get_disc_count();
                int next = (cdrom_get_current_disc() + dir + count) % count;
                cdrom_select_disc(next);
            } else if (selected == 9) {
                mainMenu_joyPort = (mainMenu_joyPort == 1) ? 2 : 1;
            } else if (selected == 10) {
                mainMenu_customControls = 1 - mainMenu_customControls;
            } else if (selected == 11) {
                mainMenu_custom_controlSet = (mainMenu_custom_controlSet + dir + 6) % 6;
                remap_custom_controls();
            } else if (selected == 13) {
                mainMenu_shader = vita_shader_cycle(mainMenu_shader, dir);
            }
        }

        if (input.pressed & SCE_CTRL_CROSS) {
            if (selected == 0) {
                mainMenu_case = MAIN_MENU_CASE_RUN;
                exit_mode = 1;
                break;
            } else if (selected == 1) {
                vkbd_mode = 1;
                mainMenu_case = MAIN_MENU_CASE_RUN;
                exit_mode = 1;
                break;
            } else if (selected == 2) {
                vita_turbo_toggle = !vita_turbo_toggle;
                vita_fast_forward = vita_turbo_toggle;
            } else if (selected == 3) {
                s_quick_slot = (s_quick_slot % 10) + 1;
            } else if (selected == 4) {
                saveMenu_n_savestate = s_quick_slot;
                make_savestate_filenames(savestate_filename, screenshot_filename);
                savestate_state = STATE_DOSAVE;
                mainMenu_case = MAIN_MENU_CASE_RUN;
                exit_mode = 1;
                break;
            } else if (selected == 5) {
                saveMenu_n_savestate = s_quick_slot;
                make_savestate_filenames(savestate_filename, screenshot_filename);
                FILE *state_file = fopen(savestate_filename, "rb");
                if (state_file) {
                    fclose(state_file);
                    savestate_state = STATE_DORESTORE;
                    mainMenu_case = MAIN_MENU_CASE_RUN;
                    exit_mode = 1;
                    break;
                } else {
                    vita_show_message_box("Load State", "No save state exists in the selected slot.", "OK (X)");
                }
            } else if (selected == 6) {
                char start_dir[300];
                if (uae4all_image_file0[0] != '\0') {
                    strncpy(start_dir, uae4all_image_file0, sizeof(start_dir) - 1);
                    start_dir[sizeof(start_dir) - 1] = '\0';
                    char *slash = strrchr(start_dir, '/');
                    if (slash && slash > start_dir) *slash = '\0';
                } else {
                    strncpy(start_dir, currentDir[0] ? currentDir : "ux0:/", sizeof(start_dir) - 1);
                    start_dir[sizeof(start_dir) - 1] = '\0';
                }
                char new_file[512];
                new_file[0] = '\0';
                int res = vita_gui_run_browser(new_file, start_dir, 0);
                input.pressed = 0;
                if (res == 1 && new_file[0] != '\0') {
                    strncpy(uae4all_image_file0, new_file, 255);
                    uae4all_image_file0[255] = '\0';
                    gui_update();
                    gui_set_message("DF0 Disk Inserted", 90);
                    mainMenu_case = MAIN_MENU_CASE_RUN;
                    exit_mode = 1;
                    break;
                } else if (res == 2) {
                    uae4all_image_file0[0] = '\0';
                    gui_update();
                }
            } else if (selected == 7) {
                char tmp_df[256];
                strcpy(tmp_df, uae4all_image_file0);
                strcpy(uae4all_image_file0, uae4all_image_file1);
                strcpy(uae4all_image_file1, tmp_df);
                gui_update();
                gui_set_message("Swapped DF0 <-> DF1", 90);
                mainMenu_case = MAIN_MENU_CASE_RUN;
                exit_mode = 1;
                break;
            } else if (selected == 8) {
                int count = cdrom_get_disc_count();
                if (count > 1) {
                    int next = (cdrom_get_current_disc() + 1) % count;
                    if (cdrom_select_disc(next)) {
                        char disc_msg[64];
                        snprintf(disc_msg, sizeof(disc_msg), "CD32 Disc %d / %d", next + 1, count);
                        gui_set_message(disc_msg, 90);
                    }
                    mainMenu_case = MAIN_MENU_CASE_RUN;
                    exit_mode = 1;
                    break;
                }
            } else if (selected == 9) {
                mainMenu_joyPort = (mainMenu_joyPort == 1) ? 2 : 1;
            } else if (selected == 10) {
                mainMenu_customControls = 1 - mainMenu_customControls;
            } else if (selected == 11) {
                mainMenu_custom_controlSet = (mainMenu_custom_controlSet + 1) % 6;
                remap_custom_controls();
            } else if (selected == 12) {
                int res = vita_remap_browse_and_load();
                input.pressed = 0;
                if (res == 1) {
                    char rname[128];
                    char rmsg[192];
                    vita_remap_get_active_name(rname, sizeof(rname));
                    snprintf(rmsg, sizeof(rmsg), "Remap profile \"%s\" loaded and active.", rname);
                    vita_show_message_box("Named Remap Profile", rmsg, "OK (X)");
                } else if (res == 0) {
                    vita_show_message_box("Named Remap Profile", "Invalid or unreadable remap .cfg file.", "OK (X)");
                }
            } else if (selected == 13) {
                mainMenu_shader = vita_shader_cycle(mainMenu_shader, 1);
            } else if (selected == 14) {
                vita_screenshot_request = 1;
                mainMenu_case = MAIN_MENU_CASE_RUN;
                exit_mode = 1;
                break;
            } else if (selected == 15) {
                vita_cover_shot_request = 1;
                mainMenu_case = MAIN_MENU_CASE_RUN;
                exit_mode = 1;
                break;
            } else if (selected == 16) {
                uae4all_image_file0[0] = '\0';
                cdrom_close_image();
                gui_update();
                mainMenu_case = MAIN_MENU_CASE_RUN;
                exit_mode = 1;
                break;
            } else if (selected == 17) {
                bReloadKickstart = 1;
                mainMenu_case = MAIN_MENU_CASE_RESET;
                exit_mode = 2;
                break;
            }
        }

        int old_slot = saveMenu_n_savestate;
        saveMenu_n_savestate = s_quick_slot;
        make_savestate_filenames(savestate_filename, screenshot_filename);
        saveMenu_n_savestate = old_slot;
        FILE *probe = fopen(savestate_filename, "rb");
        bool slot_has_state = (probe != NULL);
        if (probe) fclose(probe);

        char slot_val[48];
        snprintf(slot_val, sizeof(slot_val), "Slot %d (%s)", s_quick_slot, slot_has_state ? "SAVED" : "EMPTY");

        const char *df0_name = uae4all_image_file0[0] ? (strrchr(uae4all_image_file0, '/') ? strrchr(uae4all_image_file0, '/') + 1 : uae4all_image_file0) : "Empty";
        const char *df1_name = uae4all_image_file1[0] ? (strrchr(uae4all_image_file1, '/') ? strrchr(uae4all_image_file1, '/') + 1 : uae4all_image_file1) : "Empty";
        char df0_sub[160];
        snprintf(df0_sub, sizeof(df0_sub), "Current DF0: %s", df0_name);
        char swap_sub[160];
        snprintf(swap_sub, sizeof(swap_sub), "DF0: %s  |  DF1: %s", df0_name, df1_name);

        char active_remap[128];
        vita_remap_get_active_name(active_remap, sizeof(active_remap));
        char profile_val[96];
        snprintf(profile_val, sizeof(profile_val), "Profile %d (Remap: %s)", (mainMenu_custom_controlSet % 6) + 1, active_remap);
        char remap_load_sub[160];
        snprintf(remap_load_sub, sizeof(remap_load_sub), "Active: %s (switch HDF game profile in conf/)", active_remap);

        char disc_val[64];
        int cd_count = cdrom_get_disc_count();
        if (cd_count > 1)
            snprintf(disc_val, sizeof(disc_val), "Disc %d / %d", cdrom_get_current_disc() + 1, cd_count);
        else if (cdrom_is_inserted)
            snprintf(disc_val, sizeof(disc_val), "Single CD Inserted");
        else
            snprintf(disc_val, sizeof(disc_val), "No Multi-Disc M3U");

        char save_sub[64];
        snprintf(save_sub, sizeof(save_sub), "Save current state into Slot %d", s_quick_slot);
        char load_sub[64];
        snprintf(load_sub, sizeof(load_sub), "Restore state from Slot %d", s_quick_slot);

        SDL_FillRect(prSDLScreen, NULL, to_sdl_color(VITA_COLOR_OVERLAY_BG));
        vita_draw_header("Quick Menu", VITA_TAB_FLOPPY, &sysinfo);

        const float start_y = 64.0f;
        const float item_h = 46.0f;
        const float item_gap = 6.0f;
        const int visible_items = vita_list_visible_rows(start_y, item_h, item_gap);
        int first_item = selected >= visible_items ? selected - visible_items + 1 : 0;

        for (int i = 0; i < visible_items; i++) {
            int item = first_item + i;
            if (item >= total_items) break;
            float y = start_y + (float)i * (item_h + item_gap);
            bool focused = (selected == item);
            switch (item) {
                case 0:
                    vita_draw_button_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Resume Game", "Return to Amiga emulation", "PLAY", focused, false);
                    break;
                case 1:
                    vita_draw_button_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Virtual Keyboard", "Open Amiga on-screen keyboard", "VKBD", focused, false);
                    break;
                case 2:
                    vita_draw_switch_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Turbo Mode", (vita_fast_forward || vita_turbo_toggle) != 0, focused);
                    break;
                case 3:
                    vita_draw_selector_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Active Savestate Slot", slot_val, focused);
                    break;
                case 4:
                    vita_draw_button_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Quick Save State", save_sub, "SAVE", focused, false);
                    break;
                case 5:
                    vita_draw_button_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Quick Load State", load_sub, "LOAD", focused, false);
                    break;
                case 6:
                    vita_draw_button_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Insert / Change Disk (DF0)...", df0_sub, "DF0", focused, false);
                    break;
                case 7:
                    vita_draw_button_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Swap Floppy DF0 <-> DF1", swap_sub, "SWAP", focused, false);
                    break;
                case 8:
                    vita_draw_selector_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Switch CD32 Multi-Disc", disc_val, focused);
                    break;
                case 9:
                    vita_draw_selector_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Joystick Port", (mainMenu_joyPort == 1) ? "Amiga Port 0 (Mouse Port)" : "Amiga Port 1 (Joystick Port)", focused);
                    break;
                case 10:
                    vita_draw_switch_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Custom Controls (Remap)", mainMenu_customControls == 1, focused);
                    break;
                case 11:
                    vita_draw_selector_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Control Profile (1-6)", profile_val, focused);
                    break;
                case 12:
                    vita_draw_button_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Load Remap Profile...", remap_load_sub, "BROWSE", focused, false);
                    break;
                case 13:
                    vita_draw_selector_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Display Shader / Filter", vita_shader_label(mainMenu_shader), focused);
                    break;
                case 14:
                    vita_draw_button_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Take Screenshot", "Save timestamped PNG in screenshots/", "SHOT", focused, false);
                    break;
                case 15:
                    vita_draw_button_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Save Frame as Game Cover", "Use current game screen as Library cover", "COVER", focused, false);
                    break;
                case 16:
                    vita_draw_button_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Eject DF0 & CD32", "Remove disk from DF0 and close CD image", "EJECT", focused, false);
                    break;
                case 17:
                    vita_draw_button_item(40.0f, y, VITA_SCREEN_W - 80.0f, item_h, "Reboot Amiga", "Hard reset virtual Amiga system", "RESET", focused, false);
                    break;
            }
        }
        vita_draw_list_page_indicator(selected, total_items, visible_items);

        SDL_Rect ftr_r = { 0, VITA_SCREEN_H - 42, VITA_SCREEN_W, 42 };
        SDL_FillRect(prSDLScreen, &ftr_r, to_sdl_color(VITA_COLOR_FOOTER));
        vita_draw_rounded_rect_outline(0, VITA_SCREEN_H - 42, VITA_SCREEN_W, 42, 0.0f, 1.0f, VITA_COLOR_CARD_BORDER);
        vita_draw_hint_item(24.0f, VITA_SCREEN_H - 32.0f, VITA_BTN_CROSS, "SELECT");
        vita_draw_hint_item(160.0f, VITA_SCREEN_H - 32.0f, VITA_BTN_CIRCLE, "RESUME");
        vita_draw_hint_item(296.0f, VITA_SCREEN_H - 32.0f, VITA_BTN_DPAD, "CHANGE VALUE");

        SDL_Flip(prSDLScreen);
        SDL_Delay(16);
    }

    buttonStart[0] = 0;
    buttonSelect[0] = 0;
    inside_menu = 0;
    setCpuSpeed();
    vita_gui_shutdown();
    return exit_mode;
}

static int s_launch_media_override = -1;
static int s_config_preserved = 0;

void vita_set_launch_media(int media)
{
    s_launch_media_override = media;
    if (media >= 0)
        s_config_preserved = 0;
}

void vita_mark_config_preserved(void)
{
    s_launch_media_override = -1;
    s_config_preserved = 1;
}

void vita_reset_config_preserved(void)
{
    s_launch_media_override = -1;
    s_config_preserved = 0;
}

int vita_is_config_preserved(void)
{
    return s_config_preserved;
}

static int vita_start_action_impl(int force_restart)
{
    if (emulating && !force_restart && s_launch_media_override < 0 && !bReloadKickstart) {
        mainMenu_case = MAIN_MENU_CASE_RUN;
        return 1;
    }

    int automatic_media = -1;
    int media_prepared = 0;
    int media_reboot = 0;

    if (s_launch_media_override >= 0) {
        automatic_media = s_launch_media_override;
        s_launch_media_override = -1;
        media_prepared = 1;
    } else if (current_cd_image[0] != '\0' || cdrom_is_inserted)
        automatic_media = 3;
    else if (mainMenu_whdload_game[0] != '\0')
        automatic_media = 2;
    else if (uae4all_hard_file0[0] != '\0' || uae4all_hard_file1[0] != '\0' ||
             uae4all_hard_file2[0] != '\0' || uae4all_hard_file3[0] != '\0')
        automatic_media = 1;
    else if (uae4all_hard_dir[0] != '\0')
        automatic_media = 2;
    else if (uae4all_image_file0[0] != '\0' || uae4all_image_file1[0] != '\0' ||
             uae4all_image_file2[0] != '\0' || uae4all_image_file3[0] != '\0')
        automatic_media = 0;

    int from_cd32 = (kickstart == 6 || current_cd_image[0] != '\0' || cdrom_is_inserted);
    int eject_result = -1;
    if (automatic_media == 1 || automatic_media == 2) {
        eject_result = vita_confirm_eject_for_hard_disk_launch();
        if (eject_result == 0)
            return 0;
        if (eject_result == 1 || eject_result == 2) {
            media_prepared = 1;
            media_reboot = 1;
            mainMenu_bootHD = (automatic_media == 1 ? 2 : 1);
            reset_hdConf();
        }
        if (eject_result == 3) {
            media_prepared = 1;
            media_reboot = 0;
            mainMenu_bootHD = (automatic_media == 1 ? 2 : 1);
            reset_hdConf();
        }
    }

    if (automatic_media >= 0 && automatic_media != 3 && (current_cd_image[0] != '\0' || cdrom_is_inserted)) {
        cdrom_close_image();
        cdrom_audio_stop();
    }

    int need_hd_profile = (automatic_media == 1 || automatic_media == 2) &&
                          (from_cd32 || (kickstart >= 2 && (mainMenu_fastMemory == 0 || changed_prefs.fastmem_size == 0)));

    if (automatic_media >= 0 && (media_prepared || need_hd_profile) && (!s_config_preserved || need_hd_profile)) {
        if (automatic_media == 0)
            media_reboot = vita_prepare_floppy_media(!emulating);
        else {
            int prev_ks = kickstart;
            int prev_fast = changed_prefs.fastmem_size;
            vita_apply_media_preset(automatic_media);
            if (eject_result != 3 || kickstart != prev_ks || changed_prefs.fastmem_size != prev_fast || currprefs.fastmem_size != changed_prefs.fastmem_size)
                media_reboot = 1;
        }
    } else if (automatic_media == 3 && kickstart != 6 && !s_config_preserved) {
        vita_apply_media_preset(3);
        media_reboot = 1;
    }

    if (automatic_media == 3) {
        if (!vita_kickstart_ready()) {
            kickstart = 6;
            vita_set_kickstart(6, 0);
            if (!vita_kickstart_ready())
                kickstart_warning = 1;
        }
    } else if (automatic_media >= 0 && !vita_kickstart_ready()) {
        if (s_config_preserved) {
            kickstart_warning = 1;
        } else {
            static const int preferred_order[] = { 1, 3, 14, 12, 16, 13, 15, 2, 11, 0, 9, 10, 6, 17, 4, 5, 7, 8 };
            for (int k = 0; k < KICKSTART_ROM_COUNT; k++) {
                int idx = preferred_order[k];
                if (vita_kickstart_available(idx)) {
                    kickstart = idx;
                    vita_set_kickstart(kickstart, 1);
                    kickstart_warning = 0;
                    break;
                }
            }
            if (!vita_kickstart_ready())
                kickstart_warning = 1;
        }
    }

    if (kickstart_warning) {
        int resolved = 0;
        if (kickstart == 6)
            resolved = vita_show_kickstart_missing_box("Amiga CD32 requires main BIOS and Extended ROM images.", "kick40060.CD32 + .ext", 4);
        else {
            int hl = 0;
            if (kickstart == 2) hl = 1;
            else if (kickstart == 11 || kickstart == 12) hl = 2;
            else if (kickstart == 3 || kickstart == 13 || kickstart == 14 || kickstart == 15 || kickstart == 16) hl = 3;
            else if (kickstart == 4) hl = 5;
            resolved = vita_show_kickstart_missing_box("Copy a Kickstart ROM into ux0:/data/uae4all/kickstarts/ or browse to select one.", "ROM file missing", hl);
        }
        if (!resolved)
            return 0;
    }

    if (eject_result == 3 && !media_reboot)
        bReloadKickstart = 0;
    else if ((media_prepared && emulating && media_reboot) || media_reboot || force_restart)
        bReloadKickstart = 1;

    vita_remap_apply_for_active_game();
    vita_record_active_recent();

    mainMenu_case = MAIN_MENU_CASE_RUN;
    return 1;
}

int vita_start_action(void)
{
    return vita_start_action_impl(0);
}

int vita_start_action_restart(void)
{
    return vita_start_action_impl(1);
}

int run_mainMenu_vita(void)
{
    if (vita_gui_init() != 0) {
        write_log("[VITA] run_mainMenu_vita: gui init failed\n");
        return 1;
    }
    write_log("[VITA] run_mainMenu_vita: enter menu\n");
    inside_menu = 1;

    if (s_boot_splash_state != 2) {
        vita_library_preload();
        vita_gui_show_boot_splash("Reading game library", 0.82f);
        vita_gui_show_boot_splash("Ready", 1.0f);
    }

    VitaInputState input;
    memset(&input, 0, sizeof(input));
    sceCtrlPeekBufferPositive(0, &input.pad, 1);
    input.prev_pad = input.pad;
    VitaSystemInfo sysinfo;
    memset(&sysinfo, 0, sizeof(sysinfo));
    buttonSelect[0] = 0;

    mainMenu_case = -1;

    if (resetOnStartingApp) {
        resetOnStartingApp = false;
        mainMenu_case = MAIN_MENU_CASE_RESET;
    }

    vita_updater_boot_start();

    while (mainMenu_case < 0) {
        vita_gui_update_input(&input);
        if (!resetOnStartingApp && !s_save_as_ime_active && vita_updater_poll()) {
            vita_show_update_popup(0);
            sceCtrlPeekBufferPositive(0, &input.pad, 1);
            input.prev_pad = input.pad;
            continue;
        }
        if (s_save_as_ime_active) {
            s_save_as_ime_result = kbdvita_update();
            if (s_save_as_ime_result == 2 || s_save_as_ime_result == 3) {
                const char *ime_name = kbdvita_result();
                if (s_save_as_ime_result == 2 && ime_name && ime_name[0]) {
                    strncpy(s_save_as_ime_name, ime_name, sizeof(s_save_as_ime_name) - 1);
                    s_save_as_ime_name[sizeof(s_save_as_ime_name) - 1] = '\0';
                    config_save_as_name = s_save_as_ime_name;
                    saveconfig(4);
                    config_save_as_name = NULL;
                }
                s_save_as_ime_active = 0;
                input.pressed = 0;
            }
            continue;
        }
        vita_gui_update_system_info(&sysinfo);

        int vis_count = 0;
        const VitaGuiTab *vis_tabs = vita_get_visible_tabs(&vis_count);
        int cur_tab_idx = vita_find_visible_tab_index(s_active_tab, vis_tabs, vis_count);
        s_active_tab = vis_tabs[cur_tab_idx];

        if (input.pressed & SCE_CTRL_LTRIGGER) {
            cur_tab_idx = (cur_tab_idx + vis_count - 1) % vis_count;
            s_active_tab = vis_tabs[cur_tab_idx];
        }
        if (input.pressed & SCE_CTRL_RTRIGGER) {
            cur_tab_idx = (cur_tab_idx + 1) % vis_count;
            s_active_tab = vis_tabs[cur_tab_idx];
        }

        if (input.touch_tap && input.touch_y >= 48 && input.touch_y <= 84) {
            float tab_w = (float)VITA_SCREEN_W / (float)vis_count;
            int touched_tab = (int)(input.touch_x / tab_w);
            if (touched_tab >= 0 && touched_tab < vis_count) {
                s_active_tab = vis_tabs[touched_tab];
            }
        }
		if (input.pressed & SCE_CTRL_START) {
            if (vita_start_action())
                break;
        }

        SDL_FillRect(prSDLScreen, NULL, to_sdl_color(VITA_COLOR_BG));

        vita_draw_header("UAE4ALL2 VITA HD", s_active_tab, &sysinfo);
        vita_draw_tab_bar(s_active_tab, 48.0f);

        int *cur_sel = &s_tab_selected_item[s_active_tab];
        switch (s_active_tab) {
            case VITA_TAB_FLOPPY:
                vita_view_floppy(&input, cur_sel);
                break;
            case VITA_TAB_HARD_DISK:
                vita_view_hard_disk(&input, cur_sel);
                break;
            case VITA_TAB_WHDLOAD:
                vita_view_whdload(&input, cur_sel);
                break;
            case VITA_TAB_PRESETS:
                vita_view_presets(&input, cur_sel);
                break;
            case VITA_TAB_HARDWARE:
                vita_view_hardware(&input, cur_sel);
                break;
            case VITA_TAB_CD32:
                vita_view_cd32(&input, cur_sel);
                break;
            case VITA_TAB_DISPLAY:
                vita_view_display(&input, cur_sel);
                break;
            case VITA_TAB_CONTROLS:
                vita_view_controls(&input, cur_sel);
                break;
            case VITA_TAB_SAVESTATES:
                vita_view_savestates(&input, cur_sel);
                break;
            case VITA_TAB_SYSTEM:
                vita_view_system(&input, cur_sel);
                break;
            case VITA_TAB_LIBRARY:
                vita_view_library(&input, cur_sel);
                break;
            default:
                break;
        }

        if (mainMenu_case >= 0)
            break;

        vita_draw_footer(NULL, NULL);

        SDL_Flip(prSDLScreen);
        SDL_Delay(16);
    }

    buttonStart[0] = 0;
    buttonSelect[0] = 0;
    inside_menu = 0;
    setCpuSpeed();
    write_log("[VITA] run_mainMenu_vita: exit menu (case=%d)\n", mainMenu_case);

    if (mainMenu_case == MAIN_MENU_CASE_RUN) {
        const char *game_name = NULL;
        if (mainMenu_whdload_game[0])
            game_name = mainMenu_whdload_game;
        else if (uae4all_image_file0[0]) {
            const char *slash = strrchr(uae4all_image_file0, '/');
            game_name = slash ? slash + 1 : uae4all_image_file0;
        }
        vita_gui_show_launch_loading(game_name);
    }

    vita_gui_shutdown();

    return (mainMenu_case == MAIN_MENU_CASE_RESET) ? 2 : (mainMenu_case == MAIN_MENU_CASE_QUIT ? 0 : 1);
}

#endif
