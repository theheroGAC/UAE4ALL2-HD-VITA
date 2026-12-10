#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<stdint.h>
#include<SDL.h>

#ifdef USE_SDL2
#include "sdl2_to_sdl1.h"
#endif

#include "vkbd.h"

#include "keyboard.h"
#include "auto_display.h"
#if defined(__PSP2__)
#include "menu_config.h"
#include "psp2/vita_filters.h"
extern struct AutoDisplayRect autoDisplayRect;
extern int mainMenu_displayAuto;
extern void vita_get_emu_display_geometry(int *x, int *y, float *sw, float *sh);
extern void vita_get_display_geometry(int *x, int *y, float *sw, float *sh);
#endif

#define MIN(a,b) ((a) < (b) ? (a) : (b))

#define VKBD_MIN_HOLDING_TIME 200
#define VKBD_MOVE_DELAY 50

extern int keycode2amiga(SDL_keysym *prKeySym);

extern int mainMenu_displayHires;
extern int mainMenu_displayedLines;
extern int mainMenu_shader;
extern int presetModeId;
extern int visibleAreaWidth;
extern int mainMenu_vkbdLanguage;
extern int mainMenu_vkbdStyle;
extern int mainMenu_vkbdTransparency;
extern int mainMenu_vkbdPosition;

static int vkbd_x=VKBD_X;
static int vkbd_y=VKBD_Y;
static int vkbd_transparency=255;
static int vkbd_just_blinked=0;
static Uint32 vkbd_last_press_time=0;
static Uint32 vkbd_last_move_time=0;

// Keep track of keys that are sticky
t_vkbd_sticky_key vkbd_sticky_key[] = 
{
	{ AK_LSH, false, true, 70},
	{ AK_RSH, false, true, 81},
	{ AK_CTRL, false, true, 54},
	{ AK_LALT, false, true, 85},
	{ AK_RALT, false, true, 89},
	{ AK_LAMI, false, true, 86},
	{ AK_RAMI, false, true, 88}
};

int vkbd_let_go_of_direction=0;
int vkbd_mode=0;
int vkbd_move=0;
float vkbd_touch_x=-1;
float vkbd_touch_y=-1;
int vkbd_key=KEYCODE_NOTHING;
SDLKey vkbd_button2=(SDLKey)0; //not implemented
int vkbd_keysave=KEYCODE_NOTHING;

#if !defined (DREAMCAST) && !defined (GP2X) && !defined (PSP) && !defined (GIZMONDO) 

int vkbd_init(void) { return 0; }
void vkbd_init_button2(void) { }
void vkbd_quit(void) { }
int vkbd_process(void) { return KEYCODE_NOTHING; }
void vkbd_displace_up(void) { };
void vkbd_displace_down(void) { };
void vkbd_transparency_up(void) { };
void vkbd_transparency_down(void) { };
#else

extern SDL_Surface *prSDLScreen;

static SDL_Surface *ksur = NULL;
static SDL_Surface *ksurHires = NULL;
static SDL_Surface *canvas = NULL;
static SDL_Surface *canvasHires = NULL;
static SDL_Surface *ksurShift = NULL;
static SDL_Surface *ksurShiftHires = NULL;

#ifdef __PSP2__
static SDL_Surface *ksurHD = NULL;
static SDL_Surface *ksurShiftHD = NULL;
static SDL_Surface *canvasHD = NULL;
static int vkbd_scale_x = 1;
static int vkbd_scale_y = 1;
static int vkbd_header_h = 10;
static int vkbd_hd_active = 0;
static int vkbd_last_hd = -1;
static int vkbd_last_pos = -1;
static int vkbd_last_vis_h = -1;
static int vkbd_y_manual = 0;
static int vkbd_built_lang = -1;
static int vkbd_built_style = -1;
static int vkbd_built_cfg_trans = -1;

static inline int vkbd_wrap_idx(int val, int mod)
{
	int r = val % mod;
	return (r < 0) ? (r + mod) : r;
}
#endif

static int vkbd_actual=0, vkbd_color=0;

#ifdef GP2X
extern char launchDir [256];
#endif

typedef struct{
	SDL_Rect rect;
	unsigned char up,down,left,right;
	int key;
} t_vkbd_rect;

static t_vkbd_rect *vkbd_rect;

//This is the new US keyboard, based directly on amiga-side keys
//last four numbers: next keys in up,down,left,right directions
static t_vkbd_rect vkbd_rect_US[]= 
{
	{{  1,  1, 29, 11 },85,17,16, 1, AK_ESC}, // 0, row 1 start 
	{{ 31,  1, 14, 11 },86,18, 0, 2, AK_F1},	// 1
	{{ 46,  1, 14, 11 },87,19, 1, 3, AK_F2},	// 2
	{{ 61,  1, 14, 11 },87,20, 2, 4, AK_F3},	// 3
	{{ 76,  1, 14, 11 },87,21, 3, 5, AK_F4},	// 4
	{{ 91,  1, 14, 11 },87,22, 4, 6, AK_F5},	// 5 
	{{106,  1, 14, 11 },87,23, 5, 7, AK_F6},	// 6
	{{121,  1, 14, 11 },87,24, 6, 8, AK_F7},	// 7 
	{{136,  1, 14, 11 },87,25, 7, 9, AK_F8},	// 8 
	{{151,  1, 14, 11 },87,26, 8,10, AK_F9},	// 9
	{{166,  1, 14, 11 },87,27, 9,11, AK_F10},	// 10
	{{181,  1, 29, 11 },88,28,10,12, AK_DEL},	// 11
	{{211,  1, 29, 11 },90,30,11,13, AK_HELP},	// 12
	{{241,  1, 14, 11 },92,32,12,14, AK_NPLPAREN},	// 13
	{{256,  1, 14, 11 },69,33,13,15, AK_NPRPAREN},	// 14
	{{271,  1, 14, 11 },69,34,14,16, AK_NPDIV},	// 15
	{{286,  1, 14, 11 },69,35,15,0, AK_NPMUL},	// 16
	
	{{  1, 13, 29, 11 }, 0,36,35,18, AK_BACKQUOTE}, // 17, row 2 start 
	{{ 31, 13, 14, 11 }, 1,37,17,19, AK_1},	// 18
	{{ 46, 13, 14, 11 }, 2,38,18,20, AK_2},	// 19
	{{ 61, 13, 14, 11 }, 3,39,19,21, AK_3},	// 20
	{{ 76, 13, 14, 11 }, 4,40,20,22, AK_4},	// 21
	{{ 91, 13, 14, 11 }, 5,41,21,23, AK_5},	// 22
	{{106, 13, 14, 11 }, 6,42,22,24, AK_6},	// 23
	{{121, 13, 14, 11 }, 7,43,23,25, AK_7},	// 24 
	{{136, 13, 14, 11 }, 8,44,24,26, AK_8},	// 25
	{{151, 13, 14, 11 }, 9,45,25,27, AK_9},	// 26
	{{166, 13, 14, 11 },10,46,26,28, AK_0},	// 27
	{{181, 13, 14, 11 },11,47,27,29, AK_MINUS},	// 28
	{{196, 13, 14, 11 },11,48,28,30, AK_EQUAL},	// 29
	{{211, 13, 14, 11 },12,49,29,31, AK_BACKSLASH},	// 30
	{{226, 13, 14, 11 },12,49,30,32, AK_BS},	// 31
	{{241, 13, 14, 11 },13,50,31,33, AK_NP7},	// 32
	{{256, 13, 14, 11 },14,51,32,34, AK_NP8},	// 33
	{{271, 13, 14, 11 },15,52,33,35, AK_NP9},	// 34
	{{286, 13, 14, 11 },16,53,34,17, AK_NPSUB},	// 35
	
	{{  1, 25, 29, 11 }, 17,54,53,37, AK_TAB}, // 36, row 3 start 
	{{ 31, 25, 14, 11 }, 18,55,36,38, AK_Q},	// 37
	{{ 46, 25, 14, 11 }, 19,56,37,39, AK_W},	// 38
	{{ 61, 25, 14, 11 }, 20,57,38,40, AK_E},	// 39
	{{ 76, 25, 14, 11 }, 21,58,39,41, AK_R},	// 40
	{{ 91, 25, 14, 11 }, 22,59,40,42, AK_T},	// 41
	{{106, 25, 14, 11 }, 23,60,41,43, AK_Y},	// 42
	{{121, 25, 14, 11 }, 24,61,42,44, AK_U},	// 43 
	{{136, 25, 14, 11 }, 25,62,43,45, AK_I},	// 44
	{{151, 25, 14, 11 }, 26,63,44,46, AK_O},	// 45
	{{166, 25, 14, 11 }, 27,64,45,47, AK_P},	// 46
	{{181, 25, 14, 11 }, 28,65,46,48, AK_LBRACKET},	// 47
	{{196, 25, 14, 11 }, 29,49,47,49, AK_RBRACKET},	// 48
	{{211, 25, 29, 23 }, 30,81,48,50, AK_RET},	// 49
	{{241, 25, 14, 11 }, 32,66,49,51, AK_NP4},	// 50
	{{256, 25, 14, 11 }, 33,67,50,52, AK_NP5},	// 51
	{{271, 25, 14, 11 }, 34,68,51,53, AK_NP6},	// 52
	{{286, 25, 14, 11 }, 35,69,52,36, AK_NPADD},	// 53
	
	{{  1, 37, 29, 11 }, 36,70,69,55, AK_CTRL}, // 54, row 4 start 
	{{ 31, 37, 14, 11 }, 37,70,54,56, AK_A},	// 55
	{{ 46, 37, 14, 11 }, 38,71,55,57, AK_S},	// 56
	{{ 61, 37, 14, 11 }, 39,72,56,58, AK_D},	// 57
	{{ 76, 37, 14, 11 }, 40,73,57,59, AK_F},	// 58
	{{ 91, 37, 14, 11 }, 41,74,58,60, AK_G},	// 59
	{{106, 37, 14, 11 }, 42,75,59,61, AK_H},	// 60
	{{121, 37, 14, 11 }, 43,76,60,62, AK_J},	// 61 
	{{136, 37, 14, 11 }, 44,77,61,63, AK_K},	// 62
	{{151, 37, 14, 11 }, 45,78,62,64, AK_L},	// 63
	{{166, 37, 14, 11 }, 46,79,63,65, AK_SEMICOLON},	// 64
	{{181, 37, 14, 11 }, 47,80,64,49, AK_QUOTE},	// 65
	{{241, 37, 14, 11 }, 50,83,49,67, AK_NP1},	// 66
	{{256, 37, 14, 11 }, 51,83,66,68, AK_NP2},	// 67
	{{271, 37, 14, 11 }, 52,84,67,69, AK_NP3},	// 68
	{{286, 37, 14, 34 }, 53,16,68,54, AK_ENT},	// 69
	
	{{  1, 49, 44, 11 }, 54,85,84,71, AK_LSH}, // 70, row 5 start 
	{{ 46, 49, 14, 11 }, 56,87,70,72, AK_Z},	// 71
	{{ 61, 49, 14, 11 }, 57,87,71,73, AK_X},	// 72
	{{ 76, 49, 14, 11 }, 58,87,72,74, AK_C},	// 73
	{{ 91, 49, 14, 11 }, 59,87,73,75, AK_V},	// 74
	{{106, 49, 14, 11 }, 60,87,74,76, AK_B},	// 75
	{{121, 49, 14, 11 }, 61,87,75,77, AK_N},	// 76 
	{{136, 49, 14, 11 }, 62,87,76,78, AK_M},	// 77
	{{151, 49, 14, 11 }, 63,87,77,79, AK_COMMA},	// 78
	{{166, 49, 14, 11 }, 64,87,78,80, AK_PERIOD},	// 79
	{{181, 49, 14, 11 }, 65,88,79,81, AK_SLASH},	// 80
	{{196, 49, 29, 11 }, 49,89,80,82, AK_RSH},	// 81
	{{226, 49, 14, 11 }, 49,91,81,83, AK_UP},	// 82
	{{241, 49, 29, 11 }, 66,92,82,84, AK_NP0},	// 83
	{{271, 49, 14, 11 }, 67,69,83,69, AK_NPDEL},	// 84
	
	{{  1, 61, 29, 11 }, 70,0,69,86, AK_LALT}, // 85, row 6 start 
	{{ 31, 61, 14, 11 }, 70,1,85,87, AK_LAMI},	// 86
	{{ 46, 61,134, 11 }, 71,2,86,88, AK_SPC},	// 87
	{{181, 61, 14, 11 }, 80,11,87,89, AK_RAMI},	// 88
	{{196, 61, 14, 11 }, 81,11,88,90, AK_RALT},	// 89
	{{211, 61, 14, 11 }, 81,12,89,91, AK_LF},	// 90
	{{226, 61, 14, 11 }, 82,12,90,92, AK_DN},	// 91 
	{{241, 61, 14, 11 }, 83,13,91,69, AK_RT},	// 92
	{{0, 0, 0, 0 }, 0,0,0,0, 0}, // 93
	{{0, 0, 0, 0 }, 0,0,0,0, 0}, // 94
};

//UK KEYBOARD
static t_vkbd_rect vkbd_rect_UK[]= 
{
	{{  1,  1, 29, 11 },85,17,16, 1, AK_ESC}, // 0, row 1 start 
	{{ 31,  1, 14, 11 },86,18, 0, 2, AK_F1},	// 1
	{{ 46,  1, 14, 11 },87,19, 1, 3, AK_F2},	// 2
	{{ 61,  1, 14, 11 },87,20, 2, 4, AK_F3},	// 3
	{{ 76,  1, 14, 11 },87,21, 3, 5, AK_F4},	// 4
	{{ 91,  1, 14, 11 },87,22, 4, 6, AK_F5},	// 5 
	{{106,  1, 14, 11 },87,23, 5, 7, AK_F6},	// 6
	{{121,  1, 14, 11 },87,24, 6, 8, AK_F7},	// 7 
	{{136,  1, 14, 11 },87,25, 7, 9, AK_F8},	// 8 
	{{151,  1, 14, 11 },87,26, 8,10, AK_F9},	// 9
	{{166,  1, 14, 11 },87,27, 9,11, AK_F10},	// 10
	{{181,  1, 29, 11 },88,28,10,12, AK_DEL},	// 11
	{{211,  1, 29, 11 },90,30,11,13, AK_HELP},	// 12
	{{241,  1, 14, 11 },92,32,12,14, AK_NPLPAREN},	// 13
	{{256,  1, 14, 11 },69,33,13,15, AK_NPRPAREN},	// 14
	{{271,  1, 14, 11 },69,34,14,16, AK_NPDIV},	// 15
	{{286,  1, 14, 11 },69,35,15,0, AK_NPMUL},	// 16
	
	{{  1, 13, 29, 11 }, 0,36,35,18, AK_BACKQUOTE}, // 17, row 2 start 
	{{ 31, 13, 14, 11 }, 1,37,17,19, AK_1},	// 18
	{{ 46, 13, 14, 11 }, 2,38,18,20, AK_2},	// 19
	{{ 61, 13, 14, 11 }, 3,39,19,21, AK_3},	// 20
	{{ 76, 13, 14, 11 }, 4,40,20,22, AK_4},	// 21
	{{ 91, 13, 14, 11 }, 5,41,21,23, AK_5},	// 22
	{{106, 13, 14, 11 }, 6,42,22,24, AK_6},	// 23
	{{121, 13, 14, 11 }, 7,43,23,25, AK_7},	// 24 
	{{136, 13, 14, 11 }, 8,44,24,26, AK_8},	// 25
	{{151, 13, 14, 11 }, 9,45,25,27, AK_9},	// 26
	{{166, 13, 14, 11 },10,46,26,28, AK_0},	// 27
	{{181, 13, 14, 11 },11,47,27,29, AK_MINUS},	// 28
	{{196, 13, 14, 11 },11,48,28,30, AK_EQUAL},	// 29
	{{211, 13, 14, 11 },12,49,29,31, AK_BACKSLASH},	// 30
	{{226, 13, 14, 11 },12,49,30,32, AK_BS},	// 31
	{{241, 13, 14, 11 },13,50,31,33, AK_NP7},	// 32
	{{256, 13, 14, 11 },14,51,32,34, AK_NP8},	// 33
	{{271, 13, 14, 11 },15,52,33,35, AK_NP9},	// 34
	{{286, 13, 14, 11 },16,53,34,17, AK_NPSUB},	// 35
	
	{{  1, 25, 29, 11 }, 17,54,53,37, AK_TAB}, // 36, row 3 start 
	{{ 31, 25, 14, 11 }, 18,55,36,38, AK_Q},	// 37
	{{ 46, 25, 14, 11 }, 19,56,37,39, AK_W},	// 38
	{{ 61, 25, 14, 11 }, 20,57,38,40, AK_E},	// 39
	{{ 76, 25, 14, 11 }, 21,58,39,41, AK_R},	// 40
	{{ 91, 25, 14, 11 }, 22,59,40,42, AK_T},	// 41
	{{106, 25, 14, 11 }, 23,60,41,43, AK_Y},	// 42
	{{121, 25, 14, 11 }, 24,61,42,44, AK_U},	// 43 
	{{136, 25, 14, 11 }, 25,62,43,45, AK_I},	// 44
	{{151, 25, 14, 11 }, 26,63,44,46, AK_O},	// 45
	{{166, 25, 14, 11 }, 27,64,45,47, AK_P},	// 46
	{{181, 25, 14, 11 }, 28,65,46,48, AK_LBRACKET},	// 47
	{{196, 25, 14, 11 }, 29,49,47,49, AK_RBRACKET},	// 48
	{{211, 25, 29, 23 }, 30,81,48,50, AK_RET},	// 49
	{{241, 25, 14, 11 }, 32,66,49,51, AK_NP4},	// 50
	{{256, 25, 14, 11 }, 33,67,50,52, AK_NP5},	// 51
	{{271, 25, 14, 11 }, 34,68,51,53, AK_NP6},	// 52
	{{286, 25, 14, 11 }, 35,69,52,36, AK_NPADD},	// 53
	
	{{  1, 37, 29, 11 }, 36,70,69,55, AK_CTRL}, // 54, row 4 start 
	{{ 31, 37, 14, 11 }, 37,93,54,56, AK_A},	// 55 *
	{{ 46, 37, 14, 11 }, 38,71,55,57, AK_S},	// 56
	{{ 61, 37, 14, 11 }, 39,72,56,58, AK_D},	// 57
	{{ 76, 37, 14, 11 }, 40,73,57,59, AK_F},	// 58
	{{ 91, 37, 14, 11 }, 41,74,58,60, AK_G},	// 59
	{{106, 37, 14, 11 }, 42,75,59,61, AK_H},	// 60
	{{121, 37, 14, 11 }, 43,76,60,62, AK_J},	// 61 
	{{136, 37, 14, 11 }, 44,77,61,63, AK_K},	// 62
	{{151, 37, 14, 11 }, 45,78,62,64, AK_L},	// 63
	{{166, 37, 14, 11 }, 46,79,63,65, AK_SEMICOLON},	// 64
	{{181, 37, 14, 11 }, 47,80,64,49, AK_QUOTE},	// 65
	{{241, 37, 14, 11 }, 50,83,49,67, AK_NP1},	// 66
	{{256, 37, 14, 11 }, 51,83,66,68, AK_NP2},	// 67
	{{271, 37, 14, 11 }, 52,84,67,69, AK_NP3},	// 68
	{{286, 37, 14, 34 }, 53,16,68,54, AK_ENT},	// 69
	
	{{  1, 49, 29, 11 }, 54,85,84,93, AK_LSH}, // 70, row 5 start * 
	{{ 46, 49, 14, 11 }, 56,87,93,72, AK_Z},	// 71 *
	{{ 61, 49, 14, 11 }, 57,87,71,73, AK_X},	// 72
	{{ 76, 49, 14, 11 }, 58,87,72,74, AK_C},	// 73
	{{ 91, 49, 14, 11 }, 59,87,73,75, AK_V},	// 74
	{{106, 49, 14, 11 }, 60,87,74,76, AK_B},	// 75
	{{121, 49, 14, 11 }, 61,87,75,77, AK_N},	// 76 
	{{136, 49, 14, 11 }, 62,87,76,78, AK_M},	// 77
	{{151, 49, 14, 11 }, 63,87,77,79, AK_COMMA},	// 78
	{{166, 49, 14, 11 }, 64,87,78,80, AK_PERIOD},	// 79
	{{181, 49, 14, 11 }, 65,88,79,81, AK_SLASH},	// 80
	{{196, 49, 29, 11 }, 49,89,80,82, AK_RSH},	// 81
	{{226, 49, 14, 11 }, 49,91,81,83, AK_UP},	// 82
	{{241, 49, 29, 11 }, 66,92,82,84, AK_NP0},	// 83
	{{271, 49, 14, 11 }, 67,69,83,69, AK_NPDEL},	// 84
	
	{{  1, 61, 29, 11 }, 70,0,69,86, AK_LALT}, // 85, row 6 start 
	{{ 31, 61, 14, 11 }, 93,1,85,87, AK_LAMI},	// 86 *
	{{ 46, 61,134, 11 }, 71,2,86,88, AK_SPC},	// 87
	{{181, 61, 14, 11 }, 80,11,87,89, AK_RAMI},	// 88
	{{196, 61, 14, 11 }, 81,11,88,90, AK_RALT},	// 89
	{{211, 61, 14, 11 }, 81,12,89,91, AK_LF},	// 90
	{{226, 61, 14, 11 }, 82,12,90,92, AK_DN},	// 91 
	{{241, 61, 14, 11 }, 83,13,91,69, AK_RT},	// 92
	// UK extra keys
	{{31, 49, 14, 11 }, 55,86,70,71, AK_LTGT},	// 93	*
	{{0, 0, 0, 0 }, 0,0,0,0, 0}, // 94
};

//GERMAN KEYBOARD
static t_vkbd_rect vkbd_rect_GER[]= 
{
	{{  1,  1, 29, 11 },85,17,16, 1, AK_ESC}, // 0, row 1 start 
	{{ 31,  1, 14, 11 },86,18, 0, 2, AK_F1},	// 1
	{{ 46,  1, 14, 11 },87,19, 1, 3, AK_F2},	// 2
	{{ 61,  1, 14, 11 },87,20, 2, 4, AK_F3},	// 3
	{{ 76,  1, 14, 11 },87,21, 3, 5, AK_F4},	// 4
	{{ 91,  1, 14, 11 },87,22, 4, 6, AK_F5},	// 5 
	{{106,  1, 14, 11 },87,23, 5, 7, AK_F6},	// 6
	{{121,  1, 14, 11 },87,24, 6, 8, AK_F7},	// 7 
	{{136,  1, 14, 11 },87,25, 7, 9, AK_F8},	// 8 
	{{151,  1, 14, 11 },87,26, 8,10, AK_F9},	// 9
	{{166,  1, 14, 11 },87,27, 9,11, AK_F10},	// 10
	{{181,  1, 29, 11 },88,28,10,12, AK_DEL},	// 11
	{{211,  1, 29, 11 },90,30,11,13, AK_HELP},	// 12
	{{241,  1, 14, 11 },92,32,12,14, AK_NPLPAREN},	// 13
	{{256,  1, 14, 11 },69,33,13,15, AK_NPRPAREN},	// 14
	{{271,  1, 14, 11 },69,34,14,16, AK_NPDIV},	// 15
	{{286,  1, 14, 11 },69,35,15,0, AK_NPMUL},	// 16
	
	{{  1, 13, 29, 11 }, 0,36,35,18, AK_BACKQUOTE}, // 17, row 2 start 
	{{ 31, 13, 14, 11 }, 1,37,17,19, AK_1},	// 18
	{{ 46, 13, 14, 11 }, 2,38,18,20, AK_2},	// 19
	{{ 61, 13, 14, 11 }, 3,39,19,21, AK_3},	// 20
	{{ 76, 13, 14, 11 }, 4,40,20,22, AK_4},	// 21
	{{ 91, 13, 14, 11 }, 5,41,21,23, AK_5},	// 22
	{{106, 13, 14, 11 }, 6,42,22,24, AK_6},	// 23
	{{121, 13, 14, 11 }, 7,43,23,25, AK_7},	// 24 
	{{136, 13, 14, 11 }, 8,44,24,26, AK_8},	// 25
	{{151, 13, 14, 11 }, 9,45,25,27, AK_9},	// 26
	{{166, 13, 14, 11 },10,46,26,28, AK_0},	// 27
	{{181, 13, 14, 11 },11,47,27,29, AK_MINUS},	// 28
	{{196, 13, 14, 11 },11,48,28,30, AK_EQUAL},	// 29
	{{211, 13, 14, 11 },12,49,29,31, AK_BACKSLASH},	// 30
	{{226, 13, 14, 11 },12,49,30,32, AK_BS},	// 31
	{{241, 13, 14, 11 },13,50,31,33, AK_NP7},	// 32
	{{256, 13, 14, 11 },14,51,32,34, AK_NP8},	// 33
	{{271, 13, 14, 11 },15,52,33,35, AK_NP9},	// 34
	{{286, 13, 14, 11 },16,53,34,17, AK_NPSUB},	// 35
	
	{{  1, 25, 29, 11 }, 17,54,53,37, AK_TAB}, // 36, row 3 start 
	{{ 31, 25, 14, 11 }, 18,55,36,38, AK_Q},	// 37
	{{ 46, 25, 14, 11 }, 19,56,37,39, AK_W},	// 38
	{{ 61, 25, 14, 11 }, 20,57,38,40, AK_E},	// 39
	{{ 76, 25, 14, 11 }, 21,58,39,41, AK_R},	// 40
	{{ 91, 25, 14, 11 }, 22,59,40,42, AK_T},	// 41
	{{106, 25, 14, 11 }, 23,60,41,43, AK_Y},	// 42
	{{121, 25, 14, 11 }, 24,61,42,44, AK_U},	// 43 
	{{136, 25, 14, 11 }, 25,62,43,45, AK_I},	// 44
	{{151, 25, 14, 11 }, 26,63,44,46, AK_O},	// 45
	{{166, 25, 14, 11 }, 27,64,45,47, AK_P},	// 46
	{{181, 25, 14, 11 }, 28,65,46,48, AK_LBRACKET},	// 47
	{{196, 25, 14, 11 }, 29,94,47,49, AK_RBRACKET},	// 48 *
	{{211, 25, 29, 23 }, 30,81,48,50, AK_RET},	// 49
	{{241, 25, 14, 11 }, 32,66,49,51, AK_NP4},	// 50
	{{256, 25, 14, 11 }, 33,67,50,52, AK_NP5},	// 51
	{{271, 25, 14, 11 }, 34,68,51,53, AK_NP6},	// 52
	{{286, 25, 14, 11 }, 35,69,52,36, AK_NPADD},	// 53
	
	{{  1, 37, 29, 11 }, 36,70,69,55, AK_CTRL}, // 54, row 4 start 
	{{ 31, 37, 14, 11 }, 37,93,54,56, AK_A},	// 55 *
	{{ 46, 37, 14, 11 }, 38,71,55,57, AK_S},	// 56
	{{ 61, 37, 14, 11 }, 39,72,56,58, AK_D},	// 57
	{{ 76, 37, 14, 11 }, 40,73,57,59, AK_F},	// 58
	{{ 91, 37, 14, 11 }, 41,74,58,60, AK_G},	// 59
	{{106, 37, 14, 11 }, 42,75,59,61, AK_H},	// 60
	{{121, 37, 14, 11 }, 43,76,60,62, AK_J},	// 61 
	{{136, 37, 14, 11 }, 44,77,61,63, AK_K},	// 62
	{{151, 37, 14, 11 }, 45,78,62,64, AK_L},	// 63
	{{166, 37, 14, 11 }, 46,79,63,65, AK_SEMICOLON},	// 64
	{{181, 37, 14, 11 }, 47,80,64,94, AK_QUOTE},	// 65 *
	{{241, 37, 14, 11 }, 50,83,49,67, AK_NP1},	// 66
	{{256, 37, 14, 11 }, 51,83,66,68, AK_NP2},	// 67
	{{271, 37, 14, 11 }, 52,84,67,69, AK_NP3},	// 68
	{{286, 37, 14, 34 }, 53,16,68,54, AK_ENT},	// 69
	
	{{  1, 49, 29, 11 }, 54,85,84,93, AK_LSH}, // 70, row 5 start * 
	{{ 46, 49, 14, 11 }, 56,87,93,72, AK_Z},	// 71 *
	{{ 61, 49, 14, 11 }, 57,87,71,73, AK_X},	// 72
	{{ 76, 49, 14, 11 }, 58,87,72,74, AK_C},	// 73
	{{ 91, 49, 14, 11 }, 59,87,73,75, AK_V},	// 74
	{{106, 49, 14, 11 }, 60,87,74,76, AK_B},	// 75
	{{121, 49, 14, 11 }, 61,87,75,77, AK_N},	// 76 
	{{136, 49, 14, 11 }, 62,87,76,78, AK_M},	// 77
	{{151, 49, 14, 11 }, 63,87,77,79, AK_COMMA},	// 78
	{{166, 49, 14, 11 }, 64,87,78,80, AK_PERIOD},	// 79
	{{181, 49, 14, 11 }, 65,88,79,81, AK_SLASH},	// 80
	{{196, 49, 29, 11 }, 49,89,80,82, AK_RSH},	// 81
	{{226, 49, 14, 11 }, 49,91,81,83, AK_UP},	// 82
	{{241, 49, 29, 11 }, 66,92,82,84, AK_NP0},	// 83
	{{271, 49, 14, 11 }, 67,69,83,69, AK_NPDEL},	// 84
	
	{{  1, 61, 29, 11 }, 70,0,69,86, AK_LALT}, // 85, row 6 start 
	{{ 31, 61, 14, 11 }, 93,1,85,87, AK_LAMI},	// 86 *
	{{ 46, 61,134, 11 }, 71,2,86,88, AK_SPC},	// 87
	{{181, 61, 14, 11 }, 80,11,87,89, AK_RAMI},	// 88
	{{196, 61, 14, 11 }, 81,11,88,90, AK_RALT},	// 89
	{{211, 61, 14, 11 }, 81,12,89,91, AK_LF},	// 90
	{{226, 61, 14, 11 }, 82,12,90,92, AK_DN},	// 91 
	{{241, 61, 14, 11 }, 83,13,91,69, AK_RT},	// 92	
	//German extra keys
	{{31, 49, 14, 11 }, 55,86,70,71, AK_LTGT},	// 93	*
	{{196, 37, 14, 11 }, 48,81,65,49, AK_NUMBERSIGN}, // 94 *	
};

//FRENCH KEYBOARD
static t_vkbd_rect vkbd_rect_FR[]= 
{
	{{  1,  1, 29, 11 },85,17,16, 1, AK_ESC}, // 0, row 1 start 
	{{ 31,  1, 14, 11 },86,18, 0, 2, AK_F1},	// 1
	{{ 46,  1, 14, 11 },87,19, 1, 3, AK_F2},	// 2
	{{ 61,  1, 14, 11 },87,20, 2, 4, AK_F3},	// 3
	{{ 76,  1, 14, 11 },87,21, 3, 5, AK_F4},	// 4
	{{ 91,  1, 14, 11 },87,22, 4, 6, AK_F5},	// 5 
	{{106,  1, 14, 11 },87,23, 5, 7, AK_F6},	// 6
	{{121,  1, 14, 11 },87,24, 6, 8, AK_F7},	// 7 
	{{136,  1, 14, 11 },87,25, 7, 9, AK_F8},	// 8 
	{{151,  1, 14, 11 },87,26, 8,10, AK_F9},	// 9
	{{166,  1, 14, 11 },87,27, 9,11, AK_F10},	// 10
	{{181,  1, 29, 11 },88,28,10,12, AK_DEL},	// 11
	{{211,  1, 29, 11 },90,30,11,13, AK_HELP},	// 12
	{{241,  1, 14, 11 },92,32,12,14, AK_NPLPAREN},	// 13
	{{256,  1, 14, 11 },69,33,13,15, AK_NPRPAREN},	// 14
	{{271,  1, 14, 11 },69,34,14,16, AK_NPDIV},	// 15
	{{286,  1, 14, 11 },69,35,15,0, AK_NPMUL},	// 16
	
	{{  1, 13, 29, 11 }, 0,36,35,18, AK_BACKQUOTE}, // 17, row 2 start 
	{{ 31, 13, 14, 11 }, 1,37,17,19, AK_1},	// 18
	{{ 46, 13, 14, 11 }, 2,38,18,20, AK_2},	// 19
	{{ 61, 13, 14, 11 }, 3,39,19,21, AK_3},	// 20
	{{ 76, 13, 14, 11 }, 4,40,20,22, AK_4},	// 21
	{{ 91, 13, 14, 11 }, 5,41,21,23, AK_5},	// 22
	{{106, 13, 14, 11 }, 6,42,22,24, AK_6},	// 23
	{{121, 13, 14, 11 }, 7,43,23,25, AK_7},	// 24 
	{{136, 13, 14, 11 }, 8,44,24,26, AK_8},	// 25
	{{151, 13, 14, 11 }, 9,45,25,27, AK_9},	// 26
	{{166, 13, 14, 11 },10,46,26,28, AK_0},	// 27
	{{181, 13, 14, 11 },11,47,27,29, AK_MINUS},	// 28
	{{196, 13, 14, 11 },11,48,28,30, AK_EQUAL},	// 29
	{{211, 13, 14, 11 },12,49,29,31, AK_BACKSLASH},	// 30
	{{226, 13, 14, 11 },12,49,30,32, AK_BS},	// 31
	{{241, 13, 14, 11 },13,50,31,33, AK_NP7},	// 32
	{{256, 13, 14, 11 },14,51,32,34, AK_NP8},	// 33
	{{271, 13, 14, 11 },15,52,33,35, AK_NP9},	// 34
	{{286, 13, 14, 11 },16,53,34,17, AK_NPSUB},	// 35
	
	{{  1, 25, 29, 11 }, 17,54,53,37, AK_TAB}, // 36, row 3 start 
	{{ 31, 25, 14, 11 }, 18,55,36,38, AK_Q},	// 37
	{{ 46, 25, 14, 11 }, 19,56,37,39, AK_W},	// 38
	{{ 61, 25, 14, 11 }, 20,57,38,40, AK_E},	// 39
	{{ 76, 25, 14, 11 }, 21,58,39,41, AK_R},	// 40
	{{ 91, 25, 14, 11 }, 22,59,40,42, AK_T},	// 41
	{{106, 25, 14, 11 }, 23,60,41,43, AK_Y},	// 42
	{{121, 25, 14, 11 }, 24,61,42,44, AK_U},	// 43 
	{{136, 25, 14, 11 }, 25,62,43,45, AK_I},	// 44
	{{151, 25, 14, 11 }, 26,63,44,46, AK_O},	// 45
	{{166, 25, 14, 11 }, 27,64,45,47, AK_P},	// 46
	{{181, 25, 14, 11 }, 28,65,46,48, AK_LBRACKET},	// 47
	{{196, 25, 14, 11 }, 29,94,47,49, AK_RBRACKET},	// 48 *
	{{211, 25, 29, 23 }, 30,81,48,50, AK_RET},	// 49
	{{241, 25, 14, 11 }, 32,66,49,51, AK_NP4},	// 50
	{{256, 25, 14, 11 }, 33,67,50,52, AK_NP5},	// 51
	{{271, 25, 14, 11 }, 34,68,51,53, AK_NP6},	// 52
	{{286, 25, 14, 11 }, 35,69,52,36, AK_NPADD},	// 53
	
	{{  1, 37, 29, 11 }, 36,70,69,55, AK_CTRL}, // 54, row 4 start 
	{{ 31, 37, 14, 11 }, 37,93,54,56, AK_A},	// 55 *
	{{ 46, 37, 14, 11 }, 38,71,55,57, AK_S},	// 56
	{{ 61, 37, 14, 11 }, 39,72,56,58, AK_D},	// 57
	{{ 76, 37, 14, 11 }, 40,73,57,59, AK_F},	// 58
	{{ 91, 37, 14, 11 }, 41,74,58,60, AK_G},	// 59
	{{106, 37, 14, 11 }, 42,75,59,61, AK_H},	// 60
	{{121, 37, 14, 11 }, 43,76,60,62, AK_J},	// 61 
	{{136, 37, 14, 11 }, 44,77,61,63, AK_K},	// 62
	{{151, 37, 14, 11 }, 45,78,62,64, AK_L},	// 63
	{{166, 37, 14, 11 }, 46,79,63,65, AK_SEMICOLON},	// 64
	{{181, 37, 14, 11 }, 47,80,64,94, AK_QUOTE},	// 65 *
	{{241, 37, 14, 11 }, 50,83,49,67, AK_NP1},	// 66
	{{256, 37, 14, 11 }, 51,83,66,68, AK_NP2},	// 67
	{{271, 37, 14, 11 }, 52,84,67,69, AK_NP3},	// 68
	{{286, 37, 14, 34 }, 53,16,68,54, AK_ENT},	// 69
	
	{{  1, 49, 29, 11 }, 54,85,84,93, AK_LSH}, // 70, row 5 start * 
	{{ 46, 49, 14, 11 }, 56,87,93,72, AK_Z},	// 71 *
	{{ 61, 49, 14, 11 }, 57,87,71,73, AK_X},	// 72
	{{ 76, 49, 14, 11 }, 58,87,72,74, AK_C},	// 73
	{{ 91, 49, 14, 11 }, 59,87,73,75, AK_V},	// 74
	{{106, 49, 14, 11 }, 60,87,74,76, AK_B},	// 75
	{{121, 49, 14, 11 }, 61,87,75,77, AK_N},	// 76 
	{{136, 49, 14, 11 }, 62,87,76,78, AK_M},	// 77
	{{151, 49, 14, 11 }, 63,87,77,79, AK_COMMA},	// 78
	{{166, 49, 14, 11 }, 64,87,78,80, AK_PERIOD},	// 79
	{{181, 49, 14, 11 }, 65,88,79,81, AK_SLASH},	// 80
	{{196, 49, 29, 11 }, 49,89,80,82, AK_RSH},	// 81
	{{226, 49, 14, 11 }, 49,91,81,83, AK_UP},	// 82
	{{241, 49, 29, 11 }, 66,92,82,84, AK_NP0},	// 83
	{{271, 49, 14, 11 }, 67,69,83,69, AK_NPDEL},	// 84
	
	{{  1, 61, 29, 11 }, 70,0,69,86, AK_LALT}, // 85, row 6 start 
	{{ 31, 61, 14, 11 }, 93,1,85,87, AK_LAMI},	// 86 *
	{{ 46, 61,134, 11 }, 71,2,86,88, AK_SPC},	// 87
	{{181, 61, 14, 11 }, 80,11,87,89, AK_RAMI},	// 88
	{{196, 61, 14, 11 }, 81,11,88,90, AK_RALT},	// 89
	{{211, 61, 14, 11 }, 81,12,89,91, AK_LF},	// 90
	{{226, 61, 14, 11 }, 82,12,90,92, AK_DN},	// 91 
	{{241, 61, 14, 11 }, 83,13,91,69, AK_RT},	// 92	
	//French extra keys
	{{31, 49, 14, 11 }, 55,86,70,71, AK_LTGT},	// 93	*
	{{196, 37, 14, 11 }, 48,81,65,49, AK_NUMBERSIGN}, // 94 *	
};

#ifdef __PSP2__
typedef struct {
	const char *model_name;
	Uint8 chassis_r, chassis_g, chassis_b;
	Uint8 chassis_hi_r, chassis_hi_g, chassis_hi_b;
	Uint8 chassis_lo_r, chassis_lo_g, chassis_lo_b;
	Uint8 well_r, well_g, well_b;
	Uint8 hdr_txt_r, hdr_txt_g, hdr_txt_b;
	Uint8 alpha_r, alpha_g, alpha_b;
	Uint8 alpha_hi_r, alpha_hi_g, alpha_hi_b;
	Uint8 alpha_lo_r, alpha_lo_g, alpha_lo_b;
	Uint8 alpha_txt_r, alpha_txt_g, alpha_txt_b;
	Uint8 mod_r, mod_g, mod_b;
	Uint8 mod_hi_r, mod_hi_g, mod_hi_b;
	Uint8 mod_lo_r, mod_lo_g, mod_lo_b;
	Uint8 mod_txt_r, mod_txt_g, mod_txt_b;
	Uint8 accent_r, accent_g, accent_b;
	Uint8 accent2_r, accent2_g, accent2_b;
	Uint8 pwr_r, pwr_g, pwr_b;
	Uint8 led_r, led_g, led_b;
	Uint8 hint_r, hint_g, hint_b;
} VitaVkbdTheme;

static const VitaVkbdTheme s_vkbd_themes[4] = {
	{
		"COMMODORE AMIGA 500",
		204, 194, 173,  232, 223, 204,  112, 102, 86,
		78, 72, 62,     34, 30, 26,
		241, 234, 218,  253, 249, 240,  166, 154, 134,  30, 28, 24,
		156, 146, 130,  188, 178, 160,  98, 90, 78,   250, 246, 236,
		216, 36, 30,    0, 136, 204,
		235, 52, 42,    42, 230, 98,    150, 82, 36
	},
	{
		"AMIGA 1200 AGA",
		220, 220, 215,  244, 244, 240,  104, 108, 114,
		84, 88, 94,     28, 32, 38,
		248, 247, 242,  255, 255, 255,  176, 176, 172,  24, 26, 30,
		164, 168, 172,  196, 200, 204,  104, 108, 114,  252, 252, 254,
		220, 44, 38,    0, 124, 196,
		48, 230, 110,   48, 230, 110,   36, 98, 176
	},
	{
		"WORKBENCH 1.3",
		0, 82, 165,     64, 148, 228,   0, 44, 96,
		0, 32, 74,      255, 255, 255,
		244, 248, 255,  255, 255, 255,  118, 152, 196,  0, 40, 96,
		255, 136, 0,    255, 184, 76,   168, 76, 0,     255, 252, 245,
		255, 136, 0,    255, 255, 255,
		255, 136, 0,    255, 186, 40,   0, 102, 184
	},
	{
		"COMMODORE CDTV",
		38, 42, 50,     76, 82, 94,     16, 18, 22,
		14, 16, 20,     214, 222, 236,
		62, 68, 78,     92, 100, 114,   28, 32, 38,     238, 242, 248,
		88, 95, 108,    122, 130, 146,  42, 46, 54,     250, 250, 255,
		229, 37, 33,    0, 136, 204,
		235, 45, 40,    42, 225, 105,   148, 172, 204
	}
};

enum {
	VKBD_ICON_NONE = 0,
	VKBD_ICON_LAMI,
	VKBD_ICON_RAMI,
	VKBD_ICON_SHIFT,
	VKBD_ICON_RETURN,
	VKBD_ICON_TAB,
	VKBD_ICON_BS,
	VKBD_ICON_UP,
	VKBD_ICON_DOWN,
	VKBD_ICON_LEFT,
	VKBD_ICON_RIGHT,
	VKBD_ICON_ENTER
};

static void vkbd_fill(SDL_Surface *surf, int x, int y, int w, int h, Uint32 col)
{
	if (!surf || w <= 0 || h <= 0) return;
	SDL_Rect r = { (Sint16)x, (Sint16)y, (Uint16)w, (Uint16)h };
	SDL_FillRect(surf, &r, col);
}

static void vkbd_outline(SDL_Surface *surf, int x, int y, int w, int h, int t, Uint32 col)
{
	if (!surf || w <= 0 || h <= 0 || t <= 0) return;
	vkbd_fill(surf, x, y, w, t, col);
	vkbd_fill(surf, x, y + h - t, w, t, col);
	vkbd_fill(surf, x, y, t, h, col);
	vkbd_fill(surf, x + w - t, y, t, h, col);
}

static void vkbd_glyph_5x7(unsigned char ch, Uint8 rows[7])
{
	if (ch >= 'a' && ch <= 'z') ch = (unsigned char)(ch - 'a' + 'A');
	static const Uint8 s_digits[10][7] = {
		{0x0E,0x11,0x13,0x15,0x19,0x11,0x0E},
		{0x04,0x0C,0x04,0x04,0x04,0x04,0x0E},
		{0x0E,0x11,0x01,0x06,0x08,0x10,0x1F},
		{0x0E,0x11,0x01,0x06,0x01,0x11,0x0E},
		{0x02,0x06,0x0A,0x12,0x1F,0x02,0x02},
		{0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E},
		{0x06,0x08,0x10,0x1E,0x11,0x11,0x0E},
		{0x1F,0x01,0x02,0x04,0x08,0x08,0x08},
		{0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E},
		{0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}
	};
	static const Uint8 s_alpha[26][7] = {
		{0x0E,0x11,0x11,0x1F,0x11,0x11,0x11},
		{0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E},
		{0x0E,0x11,0x10,0x10,0x10,0x11,0x0E},
		{0x1C,0x12,0x11,0x11,0x11,0x12,0x1C},
		{0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F},
		{0x1F,0x10,0x10,0x1E,0x10,0x10,0x10},
		{0x0E,0x11,0x10,0x13,0x11,0x11,0x0F},
		{0x11,0x11,0x11,0x1F,0x11,0x11,0x11},
		{0x0E,0x04,0x04,0x04,0x04,0x04,0x0E},
		{0x07,0x02,0x02,0x02,0x02,0x12,0x0C},
		{0x11,0x12,0x14,0x18,0x14,0x12,0x11},
		{0x10,0x10,0x10,0x10,0x10,0x10,0x1F},
		{0x11,0x1B,0x15,0x15,0x11,0x11,0x11},
		{0x11,0x19,0x15,0x13,0x11,0x11,0x11},
		{0x0E,0x11,0x11,0x11,0x11,0x11,0x0E},
		{0x1E,0x11,0x11,0x1E,0x10,0x10,0x10},
		{0x0E,0x11,0x11,0x11,0x15,0x12,0x0D},
		{0x1E,0x11,0x11,0x1E,0x14,0x12,0x11},
		{0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E},
		{0x1F,0x04,0x04,0x04,0x04,0x04,0x04},
		{0x11,0x11,0x11,0x11,0x11,0x11,0x0E},
		{0x11,0x11,0x11,0x11,0x11,0x0A,0x04},
		{0x11,0x11,0x11,0x15,0x15,0x1B,0x11},
		{0x11,0x11,0x0A,0x04,0x0A,0x11,0x11},
		{0x11,0x11,0x0A,0x04,0x04,0x04,0x04},
		{0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}
	};
	if (ch >= '0' && ch <= '9') {
		memcpy(rows, s_digits[ch - '0'], 7);
		return;
	}
	if (ch >= 'A' && ch <= 'Z') {
		memcpy(rows, s_alpha[ch - 'A'], 7);
		return;
	}
	memset(rows, 0, 7);
	switch (ch) {
		case '!': { const Uint8 g[7]={0x04,0x04,0x04,0x04,0x04,0x00,0x04}; memcpy(rows,g,7); break; }
		case '"': { const Uint8 g[7]={0x0A,0x0A,0x0A,0x00,0x00,0x00,0x00}; memcpy(rows,g,7); break; }
		case '#': { const Uint8 g[7]={0x0A,0x0A,0x1F,0x0A,0x1F,0x0A,0x0A}; memcpy(rows,g,7); break; }
		case '$': { const Uint8 g[7]={0x04,0x0F,0x14,0x0E,0x05,0x1E,0x04}; memcpy(rows,g,7); break; }
		case '%': { const Uint8 g[7]={0x18,0x19,0x02,0x04,0x08,0x13,0x03}; memcpy(rows,g,7); break; }
		case '&': { const Uint8 g[7]={0x0C,0x12,0x14,0x08,0x15,0x12,0x0D}; memcpy(rows,g,7); break; }
		case '\'': { const Uint8 g[7]={0x04,0x04,0x08,0x00,0x00,0x00,0x00}; memcpy(rows,g,7); break; }
		case '(': { const Uint8 g[7]={0x02,0x04,0x08,0x08,0x08,0x04,0x02}; memcpy(rows,g,7); break; }
		case ')': { const Uint8 g[7]={0x08,0x04,0x02,0x02,0x02,0x04,0x08}; memcpy(rows,g,7); break; }
		case '*': { const Uint8 g[7]={0x00,0x04,0x15,0x0E,0x15,0x04,0x00}; memcpy(rows,g,7); break; }
		case '+': { const Uint8 g[7]={0x00,0x04,0x04,0x1F,0x04,0x04,0x00}; memcpy(rows,g,7); break; }
		case ',': { const Uint8 g[7]={0x00,0x00,0x00,0x00,0x04,0x04,0x08}; memcpy(rows,g,7); break; }
		case '-': { const Uint8 g[7]={0x00,0x00,0x00,0x1F,0x00,0x00,0x00}; memcpy(rows,g,7); break; }
		case '.': { const Uint8 g[7]={0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}; memcpy(rows,g,7); break; }
		case '/': { const Uint8 g[7]={0x01,0x02,0x02,0x04,0x08,0x08,0x10}; memcpy(rows,g,7); break; }
		case ':': { const Uint8 g[7]={0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00}; memcpy(rows,g,7); break; }
		case ';': { const Uint8 g[7]={0x00,0x0C,0x0C,0x00,0x04,0x04,0x08}; memcpy(rows,g,7); break; }
		case '<': { const Uint8 g[7]={0x02,0x04,0x08,0x10,0x08,0x04,0x02}; memcpy(rows,g,7); break; }
		case '=': { const Uint8 g[7]={0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}; memcpy(rows,g,7); break; }
		case '>': { const Uint8 g[7]={0x08,0x04,0x02,0x01,0x02,0x04,0x08}; memcpy(rows,g,7); break; }
		case '?': { const Uint8 g[7]={0x0E,0x11,0x01,0x06,0x04,0x00,0x04}; memcpy(rows,g,7); break; }
		case '@': { const Uint8 g[7]={0x0E,0x11,0x17,0x15,0x17,0x10,0x0E}; memcpy(rows,g,7); break; }
		case '[': { const Uint8 g[7]={0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}; memcpy(rows,g,7); break; }
		case '\\': { const Uint8 g[7]={0x10,0x08,0x08,0x04,0x02,0x02,0x01}; memcpy(rows,g,7); break; }
		case ']': { const Uint8 g[7]={0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}; memcpy(rows,g,7); break; }
		case '^': { const Uint8 g[7]={0x04,0x0A,0x11,0x00,0x00,0x00,0x00}; memcpy(rows,g,7); break; }
		case '_': { const Uint8 g[7]={0x00,0x00,0x00,0x00,0x00,0x00,0x1F}; memcpy(rows,g,7); break; }
		case '`': { const Uint8 g[7]={0x08,0x04,0x02,0x00,0x00,0x00,0x00}; memcpy(rows,g,7); break; }
		case '{': { const Uint8 g[7]={0x06,0x04,0x04,0x08,0x04,0x04,0x06}; memcpy(rows,g,7); break; }
		case '|': { const Uint8 g[7]={0x04,0x04,0x04,0x04,0x04,0x04,0x04}; memcpy(rows,g,7); break; }
		case '}': { const Uint8 g[7]={0x0C,0x04,0x04,0x02,0x04,0x04,0x0C}; memcpy(rows,g,7); break; }
		case '~': { const Uint8 g[7]={0x00,0x09,0x16,0x00,0x00,0x00,0x00}; memcpy(rows,g,7); break; }
		case 0x80: { const Uint8 g[7]={0x06,0x09,0x08,0x1E,0x08,0x08,0x1F}; memcpy(rows,g,7); break; }
		case 0x81: { const Uint8 g[7]={0x0E,0x11,0x1E,0x11,0x1E,0x10,0x10}; memcpy(rows,g,7); break; }
		case 0x82: { const Uint8 g[7]={0x0A,0x00,0x11,0x11,0x11,0x11,0x0E}; memcpy(rows,g,7); break; }
		case 0x83: { const Uint8 g[7]={0x0A,0x00,0x0E,0x11,0x11,0x11,0x0E}; memcpy(rows,g,7); break; }
		case 0x84: { const Uint8 g[7]={0x0A,0x00,0x0E,0x11,0x1F,0x11,0x11}; memcpy(rows,g,7); break; }
		case 0x85: { const Uint8 g[7]={0x02,0x04,0x1E,0x10,0x1C,0x10,0x1E}; memcpy(rows,g,7); break; }
		case 0x86: { const Uint8 g[7]={0x08,0x04,0x1E,0x10,0x1C,0x10,0x1E}; memcpy(rows,g,7); break; }
		case 0x87: { const Uint8 g[7]={0x0E,0x11,0x10,0x10,0x11,0x0E,0x04}; memcpy(rows,g,7); break; }
		case 0x88: { const Uint8 g[7]={0x08,0x04,0x0E,0x11,0x1F,0x11,0x11}; memcpy(rows,g,7); break; }
		case 0x89: { const Uint8 g[7]={0x08,0x04,0x11,0x11,0x11,0x11,0x0E}; memcpy(rows,g,7); break; }
		case 0x8A: { const Uint8 g[7]={0x0E,0x10,0x0E,0x11,0x0E,0x01,0x0E}; memcpy(rows,g,7); break; }
		case 0x8B: { const Uint8 g[7]={0x00,0x11,0x11,0x11,0x1E,0x10,0x10}; memcpy(rows,g,7); break; }
		case 0x8C: { const Uint8 g[7]={0x06,0x09,0x09,0x06,0x00,0x00,0x00}; memcpy(rows,g,7); break; }
		case 0x8D: { const Uint8 g[7]={0x0A,0x00,0x00,0x00,0x00,0x00,0x00}; memcpy(rows,g,7); break; }
	}
}

static void vkbd_glyph_3x5(unsigned char ch, Uint8 rows[5])
{
	if (ch >= 'a' && ch <= 'z') ch = (unsigned char)(ch - 'a' + 'A');
	memset(rows, 0, 5);
	switch (ch) {
		case '0': { const Uint8 g[5]={0x7,0x5,0x5,0x5,0x7}; memcpy(rows,g,5); break; }
		case '1': { const Uint8 g[5]={0x2,0x6,0x2,0x2,0x7}; memcpy(rows,g,5); break; }
		case '2': { const Uint8 g[5]={0x7,0x1,0x7,0x4,0x7}; memcpy(rows,g,5); break; }
		case '3': { const Uint8 g[5]={0x7,0x1,0x3,0x1,0x7}; memcpy(rows,g,5); break; }
		case '4': { const Uint8 g[5]={0x5,0x5,0x7,0x1,0x1}; memcpy(rows,g,5); break; }
		case '5': { const Uint8 g[5]={0x7,0x4,0x7,0x1,0x7}; memcpy(rows,g,5); break; }
		case '6': { const Uint8 g[5]={0x7,0x4,0x7,0x5,0x7}; memcpy(rows,g,5); break; }
		case '7': { const Uint8 g[5]={0x7,0x1,0x2,0x2,0x2}; memcpy(rows,g,5); break; }
		case '8': { const Uint8 g[5]={0x7,0x5,0x7,0x5,0x7}; memcpy(rows,g,5); break; }
		case '9': { const Uint8 g[5]={0x7,0x5,0x7,0x1,0x7}; memcpy(rows,g,5); break; }
		case 'A': { const Uint8 g[5]={0x2,0x5,0x7,0x5,0x5}; memcpy(rows,g,5); break; }
		case 'B': { const Uint8 g[5]={0x6,0x5,0x6,0x5,0x6}; memcpy(rows,g,5); break; }
		case 'C': { const Uint8 g[5]={0x7,0x4,0x4,0x4,0x7}; memcpy(rows,g,5); break; }
		case 'D': { const Uint8 g[5]={0x6,0x5,0x5,0x5,0x6}; memcpy(rows,g,5); break; }
		case 'E': { const Uint8 g[5]={0x7,0x4,0x6,0x4,0x7}; memcpy(rows,g,5); break; }
		case 'F': { const Uint8 g[5]={0x7,0x4,0x6,0x4,0x4}; memcpy(rows,g,5); break; }
		case 'G': { const Uint8 g[5]={0x7,0x4,0x5,0x5,0x7}; memcpy(rows,g,5); break; }
		case 'H': { const Uint8 g[5]={0x5,0x5,0x7,0x5,0x5}; memcpy(rows,g,5); break; }
		case 'I': { const Uint8 g[5]={0x7,0x2,0x2,0x2,0x7}; memcpy(rows,g,5); break; }
		case 'K': { const Uint8 g[5]={0x5,0x5,0x6,0x5,0x5}; memcpy(rows,g,5); break; }
		case 'L': { const Uint8 g[5]={0x4,0x4,0x4,0x4,0x7}; memcpy(rows,g,5); break; }
		case 'M': { const Uint8 g[5]={0x5,0x7,0x7,0x5,0x5}; memcpy(rows,g,5); break; }
		case 'N': { const Uint8 g[5]={0x5,0x7,0x7,0x5,0x5}; memcpy(rows,g,5); break; }
		case 'O': { const Uint8 g[5]={0x7,0x5,0x5,0x5,0x7}; memcpy(rows,g,5); break; }
		case 'P': { const Uint8 g[5]={0x7,0x5,0x7,0x4,0x4}; memcpy(rows,g,5); break; }
		case 'R': { const Uint8 g[5]={0x6,0x5,0x6,0x5,0x5}; memcpy(rows,g,5); break; }
		case 'S': { const Uint8 g[5]={0x7,0x4,0x7,0x1,0x7}; memcpy(rows,g,5); break; }
		case 'T': { const Uint8 g[5]={0x7,0x2,0x2,0x2,0x2}; memcpy(rows,g,5); break; }
		case 'U': { const Uint8 g[5]={0x5,0x5,0x5,0x5,0x7}; memcpy(rows,g,5); break; }
		case 'V': { const Uint8 g[5]={0x5,0x5,0x5,0x5,0x2}; memcpy(rows,g,5); break; }
		case 'W': { const Uint8 g[5]={0x5,0x5,0x7,0x7,0x5}; memcpy(rows,g,5); break; }
		case 'X': { const Uint8 g[5]={0x5,0x5,0x2,0x5,0x5}; memcpy(rows,g,5); break; }
		case 'Y': { const Uint8 g[5]={0x5,0x5,0x2,0x2,0x2}; memcpy(rows,g,5); break; }
		case 'Z': { const Uint8 g[5]={0x7,0x1,0x2,0x4,0x7}; memcpy(rows,g,5); break; }
		case '!': { const Uint8 g[5]={0x2,0x2,0x2,0x0,0x2}; memcpy(rows,g,5); break; }
		case '@': { const Uint8 g[5]={0x7,0x5,0x7,0x4,0x7}; memcpy(rows,g,5); break; }
		case '#': { const Uint8 g[5]={0x5,0x7,0x5,0x7,0x5}; memcpy(rows,g,5); break; }
		case '$': { const Uint8 g[5]={0x7,0x6,0x7,0x3,0x7}; memcpy(rows,g,5); break; }
		case '%': { const Uint8 g[5]={0x5,0x1,0x2,0x4,0x5}; memcpy(rows,g,5); break; }
		case '^': { const Uint8 g[5]={0x2,0x5,0x0,0x0,0x0}; memcpy(rows,g,5); break; }
		case '&': { const Uint8 g[5]={0x6,0x4,0x5,0x5,0x3}; memcpy(rows,g,5); break; }
		case '*': { const Uint8 g[5]={0x5,0x2,0x7,0x2,0x5}; memcpy(rows,g,5); break; }
		case '(': { const Uint8 g[5]={0x2,0x4,0x4,0x4,0x2}; memcpy(rows,g,5); break; }
		case ')': { const Uint8 g[5]={0x2,0x1,0x1,0x1,0x2}; memcpy(rows,g,5); break; }
		case '_': { const Uint8 g[5]={0x0,0x0,0x0,0x0,0x7}; memcpy(rows,g,5); break; }
		case '+': { const Uint8 g[5]={0x0,0x2,0x7,0x2,0x0}; memcpy(rows,g,5); break; }
		case '-': { const Uint8 g[5]={0x0,0x0,0x7,0x0,0x0}; memcpy(rows,g,5); break; }
		case '=': { const Uint8 g[5]={0x0,0x7,0x0,0x7,0x0}; memcpy(rows,g,5); break; }
		case '|': { const Uint8 g[5]={0x2,0x2,0x2,0x2,0x2}; memcpy(rows,g,5); break; }
		case '\\': { const Uint8 g[5]={0x4,0x4,0x2,0x1,0x1}; memcpy(rows,g,5); break; }
		case '/': { const Uint8 g[5]={0x1,0x1,0x2,0x4,0x4}; memcpy(rows,g,5); break; }
		case '{': { const Uint8 g[5]={0x3,0x2,0x6,0x2,0x3}; memcpy(rows,g,5); break; }
		case '}': { const Uint8 g[5]={0x6,0x2,0x3,0x2,0x6}; memcpy(rows,g,5); break; }
		case '[': { const Uint8 g[5]={0x6,0x4,0x4,0x4,0x6}; memcpy(rows,g,5); break; }
		case ']': { const Uint8 g[5]={0x3,0x1,0x1,0x1,0x3}; memcpy(rows,g,5); break; }
		case ':': { const Uint8 g[5]={0x0,0x2,0x0,0x2,0x0}; memcpy(rows,g,5); break; }
		case ';': { const Uint8 g[5]={0x0,0x2,0x0,0x2,0x4}; memcpy(rows,g,5); break; }
		case '"': { const Uint8 g[5]={0x5,0x5,0x0,0x0,0x0}; memcpy(rows,g,5); break; }
		case '\'': { const Uint8 g[5]={0x2,0x2,0x0,0x0,0x0}; memcpy(rows,g,5); break; }
		case '<': { const Uint8 g[5]={0x1,0x2,0x4,0x2,0x1}; memcpy(rows,g,5); break; }
		case '>': { const Uint8 g[5]={0x4,0x2,0x1,0x2,0x4}; memcpy(rows,g,5); break; }
		case '?': { const Uint8 g[5]={0x6,0x1,0x2,0x0,0x2}; memcpy(rows,g,5); break; }
		case '~': { const Uint8 g[5]={0x3,0x6,0x0,0x0,0x0}; memcpy(rows,g,5); break; }
		case '.': { const Uint8 g[5]={0x0,0x0,0x0,0x0,0x2}; memcpy(rows,g,5); break; }
		case ',': { const Uint8 g[5]={0x0,0x0,0x0,0x2,0x4}; memcpy(rows,g,5); break; }
		case 0x80: { const Uint8 g[5]={0x3,0x4,0x7,0x4,0x7}; memcpy(rows,g,5); break; }
		case 0x8A: { const Uint8 g[5]={0x3,0x4,0x3,0x1,0x6}; memcpy(rows,g,5); break; }
		case 0x8C: { const Uint8 g[5]={0x2,0x5,0x2,0x0,0x0}; memcpy(rows,g,5); break; }
		case 0x8D: { const Uint8 g[5]={0x5,0x0,0x0,0x0,0x0}; memcpy(rows,g,5); break; }
	}
}

static void vkbd_draw_text_5x7(SDL_Surface *surf, int x, int y, const char *txt, int psx, int psy, Uint32 col)
{
	if (!surf || !txt) return;
	int cur_x = x;
	for (const unsigned char *p = (const unsigned char *)txt; *p; p++) {
		Uint8 rows[7];
		vkbd_glyph_5x7(*p, rows);
		for (int ry = 0; ry < 7; ry++) {
			for (int rx = 0; rx < 5; rx++) {
				if (rows[ry] & (0x10 >> rx))
					vkbd_fill(surf, cur_x + rx * psx, y + ry * psy, psx, psy, col);
			}
		}
		cur_x += 6 * psx;
	}
}

static void vkbd_draw_text_3x5(SDL_Surface *surf, int x, int y, const char *txt, int psx, int psy, Uint32 col)
{
	if (!surf || !txt) return;
	int cur_x = x;
	for (const unsigned char *p = (const unsigned char *)txt; *p; p++) {
		Uint8 rows[5];
		vkbd_glyph_3x5(*p, rows);
		for (int ry = 0; ry < 5; ry++) {
			for (int rx = 0; rx < 3; rx++) {
				if (rows[ry] & (0x04 >> rx))
					vkbd_fill(surf, cur_x + rx * psx, y + ry * psy, psx, psy, col);
			}
		}
		cur_x += 4 * psx;
	}
}

static void vkbd_draw_amiga_icon(SDL_Surface *surf, int icon, int fx, int fy, int fw, int fh, int sx, int sy, Uint32 fg, Uint32 accent)
{
	int cx = fx + fw / 2;
	int cy = fy + fh / 2;
	switch (icon) {
		case VKBD_ICON_LAMI:
		case VKBD_ICON_RAMI: {
			static const Uint8 s_amiga_a[7] = { 0x06, 0x09, 0x11, 0x1F, 0x29, 0x29, 0x29 };
			static const Uint8 s_amiga_afill[7] = { 0x0E, 0x1B, 0x33, 0x3F, 0x33, 0x33, 0x33 };
			const Uint8 *bmp = (icon == VKBD_ICON_LAMI) ? s_amiga_a : s_amiga_afill;
			int ox = cx - 3 * sx;
			int oy = cy - (7 * sy) / 2;
			Uint32 ic = (icon == VKBD_ICON_LAMI) ? accent : fg;
			for (int ry = 0; ry < 7; ry++) {
				for (int rx = 0; rx < 6; rx++) {
					if (bmp[ry] & (0x20 >> rx))
						vkbd_fill(surf, ox + rx * sx, oy + ry * sy, sx, sy, ic);
				}
			}
			break;
		}
		case VKBD_ICON_SHIFT: {
			int ox = cx;
			int oy = cy - 3 * sy;
			vkbd_fill(surf, ox - 1 * sx, oy, 2 * sx, sy, fg);
			vkbd_fill(surf, ox - 2 * sx, oy + sy, 4 * sx, sy, fg);
			vkbd_fill(surf, ox - 3 * sx, oy + 2 * sy, 6 * sx, sy, fg);
			vkbd_fill(surf, ox - 1 * sx, oy + 3 * sy, 3 * sx, 3 * sy, fg);
			break;
		}
		case VKBD_ICON_RETURN: {
			int rx = cx + 4 * sx;
			int ty = cy - 4 * sy;
			int by = cy + 2 * sy;
			vkbd_fill(surf, rx, ty, 2 * sx, by - ty + sy, fg);
			vkbd_fill(surf, cx - 5 * sx, by, rx - (cx - 5 * sx) + 2 * sx, sy, fg);
			vkbd_fill(surf, cx - 6 * sx, by - sy, sx, 3 * sy, fg);
			vkbd_fill(surf, cx - 7 * sx, by, sx, sy, fg);
			break;
		}
		case VKBD_ICON_TAB: {
			int lx = cx - 4 * sx;
			vkbd_fill(surf, lx, cy - 3 * sy, 7 * sx, sy, fg);
			vkbd_fill(surf, lx + 7 * sx, cy - 4 * sy, sx, 3 * sy, fg);
			vkbd_fill(surf, lx + 5 * sx, cy - 4 * sy, sx, 3 * sy, fg);
			vkbd_fill(surf, lx + sx, cy + 2 * sy, 7 * sx, sy, fg);
			vkbd_fill(surf, lx, cy + sy, sx, 3 * sy, fg);
			vkbd_fill(surf, lx + 2 * sx, cy + sy, sx, 3 * sy, fg);
			break;
		}
		case VKBD_ICON_BS: {
			vkbd_fill(surf, cx - 3 * sx, cy, 7 * sx, sy, fg);
			vkbd_fill(surf, cx - 4 * sx, cy - sy, sx, 3 * sy, fg);
			vkbd_fill(surf, cx - 5 * sx, cy, sx, sy, fg);
			break;
		}
		case VKBD_ICON_UP: {
			vkbd_fill(surf, cx - sx, cy - 2 * sy, 2 * sx, sy, fg);
			vkbd_fill(surf, cx - 2 * sx, cy - sy, 4 * sx, sy, fg);
			vkbd_fill(surf, cx - 3 * sx, cy, 6 * sx, sy, fg);
			vkbd_fill(surf, cx - sx, cy + sy, 2 * sx, 2 * sy, fg);
			break;
		}
		case VKBD_ICON_DOWN: {
			vkbd_fill(surf, cx - sx, cy - 2 * sy, 2 * sx, 2 * sy, fg);
			vkbd_fill(surf, cx - 3 * sx, cy, 6 * sx, sy, fg);
			vkbd_fill(surf, cx - 2 * sx, cy + sy, 4 * sx, sy, fg);
			vkbd_fill(surf, cx - sx, cy + 2 * sy, 2 * sx, sy, fg);
			break;
		}
		case VKBD_ICON_LEFT: {
			vkbd_fill(surf, cx - 3 * sx, cy, sx, sy, fg);
			vkbd_fill(surf, cx - 2 * sx, cy - sy, sx, 3 * sy, fg);
			vkbd_fill(surf, cx - sx, cy - 2 * sy, sx, 5 * sy, fg);
			vkbd_fill(surf, cx, cy - sy, 3 * sx, 2 * sy, fg);
			break;
		}
		case VKBD_ICON_RIGHT: {
			vkbd_fill(surf, cx + 2 * sx, cy, sx, sy, fg);
			vkbd_fill(surf, cx + sx, cy - sy, sx, 3 * sy, fg);
			vkbd_fill(surf, cx, cy - 2 * sy, sx, 5 * sy, fg);
			vkbd_fill(surf, cx - 3 * sx, cy - sy, 3 * sx, 2 * sy, fg);
			break;
		}
		case VKBD_ICON_ENTER: {
			static const char *letters = "ENTER";
			int step = 6 * sy;
			int oy = cy - (5 * step) / 2;
			for (int k = 0; k < 5; k++) {
				char b[2] = { letters[k], '\0' };
				vkbd_draw_text_3x5(surf, cx - (3 * sx) / 2, oy + k * step, b, sx, sy, fg);
			}
			break;
		}
	}
}

static void vkbd_get_key_display(int lang, int idx, int keycode, int shifted,
	const char **out_label, const char **out_hint, int *out_icon, int *out_is_mod)
{
	*out_label = "";
	*out_hint = "";
	*out_icon = VKBD_ICON_NONE;
	*out_is_mod = 0;

	switch (keycode) {
		case AK_ESC: *out_label = "ESC"; *out_is_mod = 1; return;
		case AK_F1: *out_label = "F1"; *out_is_mod = 1; return;
		case AK_F2: *out_label = "F2"; *out_is_mod = 1; return;
		case AK_F3: *out_label = "F3"; *out_is_mod = 1; return;
		case AK_F4: *out_label = "F4"; *out_is_mod = 1; return;
		case AK_F5: *out_label = "F5"; *out_is_mod = 1; return;
		case AK_F6: *out_label = "F6"; *out_is_mod = 1; return;
		case AK_F7: *out_label = "F7"; *out_is_mod = 1; return;
		case AK_F8: *out_label = "F8"; *out_is_mod = 1; return;
		case AK_F9: *out_label = "F9"; *out_is_mod = 1; return;
		case AK_F10: *out_label = "F10"; *out_is_mod = 1; return;
		case AK_DEL: *out_label = "DEL"; *out_is_mod = 1; return;
		case AK_HELP: *out_label = "HELP"; *out_is_mod = 1; return;
		case AK_NPLPAREN: *out_label = "("; *out_is_mod = 1; return;
		case AK_NPRPAREN: *out_label = ")"; *out_is_mod = 1; return;
		case AK_NPDIV: *out_label = "/"; *out_is_mod = 1; return;
		case AK_NPMUL: *out_label = "*"; *out_is_mod = 1; return;
		case AK_BACKQUOTE: *out_label = shifted ? "~" : "`"; *out_hint = "~"; *out_is_mod = 1; return;
		case AK_BS: *out_icon = VKBD_ICON_BS; *out_is_mod = 1; return;
		case AK_TAB: *out_icon = VKBD_ICON_TAB; *out_is_mod = 1; return;
		case AK_RET: *out_icon = VKBD_ICON_RETURN; *out_is_mod = 1; return;
		case AK_CTRL: *out_label = "CTRL"; *out_is_mod = 1; return;
		case AK_LSH:
		case AK_RSH: *out_icon = VKBD_ICON_SHIFT; *out_is_mod = 1; return;
		case AK_LALT:
		case AK_RALT: *out_label = "ALT"; *out_is_mod = 1; return;
		case AK_LAMI: *out_icon = VKBD_ICON_LAMI; *out_is_mod = 1; return;
		case AK_RAMI: *out_icon = VKBD_ICON_RAMI; *out_is_mod = 1; return;
		case AK_NPSUB: *out_label = "-"; *out_is_mod = 1; return;
		case AK_NPADD: *out_label = "+"; *out_is_mod = 1; return;
		case AK_ENT: *out_icon = VKBD_ICON_ENTER; *out_is_mod = 1; return;
		case AK_UP: *out_icon = VKBD_ICON_UP; return;
		case AK_DN: *out_icon = VKBD_ICON_DOWN; return;
		case AK_LF: *out_icon = VKBD_ICON_LEFT; return;
		case AK_RT: *out_icon = VKBD_ICON_RIGHT; return;
		case AK_SPC: *out_label = ""; return;
		case AK_NP0: *out_label = "0"; return;
		case AK_NP1: *out_label = "1"; return;
		case AK_NP2: *out_label = "2"; return;
		case AK_NP3: *out_label = "3"; return;
		case AK_NP4: *out_label = "4"; return;
		case AK_NP5: *out_label = "5"; return;
		case AK_NP6: *out_label = "6"; return;
		case AK_NP7: *out_label = "7"; return;
		case AK_NP8: *out_label = "8"; return;
		case AK_NP9: *out_label = "9"; return;
		case AK_NPDEL: *out_label = "."; return;
	}

	if (lang == 1) {
		switch (idx) {
			case 19: *out_label = shifted ? "\"" : "2"; *out_hint = "\""; return;
			case 20: *out_label = shifted ? "\x80" : "3"; *out_hint = "\x80"; return;
			case 65: *out_label = shifted ? "~" : "#"; *out_hint = "~"; return;
			case 93: *out_label = shifted ? ">" : "<"; *out_hint = ">"; return;
		}
	} else if (lang == 2) {
		switch (idx) {
			case 23: *out_label = shifted ? "&" : "6"; *out_hint = "&"; return;
			case 24: *out_label = shifted ? "/" : "7"; *out_hint = "/"; return;
			case 25: *out_label = shifted ? "(" : "8"; *out_hint = "("; return;
			case 26: *out_label = shifted ? ")" : "9"; *out_hint = ")"; return;
			case 27: *out_label = shifted ? "=" : "0"; *out_hint = "="; return;
			case 28: *out_label = shifted ? "?" : "\x81"; *out_hint = "?"; return;
			case 29: *out_label = shifted ? "`" : "'"; *out_hint = "`"; return;
			case 42: *out_label = "Z"; return;
			case 47: *out_label = "\x82"; return;
			case 48: *out_label = shifted ? "*" : "+"; *out_hint = "*"; return;
			case 64: *out_label = "\x83"; return;
			case 65: *out_label = "\x84"; return;
			case 71: *out_label = "Y"; return;
			case 78: *out_label = shifted ? ";" : ","; *out_hint = ";"; return;
			case 79: *out_label = shifted ? ":" : "."; *out_hint = ":"; return;
			case 80: *out_label = shifted ? "_" : "-"; *out_hint = "_"; return;
			case 93: *out_label = shifted ? ">" : "<"; *out_hint = ">"; return;
			case 94: *out_label = shifted ? "^" : "#"; *out_hint = "^"; return;
		}
	} else if (lang == 3) {
		switch (idx) {
			case 18: *out_label = shifted ? "1" : "&"; *out_hint = "1"; return;
			case 19: *out_label = shifted ? "2" : "\x85"; *out_hint = "2"; return;
			case 20: *out_label = shifted ? "3" : "\""; *out_hint = "3"; return;
			case 21: *out_label = shifted ? "4" : "'"; *out_hint = "4"; return;
			case 22: *out_label = shifted ? "5" : "("; *out_hint = "5"; return;
			case 23: *out_label = shifted ? "6" : "\x8A"; *out_hint = "6"; return;
			case 24: *out_label = shifted ? "7" : "\x86"; *out_hint = "7"; return;
			case 25: *out_label = shifted ? "8" : "!"; *out_hint = "8"; return;
			case 26: *out_label = shifted ? "9" : "\x87"; *out_hint = "9"; return;
			case 27: *out_label = shifted ? "0" : "\x88"; *out_hint = "0"; return;
			case 28: *out_label = shifted ? "\x8C" : ")"; *out_hint = "\x8C"; return;
			case 29: *out_label = shifted ? "_" : "-"; *out_hint = "_"; return;
			case 37: *out_label = "A"; return;
			case 38: *out_label = "Z"; return;
			case 47: *out_label = shifted ? "\x8D" : "^"; *out_hint = "\x8D"; return;
			case 48: *out_label = shifted ? "*" : "$"; *out_hint = "*"; return;
			case 55: *out_label = "Q"; return;
			case 64: *out_label = "M"; return;
			case 65: *out_label = shifted ? "%" : "\x89"; *out_hint = "%"; return;
			case 71: *out_label = "W"; return;
			case 77: *out_label = shifted ? "?" : ","; *out_hint = "?"; return;
			case 78: *out_label = shifted ? "." : ";"; *out_hint = "."; return;
			case 79: *out_label = shifted ? "/" : ":"; *out_hint = "/"; return;
			case 80: *out_label = shifted ? "+" : "="; *out_hint = "+"; return;
			case 93: *out_label = shifted ? ">" : "<"; *out_hint = ">"; return;
			case 94: *out_label = shifted ? "\x80" : "\x8B"; *out_hint = "\x80"; return;
		}
	}

	switch (keycode) {
		case AK_1: *out_label = shifted ? "!" : "1"; *out_hint = "!"; break;
		case AK_2: *out_label = shifted ? "@" : "2"; *out_hint = "@"; break;
		case AK_3: *out_label = shifted ? "#" : "3"; *out_hint = "#"; break;
		case AK_4: *out_label = shifted ? "$" : "4"; *out_hint = "$"; break;
		case AK_5: *out_label = shifted ? "%" : "5"; *out_hint = "%"; break;
		case AK_6: *out_label = shifted ? "^" : "6"; *out_hint = "^"; break;
		case AK_7: *out_label = shifted ? "&" : "7"; *out_hint = "&"; break;
		case AK_8: *out_label = shifted ? "*" : "8"; *out_hint = "*"; break;
		case AK_9: *out_label = shifted ? "(" : "9"; *out_hint = "("; break;
		case AK_0: *out_label = shifted ? ")" : "0"; *out_hint = ")"; break;
		case AK_MINUS: *out_label = shifted ? "_" : "-"; *out_hint = "_"; break;
		case AK_EQUAL: *out_label = shifted ? "+" : "="; *out_hint = "+"; break;
		case AK_BACKSLASH: *out_label = shifted ? "|" : "\\"; *out_hint = "|"; break;
		case AK_LBRACKET: *out_label = shifted ? "{" : "["; *out_hint = "{"; break;
		case AK_RBRACKET: *out_label = shifted ? "}" : "]"; *out_hint = "}"; break;
		case AK_SEMICOLON: *out_label = shifted ? ":" : ";"; *out_hint = ":"; break;
		case AK_QUOTE: *out_label = shifted ? "\"" : "'"; *out_hint = "\""; break;
		case AK_COMMA: *out_label = shifted ? "<" : ","; *out_hint = "<"; break;
		case AK_PERIOD: *out_label = shifted ? ">" : "."; *out_hint = ">"; break;
		case AK_SLASH: *out_label = shifted ? "?" : "/"; *out_hint = "?"; break;
		case AK_LTGT: *out_label = shifted ? ">" : "<"; *out_hint = ">"; break;
		case AK_NUMBERSIGN: *out_label = shifted ? "^" : "#"; *out_hint = "^"; break;
		case AK_Q: *out_label = "Q"; break;
		case AK_W: *out_label = "W"; break;
		case AK_E: *out_label = "E"; break;
		case AK_R: *out_label = "R"; break;
		case AK_T: *out_label = "T"; break;
		case AK_Y: *out_label = "Y"; break;
		case AK_U: *out_label = "U"; break;
		case AK_I: *out_label = "I"; break;
		case AK_O: *out_label = "O"; break;
		case AK_P: *out_label = "P"; break;
		case AK_A: *out_label = "A"; break;
		case AK_S: *out_label = "S"; break;
		case AK_D: *out_label = "D"; break;
		case AK_F: *out_label = "F"; break;
		case AK_G: *out_label = "G"; break;
		case AK_H: *out_label = "H"; break;
		case AK_J: *out_label = "J"; break;
		case AK_K: *out_label = "K"; break;
		case AK_L: *out_label = "L"; break;
		case AK_Z: *out_label = "Z"; break;
		case AK_X: *out_label = "X"; break;
		case AK_C: *out_label = "C"; break;
		case AK_V: *out_label = "V"; break;
		case AK_B: *out_label = "B"; break;
		case AK_N: *out_label = "N"; break;
		case AK_M: *out_label = "M"; break;
	}
}

static SDL_Surface *vkbd_build_amiga_surface(int sx, int sy, int shifted, int with_header)
{
	int hdr_h = with_header ? (10 * sy) : 0;
	int w = 301 * sx;
	int h = hdr_h + 73 * sy;
	SDL_Surface *surf = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 16, 0xF800, 0x07E0, 0x001F, 0);
	if (!surf) return NULL;

	const VitaVkbdTheme *t = &s_vkbd_themes[vkbd_wrap_idx(mainMenu_vkbdStyle, 4)];
	SDL_PixelFormat *fmt = surf->format;

	Uint32 c_chassis    = SDL_MapRGB(fmt, t->chassis_r, t->chassis_g, t->chassis_b);
	Uint32 c_chassis_hi = SDL_MapRGB(fmt, t->chassis_hi_r, t->chassis_hi_g, t->chassis_hi_b);
	Uint32 c_chassis_lo = SDL_MapRGB(fmt, t->chassis_lo_r, t->chassis_lo_g, t->chassis_lo_b);
	Uint32 c_well       = SDL_MapRGB(fmt, t->well_r, t->well_g, t->well_b);
	Uint32 c_hdr_txt    = SDL_MapRGB(fmt, t->hdr_txt_r, t->hdr_txt_g, t->hdr_txt_b);
	Uint32 c_alpha      = SDL_MapRGB(fmt, t->alpha_r, t->alpha_g, t->alpha_b);
	Uint32 c_alpha_hi   = SDL_MapRGB(fmt, t->alpha_hi_r, t->alpha_hi_g, t->alpha_hi_b);
	Uint32 c_alpha_lo   = SDL_MapRGB(fmt, t->alpha_lo_r, t->alpha_lo_g, t->alpha_lo_b);
	Uint32 c_alpha_txt  = SDL_MapRGB(fmt, t->alpha_txt_r, t->alpha_txt_g, t->alpha_txt_b);
	Uint32 c_mod        = SDL_MapRGB(fmt, t->mod_r, t->mod_g, t->mod_b);
	Uint32 c_mod_hi     = SDL_MapRGB(fmt, t->mod_hi_r, t->mod_hi_g, t->mod_hi_b);
	Uint32 c_mod_lo     = SDL_MapRGB(fmt, t->mod_lo_r, t->mod_lo_g, t->mod_lo_b);
	Uint32 c_mod_txt    = SDL_MapRGB(fmt, t->mod_txt_r, t->mod_txt_g, t->mod_txt_b);
	Uint32 c_accent     = SDL_MapRGB(fmt, t->accent_r, t->accent_g, t->accent_b);
	Uint32 c_accent2    = SDL_MapRGB(fmt, t->accent2_r, t->accent2_g, t->accent2_b);
	Uint32 c_pwr        = SDL_MapRGB(fmt, t->pwr_r, t->pwr_g, t->pwr_b);
	Uint32 c_hint       = SDL_MapRGB(fmt, t->hint_r, t->hint_g, t->hint_b);
	Uint32 c_led_off    = SDL_MapRGB(fmt, 46, 52, 48);

	vkbd_fill(surf, 0, 0, w, h, c_chassis);
	vkbd_fill(surf, 0, 0, w, sy, c_chassis_hi);
	vkbd_fill(surf, 0, 0, sx, h, c_chassis_hi);
	vkbd_fill(surf, 0, h - sy, w, sy, c_chassis_lo);
	vkbd_fill(surf, w - sx, 0, sx, h, c_chassis_lo);

	if (with_header) {
		for (int v = 0; v < 5; v++) {
			int vx = (6 + v * 4) * sx;
			vkbd_fill(surf, vx, 3 * sy, 2 * sx, 4 * sy, c_chassis_lo);
			vkbd_fill(surf, vx + sx, 3 * sy, sx, 4 * sy, c_chassis_hi);
		}
		int bx = 30 * sx;
		vkbd_fill(surf, bx, 3 * sy, 5 * sx, 4 * sy, c_accent);
		vkbd_fill(surf, bx + 6 * sx, 3 * sy, 5 * sx, 4 * sy, c_accent2);
		vkbd_draw_text_3x5(surf, bx + 15 * sx, 2 * sy + sy / 2, t->model_name, sx, sy, c_hdr_txt);

		static const char *led_names[5] = { "PWR", "SHF", "CTL", "ALT", "AMI" };
		int led_base_x = w - 108 * sx;
		for (int l = 0; l < 5; l++) {
			int lx = led_base_x + l * 21 * sx;
			vkbd_draw_text_3x5(surf, lx + 4 * sx, 3 * sy, led_names[l], sx, sy, c_hdr_txt);
			vkbd_fill(surf, lx, 3 * sy, 3 * sx, 4 * sy, (l == 0) ? c_pwr : c_led_off);
		}
		vkbd_fill(surf, sx, hdr_h - sy, w - 2 * sx, sy, c_chassis_lo);
	}

	vkbd_fill(surf, sx, hdr_h, w - 2 * sx, h - hdr_h - sy, c_well);

	for (int i = 0; i < 95; i++) {
		if (vkbd_rect[i].rect.w <= 0 || vkbd_rect[i].rect.h <= 0)
			continue;

		const char *label = "";
		const char *hint = "";
		int icon = VKBD_ICON_NONE;
		int is_mod = 0;
		vkbd_get_key_display(mainMenu_vkbdLanguage, i, vkbd_rect[i].key, shifted, &label, &hint, &icon, &is_mod);

		int kx = vkbd_rect[i].rect.x * sx;
		int ky = hdr_h + vkbd_rect[i].rect.y * sy;
		int kw = vkbd_rect[i].rect.w * sx;
		int kh = vkbd_rect[i].rect.h * sy;

		Uint32 k_face = is_mod ? c_mod : c_alpha;
		Uint32 k_hi   = is_mod ? c_mod_hi : c_alpha_hi;
		Uint32 k_lo   = is_mod ? c_mod_lo : c_alpha_lo;
		Uint32 k_txt  = is_mod ? c_mod_txt : c_alpha_txt;

		vkbd_fill(surf, kx + sx, ky, kw - 2 * sx, kh, k_lo);
		vkbd_fill(surf, kx, ky + sy, kw, kh - 2 * sy, k_lo);
		vkbd_fill(surf, kx + sx, ky + sy, kw - 2 * sx, kh - 2 * sy, k_face);

		vkbd_fill(surf, kx + sx, ky + sy, kw - 2 * sx, sy, k_hi);
		vkbd_fill(surf, kx + sx, ky + sy, sx, kh - 2 * sy, k_hi);
		vkbd_fill(surf, kx + sx, ky + kh - 2 * sy, kw - 2 * sx, sy, k_lo);
		vkbd_fill(surf, kx + kw - 2 * sx, ky + sy, sx, kh - 2 * sy, k_lo);

		int fx = kx + sx;
		int fy = ky + sy;
		int fw = kw - 2 * sx;
		int fh = kh - 2 * sy;

		if (icon != VKBD_ICON_NONE) {
			Uint32 ic_accent = c_accent;
			if (vkbd_rect[i].key == AK_LAMI && vkbd_wrap_idx(mainMenu_vkbdStyle, 4) == 2)
				ic_accent = c_mod_txt;
			vkbd_draw_amiga_icon(surf, icon, fx, fy, fw, fh, sx, sy, k_txt, ic_accent);
		} else if (label[0] != '\0') {
			int len = (int)strlen(label);
			int psx = sx;
			int psy = sy;
			if (len >= 3 || (len == 2 && kw < 16 * sx)) {
				int tw = (len * 4 - 1) * sx;
				int tx = fx + (fw - tw) / 2;
				int ty = fy + (fh - 5 * sy) / 2;
				if (tx < fx) tx = fx;
				if (ty < fy) ty = fy;
				vkbd_draw_text_3x5(surf, tx, ty, label, psx, psy, k_txt);
			} else {
				int tw = (len * 6 - 1) * sx;
				int tx = fx + (fw - tw) / 2;
				int ty = fy + (fh - 7 * sy) / 2;
				if (sx >= 2 && sy >= 2 && hint[0] != '\0' && !shifted) {
					tx = fx + sx;
					ty = fy + fh - 7 * sy - sy / 2;
					vkbd_draw_text_3x5(surf, fx + fw - 4 * sx + sx / 2, fy + sy / 2, hint, 1, 1, c_hint);
				}
				if (tx < fx) tx = fx;
				if (ty < fy) ty = fy;
				vkbd_draw_text_5x7(surf, tx, ty, label, psx, psy, k_txt);
			}
		} else if (vkbd_rect[i].key == AK_SPC) {
			vkbd_fill(surf, fx + 12 * sx, fy + fh / 2, fw - 24 * sx, sy, k_lo);
		}
	}

	return surf;
}

static void vkbd_draw_sticky_overlays(SDL_Surface *surf, int sx, int sy, int hdr_h, int with_header)
{
	if (!surf) return;
	const VitaVkbdTheme *t = &s_vkbd_themes[vkbd_wrap_idx(mainMenu_vkbdStyle, 4)];
	Uint32 c_led_on = SDL_MapRGB(surf->format, t->led_r, t->led_g, t->led_b);
	Uint32 c_led_rim = SDL_MapRGB(surf->format, 255, 255, 255);

	int group_on[4] = { 0, 0, 0, 0 };
	for (int i = 0; i < NUM_STICKY; i++) {
		if (!vkbd_sticky_key[i].stuck) continue;
		if (vkbd_sticky_key[i].code == AK_LSH || vkbd_sticky_key[i].code == AK_RSH) group_on[0] = 1;
		else if (vkbd_sticky_key[i].code == AK_CTRL) group_on[1] = 1;
		else if (vkbd_sticky_key[i].code == AK_LALT || vkbd_sticky_key[i].code == AK_RALT) group_on[2] = 1;
		else if (vkbd_sticky_key[i].code == AK_LAMI || vkbd_sticky_key[i].code == AK_RAMI) group_on[3] = 1;

		int idx = vkbd_sticky_key[i].index;
		int lx = vkbd_rect[idx].rect.x * sx + sx + (sx > 1 ? 1 : 0);
		int ly = hdr_h + vkbd_rect[idx].rect.y * sy + sy;
		vkbd_fill(surf, lx, ly, 3 * sx, sy + (sy > 1 ? 1 : 0), c_led_on);
		vkbd_fill(surf, lx + sx, ly, sx, sy, c_led_rim);
	}

	if (with_header) {
		int led_base_x = surf->w - 108 * sx;
		for (int g = 0; g < 4; g++) {
			if (!group_on[g]) continue;
			int lx = led_base_x + (g + 1) * 21 * sx;
			vkbd_fill(surf, lx, 3 * sy, 3 * sx, 4 * sy, c_led_on);
		}
	}
}

static void vkbd_compute_target(SDL_Surface **out_target, int *out_vx, int *out_vy,
	int *out_vw, int *out_vh, int *out_hires, int *out_hd)
{
	int hd = (vita_filters_is_active() && prSDLScreen != NULL &&
		prSDLScreen->w >= 602 && prSDLScreen->h >= 400) ? 1 : 0;
	SDL_Surface *target = hd ? prSDLScreen : vita_filters_get_emu_surface();
	if (!target) target = prSDLScreen;

	int vw = target ? target->w : 320;
	int vh = target ? target->h : 240;
	int hires = 0;

	if (hd) {
		hires = 1;
		if (!vita_filters_is_native_grid() && mainMenu_displayAuto) {
			int ow = 0, oh = 0;
			vita_filters_get_output_size(&ow, &oh);
			if (ow > 0 && ow <= target->w) vw = ow;
			if (oh > 0 && oh <= target->h) vh = oh;
		}
	} else if (target) {
		hires = mainMenu_displayHires || (mainMenu_displayAuto && autoDisplayRect.valid && autoDisplayRect.hires);
		if (target->w < 602) hires = 0;
		if (mainMenu_displayAuto && autoDisplayRect.valid && autoDisplayRect.height > 0) {
			vh = autoDisplayRect.height;
			if (autoDisplayRect.width > 0)
				vw = hires ? (autoDisplayRect.width * 2) : autoDisplayRect.width;
			if (vw > target->w) vw = target->w;
			if (vh > target->h) vh = target->h;
		}
	}

	if (out_target) *out_target = target;
	if (out_vx) *out_vx = 0;
	if (out_vy) *out_vy = 0;
	if (out_vw) *out_vw = vw;
	if (out_vh) *out_vh = vh;
	if (out_hires) *out_hires = hires;
	if (out_hd) *out_hd = hd;
}

static void vkbd_apply_surface_alpha(void)
{
	const int alpha_table[4] = { 64, 128, 192, 255 };
	vkbd_transparency = alpha_table[vkbd_wrap_idx(mainMenu_vkbdTransparency, 4)];
	Uint32 flags = (vkbd_transparency != 255) ? SDL_SRCALPHA : 0;
	Uint8 alpha = (vkbd_transparency != 255) ? (Uint8)vkbd_transparency : 255;
	if (canvas) SDL_SetAlpha(canvas, flags, alpha);
	if (canvasHires) SDL_SetAlpha(canvasHires, flags, alpha);
	if (canvasHD) SDL_SetAlpha(canvasHD, flags, alpha);
	vkbd_built_cfg_trans = mainMenu_vkbdTransparency;
}

static void vkbd_select_rect(int lang)
{
	switch (vkbd_wrap_idx(lang, 4)) {
		case 1:
			vkbd_rect = vkbd_rect_UK;
			break;
		case 2:
			vkbd_rect = vkbd_rect_GER;
			break;
		case 3:
			vkbd_rect = vkbd_rect_FR;
			break;
		default:
			vkbd_rect = vkbd_rect_US;
			break;
	}
}

static void vkbd_free_surfaces(void)
{
	if (ksurShift) { SDL_FreeSurface(ksurShift); ksurShift = NULL; }
	if (ksurShiftHires) { SDL_FreeSurface(ksurShiftHires); ksurShiftHires = NULL; }
	if (ksur) { SDL_FreeSurface(ksur); ksur = NULL; }
	if (ksurHires) { SDL_FreeSurface(ksurHires); ksurHires = NULL; }
	if (canvas) { SDL_FreeSurface(canvas); canvas = NULL; }
	if (canvasHires) { SDL_FreeSurface(canvasHires); canvasHires = NULL; }
	if (ksurHD) { SDL_FreeSurface(ksurHD); ksurHD = NULL; }
	if (ksurShiftHD) { SDL_FreeSurface(ksurShiftHD); ksurShiftHD = NULL; }
	if (canvasHD) { SDL_FreeSurface(canvasHD); canvasHD = NULL; }
	vkbd_built_lang = -1;
	vkbd_built_style = -1;
	vkbd_built_cfg_trans = -1;
}

static int vkbd_build_surfaces(void)
{
	vkbd_free_surfaces();
	vkbd_select_rect(mainMenu_vkbdLanguage);
	ksur = vkbd_build_amiga_surface(1, 1, 0, 1);
	ksurHires = vkbd_build_amiga_surface(2, 1, 0, 1);
	ksurShift = vkbd_build_amiga_surface(1, 1, 1, 1);
	ksurShiftHires = vkbd_build_amiga_surface(2, 1, 1, 1);
	ksurHD = vkbd_build_amiga_surface(2, 2, 0, 1);
	ksurShiftHD = vkbd_build_amiga_surface(2, 2, 1, 1);
	if (!ksur || !ksurHires || !ksurShift || !ksurShiftHires || !ksurHD || !ksurShiftHD) {
		vkbd_free_surfaces();
		return -1;
	}
	canvas = SDL_CreateRGBSurface(SDL_SWSURFACE, ksur->w, ksur->h, 16, 0xF800, 0x07E0, 0x001F, 0);
	canvasHires = SDL_CreateRGBSurface(SDL_SWSURFACE, ksurHires->w, ksurHires->h, 16, 0xF800, 0x07E0, 0x001F, 0);
	canvasHD = SDL_CreateRGBSurface(SDL_SWSURFACE, ksurHD->w, ksurHD->h, 16, 0xF800, 0x07E0, 0x001F, 0);
	if (!canvas || !canvasHires || !canvasHD) {
		vkbd_free_surfaces();
		return -1;
	}
	vkbd_built_lang = mainMenu_vkbdLanguage;
	vkbd_built_style = mainMenu_vkbdStyle;
	vkbd_apply_surface_alpha();
	return 0;
}

static void vkbd_blit_safe(SDL_Surface *src, SDL_Surface *dst, const SDL_Rect *dstrect, int use_alpha)
{
	if (!src || !dst || !dstrect) return;
	int src_locks = 0;
	int dst_locks = 0;
	while (src->locked > 0) {
		SDL_UnlockSurface(src);
		src_locks++;
	}
	while (dst->locked > 0) {
		SDL_UnlockSurface(dst);
		dst_locks++;
	}

	SDL_Rect r = *dstrect;
	int rc = SDL_BlitSurface(src, NULL, dst, &r);
	if (rc < 0 && src->format && dst->format &&
		src->format->BitsPerPixel == 16 && dst->format->BitsPerPixel == 16) {
		if (SDL_LockSurface(dst) == 0) {
			int x0 = dstrect->x;
			int y0 = dstrect->y;
			int sx0 = 0;
			int sy0 = 0;
			int cw = src->w;
			int ch = src->h;
			if (x0 < 0) { sx0 = -x0; cw += x0; x0 = 0; }
			if (y0 < 0) { sy0 = -y0; ch += y0; y0 = 0; }
			if (x0 + cw > dst->w) cw = dst->w - x0;
			if (y0 + ch > dst->h) ch = dst->h - y0;
			if (cw > 0 && ch > 0 && src->pixels && dst->pixels) {
				int spitch = src->pitch >> 1;
				int dpitch = dst->pitch >> 1;
				const Uint16 *sp = (const Uint16 *)src->pixels + sy0 * spitch + sx0;
				Uint16 *dp = (Uint16 *)dst->pixels + y0 * dpitch + x0;
				int alpha = use_alpha ? vkbd_transparency : 255;
				if (alpha >= 255) {
					for (int row = 0; row < ch; row++)
						memcpy(dp + row * dpitch, sp + row * spitch, (size_t)cw * 2);
				} else {
					for (int row = 0; row < ch; row++) {
						const Uint16 *srow = sp + row * spitch;
						Uint16 *drow = dp + row * dpitch;
						for (int col = 0; col < cw; col++) {
							Uint16 s = srow[col];
							Uint16 d = drow[col];
							if (alpha == 128) {
								drow[col] = (Uint16)(((s & d) + (((s ^ d) & 0xF7DE) >> 1)));
							} else {
								int sr = (s >> 11) & 0x1F;
								int sg = (s >> 5) & 0x3F;
								int sb = s & 0x1F;
								int dr = (d >> 11) & 0x1F;
								int dg = (d >> 5) & 0x3F;
								int db = d & 0x1F;
								int or_ = dr + (((sr - dr) * alpha) >> 8);
								int og_ = dg + (((sg - dg) * alpha) >> 8);
								int ob_ = db + (((sb - db) * alpha) >> 8);
								drow[col] = (Uint16)((or_ << 11) | (og_ << 5) | ob_);
							}
						}
					}
				}
			}
			SDL_UnlockSurface(dst);
		}
	}

	while (src_locks > 0) {
		SDL_LockSurface(src);
		src_locks--;
	}
	while (dst_locks > 0) {
		SDL_LockSurface(dst);
		dst_locks--;
	}
}

static void vkbd_draw_key_highlight(SDL_Surface *dst, int key_idx, Uint32 outer_col, Uint32 inner_col)
{
	if (!dst || key_idx < 0 || key_idx >= 95) return;
	if (vkbd_rect[key_idx].rect.w <= 0 || vkbd_rect[key_idx].rect.h <= 0) return;

	int x = vkbd_x + vkbd_rect[key_idx].rect.x * vkbd_scale_x;
	int y = vkbd_y + vkbd_header_h + vkbd_rect[key_idx].rect.y * vkbd_scale_y;
	int w = vkbd_rect[key_idx].rect.w * vkbd_scale_x;
	int h = vkbd_rect[key_idx].rect.h * vkbd_scale_y;

	int t = (vkbd_scale_y >= 2) ? 2 : 1;
	vkbd_outline(dst, x, y, w, h, t, outer_col);
	if (w > t * 4 && h > t * 4)
		vkbd_outline(dst, x + t, y + t, w - 2 * t, h - 2 * t, 1, inner_col);
}
#endif

void vkbd_init_button2(void)
{
	vkbd_button2=(SDLKey)0;
}

void vkbd_reset_sticky_keys(void) 
{
	for (int i=0; i<NUM_STICKY; i++)
	{
		vkbd_sticky_key[i].can_switch=true;
		vkbd_sticky_key[i].stuck=false;
	}
}

int vkbd_init(void)
{
#ifndef __PSP2__
	char tmpchar[256];
	char tmpchar2[256];
	char vkbdFileName[256];
	char vkbdHiresFileName[256];
	char vkbdShiftFileName[256];
	char vkbdShiftHiresFileName[256];
#endif
	char vkdbStyleString[10];
	char vkbdLanguageString[10];
	switch (mainMenu_vkbdStyle) {
		case 1:
			snprintf(vkdbStyleString, 10, "Warm");
			break;
		case 2:
			snprintf(vkdbStyleString, 10, "Cool");
			break;
		case 3:
			snprintf(vkdbStyleString, 10, "Dark");
			break;
		default:
			snprintf(vkdbStyleString, 10, "Orig");
			break;
	}
	switch (mainMenu_vkbdLanguage) {
		case 1:
			snprintf(vkbdLanguageString, 10, "UK");
			vkbd_rect=vkbd_rect_UK;
			break;
		case 2:
			snprintf(vkbdLanguageString, 10, "Ger");
			vkbd_rect=vkbd_rect_GER;
			break;
		case 3:
			snprintf(vkbdLanguageString, 10, "FR");
			vkbd_rect=vkbd_rect_FR;
			break;
		default:
			snprintf(vkbdLanguageString, 10, "US");
			vkbd_rect=vkbd_rect_US;
			break;
	}
#ifdef __PSP2__
	if (vkbd_build_surfaces() != 0)
		return -1;
	vkbd_actual = 0;
	vkbd_last_hd = -1;
	vkbd_last_pos = -1;
	vkbd_last_vis_h = -1;
	vkbd_y_manual = 0;
	for (int i = 0; i < NUM_STICKY; i++)
		vkbd_sticky_key[i].stuck = false;
	SDL_Surface *vkbd_target = NULL;
	int vis_w = 0, vis_h = 0, is_hires = 0, is_hd = 0;
	vkbd_compute_target(&vkbd_target, NULL, NULL, &vis_w, &vis_h, &is_hires, &is_hd);
	if (vkbd_target) {
		SDL_Surface *ref = is_hd ? ksurHD : (is_hires ? ksurHires : ksur);
		vkbd_x = (vis_w > ref->w) ? ((vis_w - ref->w) / 2) : 0;
		if (mainMenu_vkbdPosition == 1)
			vkbd_y = 0;
		else if (mainMenu_vkbdPosition == 2)
			vkbd_y = (vis_h - ref->h) / 2;
		else
			vkbd_y = vis_h - ref->h;
		if (vkbd_y < 0) vkbd_y = 0;
	}
	vkbd_mode = 0;
	vkbd_move = 0;
	vkbd_last_press_time = 0;
	vkbd_last_move_time = 0;
	vkbd_key = KEYCODE_NOTHING;
	vkbd_button2 = (SDLKey)0;
	vkbd_keysave = KEYCODE_NOTHING;
	return 0;
#else
	snprintf(vkbdFileName, 256, "vkbd%s%sLarge.bmp", vkdbStyleString, vkbdLanguageString );
	snprintf(vkbdHiresFileName, 256, "vkbd%s%sLargeHires.bmp", vkdbStyleString, vkbdLanguageString);
	snprintf(vkbdShiftFileName, 256, "vkbd%s%sLargeShift.bmp", vkdbStyleString, vkbdLanguageString);
	snprintf(vkbdShiftHiresFileName, 256, "vkbd%s%sLargeShiftHires.bmp", vkdbStyleString, vkbdLanguageString);

#if defined(__PSP2__) || defined(__SWITCH__)
	snprintf(tmpchar, 256, "%s%s", DATA_PREFIX, vkbdFileName);
	snprintf(tmpchar2, 256, "%s%s", DATA_PREFIX, vkbdHiresFileName);
#else
#ifdef GP2X
	snprintf(tmpchar, 256, "%s/data/%s", launchDir, vkbdFileName);
	snprintf(tmpchar2, 256, "%s/data/%s", launchDir, vkbdHiresFileName);
#else
#ifdef GIZMONDO
	snprintf(tmpchar, 256, "%s", "\\SD Card\\uae4all\\data\\%s",vkbdFileName);
	snprintf(tmpchar2, 256, "%s", "\\SD Card\\uae4all\\data\\%s",vkbdHiresFileName);
#else
	snprintf(tmpchar, 256, "%s%s", DATA_PREFIX, vkbdFileName);
	snprintf(tmpchar2, 256, "%s%s", DATA_PREFIX, vkbdHiresFileName);
#endif
#endif
#endif

	SDL_Surface *tmp = SDL_LoadBMP(tmpchar);

	if (tmp==NULL)
	{
		printf("Virtual Keyboard Bitmap Error: %s\n",SDL_GetError());
		return -1;
	}
	ksur=SDL_DisplayFormat(tmp);
	SDL_FreeSurface(tmp);

	tmp = SDL_LoadBMP(tmpchar2);
	
	if (tmp==NULL)
	{
		printf("Virtual Keyboard Bitmap Error: %s\n",SDL_GetError());
		return -1;
	}
	ksurHires=SDL_DisplayFormat(tmp);
	SDL_FreeSurface(tmp);

	canvas=SDL_DisplayFormat(ksur);
	canvasHires=SDL_DisplayFormat(ksurHires);

#if defined(__PSP2__) || defined(__SWITCH__)
	snprintf(tmpchar, 256, "%s%s", DATA_PREFIX, vkbdShiftFileName);
	snprintf(tmpchar2, 256, "%s%s", DATA_PREFIX, vkbdShiftHiresFileName);
#else
#ifdef GP2X
	snprintf(tmpchar, 256, "%s/data/%s", launchDir, vkbdShiftFileName);
	snprintf(tmpchar2, 256, "%s/data/%s", launchDir, vkbdShiftHiresFileName);
#else
#ifdef GIZMONDO
	snprintf(tmpchar, 256, "%s", "\\SD Card\\uae4all\\data\\%s",vkbdShiftFileName);
	snprintf(tmpchar2, 256, "%s", "\\SD Card\\uae4all\\data\\%s",vkbdShiftHiresFileName);
#else
	snprintf(tmpchar, 256, "%s%s", DATA_PREFIX, vkbdShiftFileName);
	snprintf(tmpchar2, 256, "%s%s", DATA_PREFIX, vkbdShiftHiresFileName);
#endif
#endif
#endif
	
	tmp = SDL_LoadBMP(tmpchar);

	if (tmp==NULL)
	{
		printf("Virtual Keyboard Bitmap Error: %s\n",SDL_GetError());
		return -1;
	}
	ksurShift=SDL_DisplayFormat(tmp);
	SDL_FreeSurface(tmp);
	
	tmp = SDL_LoadBMP(tmpchar2);

	if (tmp==NULL)
	{
		printf("Virtual Keyboard Bitmap Error: %s\n",SDL_GetError());
		return -1;
	}
	ksurShiftHires=SDL_DisplayFormat(tmp);
	SDL_FreeSurface(tmp);

	const int alpha_table[4] = { 64, 128, 192, 255 };
	vkbd_transparency = alpha_table[mainMenu_vkbdTransparency % 4];
	SDL_SetAlpha(canvas, SDL_SRCALPHA | SDL_RLEACCEL, vkbd_transparency);
	SDL_SetAlpha(canvasHires, SDL_SRCALPHA | SDL_RLEACCEL, vkbd_transparency);

	vkbd_actual=0;
#if !defined(__PSP2__) && !defined(__SWITCH__)
	vkbd_redraw();
#endif
	for (int i=0; i<NUM_STICKY; i++)
	{
		vkbd_sticky_key[i].stuck=false;
	}
	SDL_Surface *vkbd_target = prSDLScreen;
	vkbd_x=(vkbd_target->w-ksur->w)/2;
	if (mainMenu_vkbdPosition == 1)
		vkbd_y = 0;
	else if (mainMenu_vkbdPosition == 2)
		vkbd_y = (vkbd_target->h - ksur->h) / 2;
	else
		vkbd_y = vkbd_target->h - ksur->h;
	vkbd_mode=0;
	vkbd_move=0;
	vkbd_last_press_time=0;
	vkbd_last_move_time=0;
	vkbd_key=KEYCODE_NOTHING;
	vkbd_button2=(SDLKey)0;
	vkbd_keysave=KEYCODE_NOTHING;
	return 0;
#endif
}

void vkbd_quit(void)
{
#ifdef __PSP2__
	vkbd_free_surfaces();
#else
	if (ksurShift) { SDL_FreeSurface(ksurShift); ksurShift = NULL; }
	if (ksurShiftHires) { SDL_FreeSurface(ksurShiftHires); ksurShiftHires = NULL; }
	if (ksur) { SDL_FreeSurface(ksur); ksur = NULL; }
	if (ksurHires) { SDL_FreeSurface(ksurHires); ksurHires = NULL; }
	if (canvas) { SDL_FreeSurface(canvas); canvas = NULL; }
	if (canvasHires) { SDL_FreeSurface(canvasHires); canvasHires = NULL; }
#endif
	vkbd_mode=0;
	for (int i=0; i<NUM_STICKY; i++)
	{
		vkbd_sticky_key[i].stuck=false;
	}
}

void vkbd_redraw(void)
{
	SDL_Rect r;
	SDL_Surface *toDraw;
	SDL_Surface *myCanvas;
#ifdef __PSP2__
	SDL_Surface *vkbd_target = NULL;
	int visible_w = 0, visible_h = 0, is_hires = 0, is_hd = 0;
	vkbd_compute_target(&vkbd_target, NULL, NULL, &visible_w, &visible_h, &is_hires, &is_hd);
	if (!vkbd_target) return;

	if (!ksur || !canvas || !ksurHD || !canvasHD ||
		mainMenu_vkbdLanguage != vkbd_built_lang || mainMenu_vkbdStyle != vkbd_built_style) {
		if (vkbd_build_surfaces() != 0)
			return;
	} else if (mainMenu_vkbdTransparency != vkbd_built_cfg_trans) {
		vkbd_apply_surface_alpha();
	}

	int shifted = (vkbd_sticky_key[0].stuck || vkbd_sticky_key[1].stuck) ? 1 : 0;
	if (is_hd) {
		toDraw = shifted ? ksurShiftHD : ksurHD;
		myCanvas = canvasHD;
		vkbd_scale_x = 2;
		vkbd_scale_y = 2;
		vkbd_header_h = 20;
	} else if (is_hires) {
		toDraw = shifted ? ksurShiftHires : ksurHires;
		myCanvas = canvasHires;
		vkbd_scale_x = 2;
		vkbd_scale_y = 1;
		vkbd_header_h = 10;
	} else {
		toDraw = shifted ? ksurShift : ksur;
		myCanvas = canvas;
		vkbd_scale_x = 1;
		vkbd_scale_y = 1;
		vkbd_header_h = 10;
	}
	if (!toDraw || !myCanvas) return;

	vkbd_hd_active = is_hd;
	r.x = 0;
	r.y = 0;
	r.w = toDraw->w;
	r.h = toDraw->h;
	vkbd_blit_safe(toDraw, myCanvas, &r, 0);
	vkbd_draw_sticky_overlays(myCanvas, vkbd_scale_x, vkbd_scale_y, vkbd_header_h, 1);

	if (vkbd_last_hd != is_hd || vkbd_last_pos != mainMenu_vkbdPosition || abs(vkbd_last_vis_h - visible_h) > 8) {
		vkbd_last_hd = is_hd;
		vkbd_last_pos = mainMenu_vkbdPosition;
		vkbd_last_vis_h = visible_h;
		vkbd_y_manual = 0;
	}

	if (!vkbd_y_manual) {
		if (mainMenu_vkbdPosition == 1)
			vkbd_y = 0;
		else if (mainMenu_vkbdPosition == 2)
			vkbd_y = (visible_h - myCanvas->h) / 2;
		else
			vkbd_y = visible_h - myCanvas->h;
	}
	if (vkbd_y < 0)
		vkbd_y = 0;
	if (vkbd_y > visible_h - myCanvas->h)
		vkbd_y = visible_h - myCanvas->h;
	if (vkbd_y > vkbd_target->h - myCanvas->h)
		vkbd_y = vkbd_target->h - myCanvas->h;
	if (vkbd_y < 0)
		vkbd_y = 0;

	vkbd_x = (visible_w - myCanvas->w) / 2;
	if (vkbd_x < 0)
		vkbd_x = 0;
	if (vkbd_x > vkbd_target->w - myCanvas->w)
		vkbd_x = vkbd_target->w - myCanvas->w;
	if (vkbd_x < 0)
		vkbd_x = 0;

	r.x = vkbd_x;
	r.y = vkbd_y;
	r.w = myCanvas->w;
	r.h = myCanvas->h;
	vkbd_blit_safe(myCanvas, vkbd_target, &r, 1);
#else
	if (mainMenu_displayHires)
	{
		if (vkbd_sticky_key[0].stuck || vkbd_sticky_key[1].stuck)			
			toDraw=ksurShiftHires;
		else
			toDraw=ksurHires;
			myCanvas=canvasHires;
	}
	else
	{
		if (vkbd_sticky_key[0].stuck || vkbd_sticky_key[1].stuck)
			toDraw=ksurShift;
		else
			toDraw=ksur;
			myCanvas=canvas;
	}

	r.x=0;
	r.y=0;
	r.w=toDraw->w;
	r.h=toDraw->h;
	SDL_BlitSurface(toDraw,NULL,myCanvas,&r);

	Uint32 sticky_key_color=SDL_MapRGB(myCanvas->format, 0, 255, 0);
	for (int i=0; i<NUM_STICKY; i++) {
		if (vkbd_sticky_key[i].stuck==true) {
			int index = vkbd_sticky_key[i].index;
			if (mainMenu_displayHires)
			{
				r.x=2*vkbd_rect[index].rect.x+2;
				r.w=6;
			}
			else
			{
				r.x=vkbd_rect[index].rect.x+1;
				r.w=3;
			}
			r.y=vkbd_rect[index].rect.y+1;
			r.h=3;
			SDL_FillRect(myCanvas,&r,sticky_key_color);
		}
	}

	SDL_Surface *vkbd_target = prSDLScreen;
	int visible_w = vkbd_target->w;
	int visible_h = vkbd_target->h;

	if (mainMenu_vkbdPosition == 1)
		vkbd_y = 0;
	else if (mainMenu_vkbdPosition == 2)
		vkbd_y = (visible_h - myCanvas->h) / 2;
	else {
		if (vkbd_y > visible_h - myCanvas->h || vkbd_y <= 0)
			vkbd_y = visible_h - myCanvas->h;
	}
	if (vkbd_y < 0)
		vkbd_y = 0;
	if (vkbd_y > vkbd_target->h - myCanvas->h)
		vkbd_y = vkbd_target->h - myCanvas->h;

	vkbd_x = (visible_w - myCanvas->w) / 2;
	if (vkbd_x < 0)
		vkbd_x = 0;
	if (vkbd_x > vkbd_target->w - myCanvas->w)
		vkbd_x = vkbd_target->w - myCanvas->w;

	r.x=vkbd_x;	
	r.y=vkbd_y;	
	r.w=myCanvas->w;
	r.h=myCanvas->h;

	SDL_BlitSurface(myCanvas,NULL,vkbd_target,&r);
#endif
}

void vkbd_transparency_up(void)
{
	switch (vkbd_transparency) 
	{
		case 255:
			vkbd_transparency=192;
			break;
		case 192:
			vkbd_transparency=128;
			break;
		case 128: 
			vkbd_transparency=64;
			break;
		case 64: 
			vkbd_transparency=255;
			break;
		default:
			vkbd_transparency=64;
			break;
	}		
#ifdef __PSP2__
	if (vkbd_transparency != 255) {
		if (canvas) SDL_SetAlpha(canvas, SDL_SRCALPHA, vkbd_transparency);
		if (canvasHires) SDL_SetAlpha(canvasHires, SDL_SRCALPHA, vkbd_transparency);
		if (canvasHD) SDL_SetAlpha(canvasHD, SDL_SRCALPHA, vkbd_transparency);
	} else {
		if (canvas) SDL_SetAlpha(canvas, 0, 255);
		if (canvasHires) SDL_SetAlpha(canvasHires, 0, 255);
		if (canvasHD) SDL_SetAlpha(canvasHD, 0, 255);
	}
#else
	if (vkbd_transparency != 255)
	{
		SDL_SetAlpha(canvas, SDL_SRCALPHA | SDL_RLEACCEL, vkbd_transparency);		
		SDL_SetAlpha(canvasHires, SDL_SRCALPHA | SDL_RLEACCEL, vkbd_transparency);		
	}
	else
	{
	 	SDL_SetAlpha(canvas, 0, 255);
	 	SDL_SetAlpha(canvasHires, 0, 255);
	}
#endif
}	

void vkbd_transparency_down(void)
{
	switch (vkbd_transparency) 
	{
		case 255:
			vkbd_transparency=64;
			break;
		case 192:
			vkbd_transparency=255;
			break;
		case 128: 
			vkbd_transparency=192;
			break;
	 	case 64:
			vkbd_transparency=128;
			break;
		default:
			vkbd_transparency=255;
			break;
	}		
#ifdef __PSP2__
	if (vkbd_transparency != 255) {
		if (canvas) SDL_SetAlpha(canvas, SDL_SRCALPHA, vkbd_transparency);
		if (canvasHires) SDL_SetAlpha(canvasHires, SDL_SRCALPHA, vkbd_transparency);
		if (canvasHD) SDL_SetAlpha(canvasHD, SDL_SRCALPHA, vkbd_transparency);
	} else {
		if (canvas) SDL_SetAlpha(canvas, 0, 255);
		if (canvasHires) SDL_SetAlpha(canvasHires, 0, 255);
		if (canvasHD) SDL_SetAlpha(canvasHD, 0, 255);
	}
#else
	if (vkbd_transparency != 255)
	{
		SDL_SetAlpha(canvas, SDL_SRCALPHA | SDL_RLEACCEL, vkbd_transparency);		
		SDL_SetAlpha(canvasHires, SDL_SRCALPHA | SDL_RLEACCEL, vkbd_transparency);		
	}
	else
	{
	 	SDL_SetAlpha(canvas, 0, 255);
	 	SDL_SetAlpha(canvasHires, 0, 255);				
	}
#endif
}	


void vkbd_displace_up(void)
{
#ifdef __PSP2__
	int step = (vkbd_scale_y >= 2) ? 8 : 4;
	if (vkbd_y > step - 1)
		vkbd_y -= step;
	else
		vkbd_y = 0;
	vkbd_y_manual = 1;
#else
	if (vkbd_y>3)
		vkbd_y-=4;
	else
		vkbd_y=0;
#endif
}

void vkbd_displace_down(void)
{
#ifdef __PSP2__
	int vis_h = 0, is_hd = 0;
	vkbd_compute_target(NULL, NULL, NULL, NULL, &vis_h, NULL, &is_hd);
	SDL_Surface *cur = is_hd ? ksurHD : ksur;
	int cur_h = cur ? cur->h : 73;
	int step = (vkbd_scale_y >= 2) ? 8 : 4;
	if (vkbd_y < vis_h - cur_h - (step - 1))
		vkbd_y += step;
	else
		vkbd_y = vis_h - cur_h;
	if (vkbd_y < 0) vkbd_y = 0;
	vkbd_y_manual = 1;
#else
	int visible_h = prSDLScreen ? prSDLScreen->h : mainMenu_displayedLines;
	if (vkbd_y < visible_h - ksur->h - 3)
		vkbd_y += 4;
	else
		vkbd_y = visible_h - ksur->h;
#endif
}

int vkbd_touch_xy_to_actual(float touch_x, float touch_y)
{
	int x = 0;
	int y = 0;
	int x_offset = 0;
	int y_offset = 0;
	float scaled_width = 0;
	float scaled_height = 0;
#ifdef __PSP2__
	int display_width = 960;
	int display_height = 544;
	SDL_Surface *vkbd_target = NULL;
	int is_hd = 0;
	vkbd_compute_target(&vkbd_target, NULL, NULL, NULL, NULL, NULL, &is_hd);
	if (is_hd)
		vita_get_display_geometry(&x_offset, &y_offset, &scaled_width, &scaled_height);
	else
		vita_get_emu_display_geometry(&x_offset, &y_offset, &scaled_width, &scaled_height);
	if (!vkbd_target || scaled_width <= 0.0f || scaled_height <= 0.0f)
		return -1;
	int surface_w = vkbd_target->w;
	int surface_h = vkbd_target->h;
	x = (int)(((((touch_x * display_width) - x_offset) * surface_w) / scaled_width));
	y = (int)(((((touch_y * display_height) - y_offset) * surface_h) / scaled_height));
	x = (x - vkbd_x) / (vkbd_scale_x > 0 ? vkbd_scale_x : 1);
	y = (y - vkbd_y - vkbd_header_h) / (vkbd_scale_y > 0 ? vkbd_scale_y : 1);
#else
	int display_width = 1280;
	int display_height = 720;
	if (mainMenu_shader == 0) {
		int screen_width;
		int screen_height;
		screen_width = visibleAreaWidth;
		if (mainMenu_displayHires)
			screen_height = 2 * mainMenu_displayedLines;			
		else
			screen_height = mainMenu_displayedLines;
		int scale_factor = MIN(display_height / screen_height, display_width / screen_width);
		scaled_height = scale_factor * screen_height;
		scaled_width = scale_factor * screen_width;
	} else {
		scaled_height = display_height;
		if (mainMenu_displayHires)
				scaled_width = ((visibleAreaWidth * display_height) / (float) (2 * mainMenu_displayedLines));
		else
				scaled_width = ((visibleAreaWidth * display_height) / (float) (mainMenu_displayedLines));
	}
	x_offset = (display_width - scaled_width) / 2;
	y_offset = (display_height - scaled_height) / 2;
	int surface_w = (prSDLScreen != NULL) ? prSDLScreen->w : visibleAreaWidth;
	int surface_h = (prSDLScreen != NULL) ? prSDLScreen->h : mainMenu_displayedLines;
	x = (((touch_x * display_width) - x_offset) * surface_w) / scaled_width;
	y = (((touch_y * display_height) - y_offset) * surface_h) / scaled_height;
	x -= vkbd_x;
	y -= vkbd_y;
	if (mainMenu_displayHires)
		x /= 2;
#endif

	for (int i = 0; i < 95; i++)
	{
		if (vkbd_rect[i].rect.w <= 0 || vkbd_rect[i].rect.h <= 0)
			continue;
		int x_min = vkbd_rect[i].rect.x;
		int y_min = vkbd_rect[i].rect.y;
		int x_max = x_min + vkbd_rect[i].rect.w;
		int y_max = y_min + vkbd_rect[i].rect.h;
		if (x >= x_min-1 && x <= x_max && y >= y_min-1 && y <= y_max)
			return i;
	}
	return -1;
}

int vkbd_process(void)
{
	Uint32 now=SDL_GetTicks();
#ifndef __PSP2__
	SDL_Rect r;
#endif
	
	vkbd_redraw();

#ifdef __PSP2__
	SDL_Surface *vkbd_target = NULL;
	vkbd_compute_target(&vkbd_target, NULL, NULL, NULL, NULL, NULL, NULL);
	if (vkbd_touch_x != -1 && vkbd_touch_y != -1) {
		int new_vkbd_actual = vkbd_touch_xy_to_actual(vkbd_touch_x, vkbd_touch_y);
		if (new_vkbd_actual != -1)
		{
			vkbd_actual = new_vkbd_actual;
			vkbd_move = VKBD_BUTTON;
			if (vkbd_target) {
				Uint32 c_press = SDL_MapRGB(vkbd_target->format, 56, 189, 248);
				Uint32 c_press_hi = SDL_MapRGB(vkbd_target->format, 255, 255, 255);
				vkbd_draw_key_highlight(vkbd_target, vkbd_actual, c_press, c_press_hi);
			}
		}
	}
#else
	if (vkbd_touch_x != -1 && vkbd_touch_y != -1) {
		int new_vkbd_actual = vkbd_touch_xy_to_actual(vkbd_touch_x, vkbd_touch_y);
		if (new_vkbd_actual != -1)
		{
			vkbd_actual = new_vkbd_actual;
			vkbd_move = VKBD_BUTTON;
			if (mainMenu_displayHires)
			{
				r.x=vkbd_x+2*vkbd_rect[vkbd_actual].rect.x;
				r.w=2*vkbd_rect[vkbd_actual].rect.w;
			}
			else
			{
				r.x=vkbd_x+vkbd_rect[vkbd_actual].rect.x;
				r.w=vkbd_rect[vkbd_actual].rect.w;
			}
			r.y=vkbd_y+vkbd_rect[vkbd_actual].rect.y;
			r.h=vkbd_rect[vkbd_actual].rect.h;
			SDL_FillRect(prSDLScreen,&r,vkbd_color);
		}
	}
#endif

	if (vkbd_move&VKBD_BUTTON)
	{
		vkbd_move=0;
		int amigaKeyCode=vkbd_rect[vkbd_actual].key;
		for (int i=0; i<NUM_STICKY; i++) 
		{
			if (amigaKeyCode == vkbd_sticky_key[i].code) 
			{
				if (vkbd_sticky_key[i].can_switch) 
				{
					vkbd_sticky_key[i].stuck=!vkbd_sticky_key[i].stuck;
					vkbd_sticky_key[i].can_switch=false;
					return amigaKeyCode;
				}
				else return (KEYCODE_NOTHING);
			}
		}
		return amigaKeyCode;
	}
	
	if (vkbd_move&VKBD_BUTTON_BACKSPACE)
	{
		vkbd_move=0;
		return AK_BS;
	}
	if (vkbd_move&VKBD_BUTTON_SHIFT)
	{
		vkbd_move=0;
		if (vkbd_sticky_key[0].can_switch)
		{
			vkbd_sticky_key[0].stuck=!vkbd_sticky_key[0].stuck;
			vkbd_sticky_key[0].can_switch=false;
			return(AK_LSH);
		} else
			return(KEYCODE_NOTHING);
	}
	if (vkbd_move&VKBD_BUTTON_RESET_STICKY)
	{
		vkbd_move=0;
		vkbd_reset_sticky_keys();
		return(KEYCODE_STICKY_RESET);
	}
	if (vkbd_move&VKBD_LEFT || vkbd_move&VKBD_RIGHT || vkbd_move&VKBD_UP || vkbd_move&VKBD_DOWN) 
	{
		if (vkbd_let_go_of_direction)
			vkbd_last_press_time=now;
		if (
				(
				now-vkbd_last_press_time>VKBD_MIN_HOLDING_TIME 
				&& now-vkbd_last_move_time>VKBD_MOVE_DELAY
				) 
				|| vkbd_let_go_of_direction
			) 
		{
			vkbd_last_move_time=now;
			if (vkbd_move&VKBD_LEFT)
				vkbd_actual=vkbd_rect[vkbd_actual].left;
			else if (vkbd_move&VKBD_RIGHT)
				vkbd_actual=vkbd_rect[vkbd_actual].right;
			if (vkbd_move&VKBD_UP)
				vkbd_actual=vkbd_rect[vkbd_actual].up;
			else if (vkbd_move&VKBD_DOWN)
				vkbd_actual=vkbd_rect[vkbd_actual].down;
		}
		vkbd_let_go_of_direction=0;
	}
	else
		vkbd_let_go_of_direction=1;
		
#ifdef __PSP2__
	if (vkbd_target) {
		int pulse = ((now / 180) & 1) != 0;
		Uint32 c_outer = pulse ? SDL_MapRGB(vkbd_target->format, 255, 136, 0) : SDL_MapRGB(vkbd_target->format, 255, 204, 64);
		Uint32 c_inner = pulse ? SDL_MapRGB(vkbd_target->format, 255, 232, 160) : SDL_MapRGB(vkbd_target->format, 229, 37, 33);
		vkbd_draw_key_highlight(vkbd_target, vkbd_actual, c_outer, c_inner);
	}
#else
	if (mainMenu_displayHires)
	{
		r.x=vkbd_x+2*vkbd_rect[vkbd_actual].rect.x;
		r.w=2*vkbd_rect[vkbd_actual].rect.w;
	}
	else
	{
		r.x=vkbd_x+vkbd_rect[vkbd_actual].rect.x;
		r.w=vkbd_rect[vkbd_actual].rect.w;
	}
	r.y=vkbd_y+vkbd_rect[vkbd_actual].rect.y;
	r.h=vkbd_rect[vkbd_actual].rect.h;
	if (!vkbd_just_blinked)
	{	
		SDL_FillRect(prSDLScreen,&r,vkbd_color);
		vkbd_just_blinked=1;
	}
	else
	{
		vkbd_just_blinked=0;
	}
#endif
	return KEYCODE_NOTHING;
}
#endif
