 /*
  * UAE - The Un*x Amiga Emulator
  *
  * Screen drawing functions
  *
  * Copyright 1995-2000 Bernd Schmidt
  * Copyright 1995 Alessandro Bissacco
  * Copyright 2000,2001 Toni Wilen
  */

#define UNROLL_PFIELD

/* There are a couple of concepts of "coordinates" in this file.
   - DIW coordinates
   - DDF coordinates (essentially cycles, resolution lower than lores by a factor of 2)
   - Pixel coordinates
     * in the Amiga's resolution as determined by BPLCON0 ("Amiga coordinates")
     * in the window resolution as determined by the preferences ("window coordinates").
     * in the window resolution, and with the origin being the topmost left corner of
       the window ("native coordinates")
   One note about window coordinates.  The visible area depends on the width of the
   window, and the centering code.  The first visible horizontal window coordinate is
   often _not_ 0, but the value of VISIBLE_LEFT_BORDER instead.

   One important thing to remember: DIW coordinates are in the lowest possible
   resolution.

   To prevent extremely bad things (think pixels cut in half by window borders) from
   happening, all ports should restrict window widths to be multiples of 16 pixels.  */

#include "sysconfig.h"
#include "sysdeps.h"
#include <ctype.h>
#include <assert.h>
#include "config.h"
#ifdef __PSP2__
#include "vita_filters.h"
#endif
#include "uae.h"
#include "options.h"
#include "thread.h"
#include "memory-uae.h"
#include "custom.h"
#include "m68k/m68k_intrf.h"
#include "xwin.h"
#include "autoconf.h"
#include "gui.h"
#include "drawing.h"
#include "savestate.h"
#include "sound.h"
#include "debug_uae4all.h"
#include <sys/time.h>
#include <time.h>
#include "menu_config.h"
#include "menu.h"

#ifdef USE_DRAWING_EXTRA_INLINE
#define _INLINE_ __inline__
#else
#define _INLINE_ 
#endif

#define GFXVIDINFO_PIXBYTES 2
//#define GFXVIDINFO_WIDTH 320
//#if defined(__PSP2__) || defined(__SWITCH__)
//#define GFXVIDINFO_HEIGHT 240
//#else
#define GFXVIDINFO_HEIGHT 286
//#endif
#define MAXBLOCKLINES 286
//#define VISIBLE_LEFT_BORDER 72
//#define VISIBLE_RIGHT_BORDER 392
//#define LINETOSCR_X_ADJUST_BYTES 144

static int var_GFXVIDINFO_WIDTH = 320;
static int var_VISIBLE_LEFT_BORDER = 73;
static int var_VISIBLE_RIGHT_BORDER = 393;
static int var_LINETOSCR_X_ADJUST_BYTES = 144;

static char screenshot_filename_default[255] = { "" };
char *screenshot_filename = (char *) &screenshot_filename_default[0];

int init_display_area_auto(int newWidth)
{
	int max_units = max_diwlastword;
	if (!displayAutoMode)
		return 0;
	if (max_units < 2)
		max_units = 412;
	if (prSDLScreen != NULL) {
		int pitch_units = (int)(prSDLScreen->pitch / GFXVIDINFO_PIXBYTES);
		int surface_units = mainMenu_displayHires ? (pitch_units >> 1) : pitch_units;
		if (surface_units < max_units)
			max_units = surface_units;
	}
	if (max_units < 1)
		max_units = 1;
	var_GFXVIDINFO_WIDTH = max_units;
	var_VISIBLE_LEFT_BORDER = 0;
	var_VISIBLE_RIGHT_BORDER = max_units;
	var_LINETOSCR_X_ADJUST_BYTES = 0;
	return 1;
}

// newWidth is always in LORES
void InitDisplayArea(int newWidth)
{
	int deltaToBorder = newWidth - 320;

	if (init_display_area_auto (newWidth))
		return;

	var_GFXVIDINFO_WIDTH = newWidth;
	var_VISIBLE_LEFT_BORDER = 73 - (deltaToBorder >> 1);
	var_VISIBLE_RIGHT_BORDER = 393 + (deltaToBorder >> 1);
	var_LINETOSCR_X_ADJUST_BYTES = GFXVIDINFO_PIXBYTES * var_VISIBLE_LEFT_BORDER;
}


/* The shift factor to apply when converting between Amiga coordinates and window
   coordinates.  Zero if the resolution is the same, positive if window coordinates
   have a higher resolution (i.e. we're stretching the image), negative if window
   coordinates have a lower resolution (i.e. we're shrinking the image).  */
static int res_shift;

static int interlace_seen = 0;
extern int drawfinished;

extern SDL_Surface *prSDLScreen;

/* Lookup tables for dual playfields.  The dblpf_*1 versions are for the case
   that playfield 1 has the priority, dbplpf_*2 are used if playfield 2 has
   priority.  If we need an array for non-dual playfield mode, it has no number.  */
/* The dbplpf_ms? arrays contain a shift value.  plf_spritemask is initialized
   to contain two 16 bit words, with the appropriate mask if pf1 is in the
   foreground being at bit offset 0, the one used if pf2 is in front being at
   offset 16.  */
static int dblpf_ms1[256], dblpf_ms2[256], dblpf_ms[256];
static int dblpf_ind1[256], dblpf_ind2[256];
static int dblpf_2nd1[256], dblpf_2nd2[256];
static int dblpf_ind1_aga[256], dblpf_ind2_aga[256];
static int dblpfofs[] = { 0, 2, 4, 8, 16, 32, 64, 128 };
static uae_u32 clxtab[256];

static int sprite_col_nat[65536];
static int sprite_col_at[65536];
static int sprite_bit[65536];

/* Video buffer description structure. Filled in by the graphics system
 * dependent code. */
/* OCS/ECS color lookup table. */
xcolnr xcolors[4096];
/* AGA mode color lookup tables */
unsigned int xredcolors[256], xgreencolors[256], xbluecolors[256];

struct color_entry colors_for_drawing;

/* The size of these arrays is pretty arbitrary; it was chosen to be "more
   than enough".  The coordinates used for indexing into these arrays are
   almost, but not quite, Amiga coordinates (there's a constant offset).  */
union {
    /* Let's try to align this thing. */
    double uupzuq;
    long int cruxmedo;
    uae_u8 apixels[MAX_PIXELS_PER_LINE * 2];
    uae_u16 apixels_w[MAX_PIXELS_PER_LINE * 2 / 2];
    uae_u32 apixels_l[MAX_PIXELS_PER_LINE * 2 / 4];
} pixdata UAE4ALL_ALIGN;

uae_u16 spixels[MAX_SPR_PIXELS];
/* Eight bits for every pixel.  */
union sps_union spixstate;

static uae_u32 ham_linebuf[MAX_PIXELS_PER_LINE * 2];
static uae_u8 spriteagadpfpixels[MAX_PIXELS_PER_LINE * 2]; /* AGA dualplayfield sprite */

char *xlinebuffer;

static int *amiga2aspect_line_map, *native2amiga_line_map;
static char *row_map[gfxHeight + 1] UAE4ALL_ALIGN;
static int max_drawn_amiga_line;

/* line_draw_funcs: pfield_do_linetoscr, pfield_do_fill_line */
typedef void (*line_draw_func)(int, int);

#define LINE_UNDECIDED 1
#define LINE_DECIDED 2
#define LINE_DONE 7

static int linestate_first_undecided = 0;

uae_u8 line_data[(MAXVPOS + 1) * 2][MAX_PLANES * MAX_WORDS_PER_LINE * 2] UAE4ALL_ALIGN;

/* Centering variables.  */
static int min_diwstart, max_diwstop;
static int thisframe_y_adjust;
static int thisframe_y_adjust_real, max_ypos_thisframe, min_ypos_for_screen;
static int extra_y_adjust;
int moveX = 0, moveY = 0;

int displayAutoMode = 0;
struct AutoDisplayRect autoDisplayRect;
static int auto_display_timer = 0;
static int auto_display_status_width = 0;
static int auto_display_area_lines = 0;
static struct AutoDisplayRect last_cleared_auto_rect;
int auto_display_needs_clear = 1;

void reset_auto_display (void)
{
    autoDisplayRect.left = 0;
    autoDisplayRect.width = 0;
    autoDisplayRect.top = 0;
    autoDisplayRect.height = 0;
    autoDisplayRect.hires = 0;
    autoDisplayRect.valid = 0;
    auto_display_timer = 0;
    auto_display_status_width = 0;
    auto_display_area_lines = 0;
    auto_display_needs_clear = 1;
    memset(&last_cleared_auto_rect, 0, sizeof(last_cleared_auto_rect));
}

/* A frame counter that forces a redraw after at least one skipped frame in
   interlace mode.  */
static int last_redraw_point;

/* These are generated by the drawing code from the line_decisions array for
   each line that needs to be drawn.  These are basically extracted out of
   bit fields in the hardware registers.  */
static int bplehb, bplham, bpldualpf, bpldualpfpri, bpldualpf2of, bplplanecnt, bplres;
static int plf1pri, plf2pri, bplxor;
static uae_u32 plf_sprite_mask;
static int sbasecol[2];

int framecnt = 0, fs_framecnt = 0;

/* Calculate idle time (time to wait for vsync) */
int idletime_frames = 0;
unsigned long idletime_time = 0;
int idletime_percent = 0;
#define IDLETIME_FRAMES 25
unsigned long time_per_frame = 20000; // Default for PAL (50 Hz): 20000 ns

void adjust_idletime(unsigned long ns_waited)
{
  idletime_frames++;
  idletime_time += ns_waited;
  if(idletime_frames >= IDLETIME_FRAMES)
  {
    unsigned long ns_per_frames = time_per_frame * idletime_frames * (1 + prefs_gfx_framerate);
    idletime_percent = idletime_time * 100 / ns_per_frames;
    if(idletime_percent < 0)
      idletime_percent = 0;
    else if(idletime_percent > 100)
      idletime_percent = 100;
    idletime_time = 0;
    idletime_frames = 0;
  }
}

static __inline__ void count_frame (void)
{
	switch(prefs_gfx_framerate)
	{
		case 0: // draw every frame (Limiting is done by waiting for vsync...)
			fs_framecnt = 0;
			break;
			
		case 1: // draw every second frame
			fs_framecnt++;
			if (fs_framecnt > 1)
				fs_framecnt = 0;
      break;  
   }
}

int coord_native_to_amiga_x (int x)
{
  if(mainMenu_displayHires)
  {
    x += (var_VISIBLE_LEFT_BORDER << 1);
    return x + 2*DISPLAY_LEFT_SHIFT - 2*DIW_DDF_OFFSET;
  }
  else
  {
    x += var_VISIBLE_LEFT_BORDER;
    x <<= 1;
    return x + 2*DISPLAY_LEFT_SHIFT - 2*DIW_DDF_OFFSET;
  }
}

int coord_native_to_amiga_y (int y)
{
    return native2amiga_line_map[y] + thisframe_y_adjust - minfirstline;
}

static __inline__ int res_shift_from_window (int x)
{
    if (res_shift >= 0)
		return x >> res_shift;
    return x << -res_shift;
}

static __inline__ int res_shift_from_amiga (int x)
{
    if (res_shift >= 0)
		return x << res_shift;
    return x >> -res_shift;
}

void notice_screen_contents_lost (void)
{
}

static struct decision *dp_for_drawing;
static struct draw_info *dip_for_drawing;

/* Record DIW of the current line for use by centering code.  */
void record_diw_line (int first, int last)
{
    if (last > max_diwstop)
		max_diwstop = last;
    if (first < min_diwstart)
		min_diwstart = first;
}

/*
 * Screen update macros/functions
 */

/* The important positions in the line: where do we start drawing the left border,
   where do we start drawing the playfield, where do we start drawing the right border.
   All of these are forced into the visible window (VISIBLE_LEFT_BORDER .. VISIBLE_RIGHT_BORDER).
   PLAYFIELD_START and PLAYFIELD_END are in window coordinates.  */
static int playfield_start, playfield_end;
static int real_playfield_start, real_playfield_end;
static int pixels_offset;
static int src_pixel, ham_src_pixel;
/* How many pixels in window coordinates which are to the left of the left border.  */
static int unpainted;
static int seen_sprites;

#define TYPE uae_u16

#define LNAME linetoscr_16
#define SRC_INC 1
#define HDOUBLE 0
#define AGA 0
#include "linetoscr.h"

#define LNAME linetoscr_16_stretch1
#define SRC_INC 1
#define HDOUBLE 1
#define AGA 0
#include "linetoscr.h"

#define LNAME linetoscr_16_shrink1
#define SRC_INC 2
#define HDOUBLE 0
#define AGA 0
#include "linetoscr.h"

#define LNAME linetoscr_16_aga
#define SRC_INC 1
#define HDOUBLE 0
#define AGA 1
#include "linetoscr.h"

#define LNAME linetoscr_16_stretch1_aga
#define SRC_INC 1
#define HDOUBLE 1
#define AGA 1
#include "linetoscr.h"

#define LNAME linetoscr_16_shrink1_aga
#define SRC_INC 2
#define HDOUBLE 0
#define AGA 1
#include "linetoscr.h"

static void pfield_do_linetoscr_0_640 (int start, int stop)
{
	int local_res_shift = 1 - bplres; // stretch LORES, nothing for HIRES, shrink for SUPERHIRES
	start = start << 1;
	stop = stop << 1;

	if (currprefs.chipset_mask & CSMASK_AGA)
	{
		if (local_res_shift == 0)
			src_pixel = linetoscr_16_aga (src_pixel, start, stop);
		else if (local_res_shift == 1)
			src_pixel = linetoscr_16_stretch1_aga (src_pixel, start, stop);
		else //if (local_res_shift == -1)
			src_pixel = linetoscr_16_shrink1_aga (src_pixel, start, stop);
	}
	else
	{
		if (local_res_shift == 0)
			src_pixel = linetoscr_16 (src_pixel, start, stop);
		else if (local_res_shift == 1)
			src_pixel = linetoscr_16_stretch1 (src_pixel, start, stop);
		else //if (local_res_shift == -1)
			src_pixel = linetoscr_16_shrink1 (src_pixel, start, stop);
	}
}

static void pfield_do_linetoscr_0 (int start, int stop)
{
	if (currprefs.chipset_mask & CSMASK_AGA)
	{
		if (res_shift == 0)
			src_pixel = linetoscr_16_aga (src_pixel, start, stop);
		else if (res_shift == 1)
			src_pixel = linetoscr_16_stretch1_aga (src_pixel, start, stop);
		else //if (res_shift == -1)
			src_pixel = linetoscr_16_shrink1_aga (src_pixel, start, stop);
	}
	else
	{
		if (res_shift == 0)
			src_pixel = linetoscr_16 (src_pixel, start, stop);
		else if (res_shift == 1)
			src_pixel = linetoscr_16_stretch1 (src_pixel, start, stop);
		else //if (res_shift == -1)
			src_pixel = linetoscr_16_shrink1 (src_pixel, start, stop);
	}
}


static void pfield_do_fill_line_0_640(int start, int stop)
{
	uae_u16 *b = &(((uae_u16 *)xlinebuffer)[start << 1]);
	xcolnr col = colors_for_drawing.acolors[0];
	int i;
	int max=(stop-start) << 1;
	for (i = 0; i < max; i++,b++)
		*b = col;
}

static void pfield_do_fill_line_0(int start, int stop)
{
	uae_u16 *b = &(((uae_u16 *)xlinebuffer)[start]);
	xcolnr col = colors_for_drawing.acolors[0];
	int i;
	int max=(stop-start);
	for (i = 0; i < max; i++,b++)
		*b = col;
}

static line_draw_func *pfield_do_linetoscr=(line_draw_func *)pfield_do_linetoscr_0;
static line_draw_func *pfield_do_fill_line=(line_draw_func *)pfield_do_fill_line_0;

/* Initialize the variables necessary for drawing a line.
 * This involves setting up start/stop positions and display window
 * borders.  */
static _INLINE_ void pfield_init_linetoscr (void)
{
	/* First, get data fetch start/stop in DIW coordinates.  */
	int ddf_left = (dp_for_drawing->plfleft << 1) + DIW_DDF_OFFSET;
	int ddf_right = (dp_for_drawing->plfright << 1) + DIW_DDF_OFFSET;

	/* Compute datafetch start/stop in pixels; native display coordinates.  */
	int native_ddf_left = coord_hw_to_window_x (ddf_left);
	int native_ddf_right = coord_hw_to_window_x (ddf_right);

	int linetoscr_diw_start = dp_for_drawing->diwfirstword;
	int linetoscr_diw_end = dp_for_drawing->diwlastword;

	if (dip_for_drawing->nr_sprites == 0) {
		if (linetoscr_diw_start < native_ddf_left)
			linetoscr_diw_start = native_ddf_left;
		if (linetoscr_diw_end > native_ddf_right)
			linetoscr_diw_end = native_ddf_right;
	}

	/* Perverse cases happen. */
	if (linetoscr_diw_end < linetoscr_diw_start)
		linetoscr_diw_end = linetoscr_diw_start;

	playfield_start = linetoscr_diw_start;
	playfield_end = linetoscr_diw_end;

	unpainted = var_VISIBLE_LEFT_BORDER < playfield_start ? 0 : var_VISIBLE_LEFT_BORDER - playfield_start;
	ham_src_pixel = MAX_PIXELS_PER_LINE + res_shift_from_window (playfield_start - native_ddf_left);
	unpainted = res_shift_from_window (unpainted);

	if (playfield_start < var_VISIBLE_LEFT_BORDER)
		playfield_start = var_VISIBLE_LEFT_BORDER;
	if (playfield_start > var_VISIBLE_RIGHT_BORDER)
		playfield_start = var_VISIBLE_RIGHT_BORDER;
	if (playfield_end < var_VISIBLE_LEFT_BORDER)
		playfield_end = var_VISIBLE_LEFT_BORDER;
	if (playfield_end > var_VISIBLE_RIGHT_BORDER)
		playfield_end = var_VISIBLE_RIGHT_BORDER;

	real_playfield_end = playfield_end;
	real_playfield_start = playfield_start;

	res_shift = -bplres;

	/* Now, compute some offsets.  */
	ddf_left -= DISPLAY_LEFT_SHIFT;
	ddf_left <<= bplres;
	pixels_offset = MAX_PIXELS_PER_LINE - ddf_left;

	src_pixel = MAX_PIXELS_PER_LINE + res_shift_from_window (playfield_start - native_ddf_left);
   
	if (dip_for_drawing->nr_sprites == 0)
		return;
	/* Must clear parts of apixels.  */
	if (linetoscr_diw_start < native_ddf_left) {
		int size = res_shift_from_window (native_ddf_left - linetoscr_diw_start);
		linetoscr_diw_start = native_ddf_left;
		uae4all_memclr (pixdata.apixels + MAX_PIXELS_PER_LINE - size, size);
	}
	if (linetoscr_diw_end > native_ddf_right) {
		int pos = res_shift_from_window (native_ddf_right - native_ddf_left);
		int size = res_shift_from_window (linetoscr_diw_end - native_ddf_right);
		linetoscr_diw_start = native_ddf_left;
		uae4all_memclr (pixdata.apixels + MAX_PIXELS_PER_LINE + pos, size);
	}
}

static __inline__ void fill_line (void)
{
    //int nints, nrem;
	unsigned int nints;
    int *start;
    xcolnr val;

	if(mainMenu_displayHires)
	{
		nints = var_GFXVIDINFO_WIDTH;
		start = (int *)(((char *)xlinebuffer) + ((var_VISIBLE_LEFT_BORDER << 1) * 2));
	}
	else
	{
		nints = (var_GFXVIDINFO_WIDTH + 1) / 2;
		start = (int *)(((char *)xlinebuffer) + (var_VISIBLE_LEFT_BORDER << 1));
	}

	val = colors_for_drawing.acolors[0];
	val |= val << 16;
	for (; nints >= 8; nints -= 8, start += 8) {
		*start = val;
		*(start+1) = val;
		*(start+2) = val;
		*(start+3) = val;
		*(start+4) = val;
		*(start+5) = val;
		*(start+6) = val;
		*(start+7) = val;
	}
	for (; nints > 0; nints--, start++)
		*start = val;
}

static void dummy_worker (int start, int stop)
{
}

static int ham_decode_pixel;
static unsigned int ham_lastcolor;
static unsigned int ham_lastcolor_pix0;
static int ham_firstpixel_in_line;

/* Decode HAM in the invisible portion of the display (left of VISIBLE_LEFT_BORDER),
   but don't draw anything in.  This is done to prepare HAM_LASTCOLOR for later,
   when decode_ham runs.  */
static void init_ham_decoding (void)
{
	int unpainted_amiga = res_shift_from_window (unpainted);
	ham_decode_pixel = src_pixel;
	ham_lastcolor = color_reg_get (&colors_for_drawing, 0);
	ham_firstpixel_in_line = 1;
	
	if (! bplham || (bplplanecnt != 6 && ((currprefs.chipset_mask & CSMASK_AGA) == 0 || bplplanecnt != 8))) {
		if (unpainted_amiga > 0) {
			int pv = pixdata.apixels[ham_decode_pixel + unpainted_amiga - 1];
			if (currprefs.chipset_mask & CSMASK_AGA)
				ham_lastcolor = colors_for_drawing.color_regs_aga[pv];
			else
				ham_lastcolor = colors_for_drawing.color_uae_regs_ecs[pv];
		}
	} else if (currprefs.chipset_mask & CSMASK_AGA) {
		if (bplplanecnt == 8) { /* AGA mode HAM8 */
			while (unpainted_amiga-- > 0) {
				if(ham_firstpixel_in_line)
					ham_lastcolor = ham_lastcolor_pix0;
				int pv = pixdata.apixels[ham_decode_pixel++];
				switch (pv & 0x3) {
					case 0x0: ham_lastcolor = colors_for_drawing.color_regs_aga[pv >> 2]; break;
					case 0x1: ham_lastcolor &= 0xFFFF03; ham_lastcolor |= (pv & 0xFC); break;
					case 0x2: ham_lastcolor &= 0x03FFFF; ham_lastcolor |= (pv & 0xFC) << 16; break;
					case 0x3: ham_lastcolor &= 0xFF03FF; ham_lastcolor |= (pv & 0xFC) << 8; break;
				}
				if(ham_firstpixel_in_line)
				{
					ham_lastcolor_pix0 = ham_lastcolor;
					ham_firstpixel_in_line = 0;
				}
			}
		} else if (bplplanecnt == 6) { /* AGA mode HAM6 */
			while (unpainted_amiga-- > 0) {
				if(ham_firstpixel_in_line)
					ham_lastcolor = ham_lastcolor_pix0;
				int pv = pixdata.apixels[ham_decode_pixel++];
				switch (pv & 0x30) {
					case 0x00: ham_lastcolor = colors_for_drawing.color_regs_aga[pv]; break;
					case 0x10: ham_lastcolor &= 0xFFFF00; ham_lastcolor |= (pv & 0xF) << 4; break;
					case 0x20: ham_lastcolor &= 0x00FFFF; ham_lastcolor |= (pv & 0xF) << 20; break;
					case 0x30: ham_lastcolor &= 0xFF00FF; ham_lastcolor |= (pv & 0xF) << 12; break;
				}
				if(ham_firstpixel_in_line)
				{
					ham_lastcolor_pix0 = ham_lastcolor;
					ham_firstpixel_in_line = 0;
				}
			}
		}
	} else {
		if (bplplanecnt == 6) { /* OCS/ECS mode HAM6 */
			while (unpainted_amiga-- > 0) {
				if(ham_firstpixel_in_line)
					ham_lastcolor = ham_lastcolor_pix0;
				int pv = pixdata.apixels[ham_decode_pixel++];
				switch (pv & 0x30) {
					case 0x00: ham_lastcolor = colors_for_drawing.color_uae_regs_ecs[pv]; break;
					case 0x10: ham_lastcolor &= 0xFF0; ham_lastcolor |= (pv & 0xF); break;
					case 0x20: ham_lastcolor &= 0x0FF; ham_lastcolor |= (pv & 0xF) << 8; break;
					case 0x30: ham_lastcolor &= 0xF0F; ham_lastcolor |= (pv & 0xF) << 4; break;
				}
				if(ham_firstpixel_in_line)
				{
					ham_lastcolor_pix0 = ham_lastcolor;
					ham_firstpixel_in_line = 0;
				}
			}
		}
	}
}

static void decode_ham (int pix, int stoppos)
{
	int todraw_amiga = res_shift_from_window (stoppos - pix);
	
	if (! bplham || (bplplanecnt != 6 && ((currprefs.chipset_mask & CSMASK_AGA) == 0 || bplplanecnt != 8))) {
		while (todraw_amiga-- > 0) {
			int pv = pixdata.apixels[ham_decode_pixel];
			if (currprefs.chipset_mask & CSMASK_AGA)
				ham_lastcolor = colors_for_drawing.color_regs_aga[pv];
			else
				ham_lastcolor = colors_for_drawing.color_uae_regs_ecs[pv];
			
			ham_linebuf[ham_decode_pixel++] = ham_lastcolor;
		}
	} else if (currprefs.chipset_mask & CSMASK_AGA) {
		if (bplplanecnt == 8) { /* AGA mode HAM8 */
			while (todraw_amiga-- > 0) {
				if(ham_firstpixel_in_line)
					ham_lastcolor = ham_lastcolor_pix0;
				int pv = pixdata.apixels[ham_decode_pixel];
				switch (pv & 0x3) {
					case 0x0: ham_lastcolor = colors_for_drawing.color_regs_aga[pv >> 2]; break;
					case 0x1: ham_lastcolor &= 0xFFFF03; ham_lastcolor |= (pv & 0xFC); break;
					case 0x2: ham_lastcolor &= 0x03FFFF; ham_lastcolor |= (pv & 0xFC) << 16; break;
					case 0x3: ham_lastcolor &= 0xFF03FF; ham_lastcolor |= (pv & 0xFC) << 8; break;
				}
				if(ham_firstpixel_in_line)
				{
					ham_lastcolor_pix0 = ham_lastcolor;
					ham_firstpixel_in_line = 0;
				}
				ham_linebuf[ham_decode_pixel++] = ham_lastcolor;
			}
		} else if (bplplanecnt == 6) { /* AGA mode HAM6 */
			while (todraw_amiga-- > 0) {
				if(ham_firstpixel_in_line)
					ham_lastcolor = ham_lastcolor_pix0;
				int pv = pixdata.apixels[ham_decode_pixel];
				switch (pv & 0x30) {
					case 0x00: ham_lastcolor = colors_for_drawing.color_regs_aga[pv]; break;
					case 0x10: ham_lastcolor &= 0xFFFF00; ham_lastcolor |= (pv & 0xF) << 4; break;
					case 0x20: ham_lastcolor &= 0x00FFFF; ham_lastcolor |= (pv & 0xF) << 20; break;
					case 0x30: ham_lastcolor &= 0xFF00FF; ham_lastcolor |= (pv & 0xF) << 12; break;
				}
				if(ham_firstpixel_in_line)
				{
					ham_lastcolor_pix0 = ham_lastcolor;
					ham_firstpixel_in_line = 0;
				}
				ham_linebuf[ham_decode_pixel++] = ham_lastcolor;
			}
		}
	} else {
		if (bplplanecnt == 6) { /* OCS/ECS mode HAM6 */
			while (todraw_amiga-- > 0) {
				if(ham_firstpixel_in_line)
					ham_lastcolor = ham_lastcolor_pix0;
				int pv = pixdata.apixels[ham_decode_pixel];
				switch (pv & 0x30) {
					case 0x00: ham_lastcolor = colors_for_drawing.color_uae_regs_ecs[pv]; break;
					case 0x10: ham_lastcolor &= 0xFF0; ham_lastcolor |= (pv & 0xF); break;
					case 0x20: ham_lastcolor &= 0x0FF; ham_lastcolor |= (pv & 0xF) << 8; break;
					case 0x30: ham_lastcolor &= 0xF0F; ham_lastcolor |= (pv & 0xF) << 4; break;
				}
				if(ham_firstpixel_in_line)
				{
					ham_lastcolor_pix0 = ham_lastcolor;
					ham_firstpixel_in_line = 0;
				}
				ham_linebuf[ham_decode_pixel++] = ham_lastcolor;
			}
		}
	}
}

static __inline__ void gen_pfield_tables (void)
{
	int i;

    /* For now, the AGA stuff is broken in the dual playfield case. We encode
     * sprites in dpf mode by ORing the pixel value with 0x80. To make dual
     * playfield rendering easy, the lookup tables contain are made linear for
     * values >= 128. That only works for OCS/ECS, though. */

	for (i = 0; i < 256; i++) {
		int plane1 = (i & 1) | ((i >> 1) & 2) | ((i >> 2) & 4) | ((i >> 3) & 8);
		int plane2 = ((i >> 1) & 1) | ((i >> 2) & 2) | ((i >> 3) & 4) | ((i >> 4) & 8);

		dblpf_2nd1[i] = plane1 == 0 ? (plane2 == 0 ? 0 : 2) : 1;
		dblpf_2nd2[i] = plane2 == 0 ? (plane1 == 0 ? 0 : 1) : 2;
		
		dblpf_ind1_aga[i] = plane1 == 0 ? plane2 : plane1;
		dblpf_ind2_aga[i] = plane2 == 0 ? plane1 : plane2;
		
		dblpf_ms1[i] = plane1 == 0 ? (plane2 == 0 ? 16 : 8) : 0;
		dblpf_ms2[i] = plane2 == 0 ? (plane1 == 0 ? 16 : 0) : 8;
		dblpf_ms[i] = i == 0 ? 16 : 8;
		if (plane2 > 0)
			plane2 += 8;
		dblpf_ind1[i] = i >= 128 ? i & 0x7F : (plane1 == 0 ? plane2 : plane1);
		dblpf_ind2[i] = i >= 128 ? i & 0x7F : (plane2 == 0 ? plane1 : plane2);

		clxtab[i] = ((((i & 3) && (i & 12)) << 9)
				| (((i & 3) && (i & 48)) << 10)
				| (((i & 3) && (i & 192)) << 11)
				| (((i & 12) && (i & 48)) << 12)
				| (((i & 12) && (i & 192)) << 13)
				| (((i & 48) && (i & 192)) << 14));
	}

  for(i=0; i<65536; ++i)
  {
    sprite_col_nat[i] = 
      (i & 0x0003) ? ((i >> 0) & 3) + 0 :
      (i & 0x000C) ? ((i >> 2) & 3) + 0 :
      (i & 0x0030) ? ((i >> 4) & 3) + 4 :
      (i & 0x00C0) ? ((i >> 6) & 3) + 4 :
      (i & 0x0300) ? ((i >> 8) & 3) + 8 :
      (i & 0x0C00) ? ((i >> 10) & 3) + 8 :
      (i & 0x3000) ? ((i >> 12) & 3) + 12 :
      (i & 0xC000) ? ((i >> 14) & 3) + 12 : 0;
    sprite_col_at[i] =
      (i & 0x000F) ? ((i >> 0) & 0x000F) :
      (i & 0x00F0) ? ((i >> 4) & 0x000F) :
      (i & 0x0F00) ? ((i >> 8) & 0x000F) :
      (i & 0xF000) ? ((i >> 12) & 0x000F) : 0;
    sprite_bit[i] = 
      (i & 0x0003) ? 0x01 : 
      (i & 0x000C) ? 0x02 : 
      (i & 0x0030) ? 0x04 :
      (i & 0x00C0) ? 0x08 :
      (i & 0x0300) ? 0x10 :
      (i & 0x0C00) ? 0x20 :
      (i & 0x3000) ? 0x40 :
      (i & 0xC000) ? 0x80 : 0;
  }
}

static void draw_sprites_normal_sp_lo_nat(struct sprite_entry *_GCCRES_ e)
{
   int *shift_lookup = dblpf_ms;
   uae_u16 *buf = spixels + e->first_pixel;
   int pos, window_pos;

   buf -= e->pos;

   window_pos = e->pos + ((DIW_DDF_OFFSET - DISPLAY_LEFT_SHIFT) );
   window_pos += pixels_offset;
   unsigned max=e->max;
   for (pos = e->pos; pos < max; pos++) {
      int maskshift, plfmask;
      unsigned int v = buf[pos];

      maskshift = shift_lookup[pixdata.apixels[window_pos]];
      plfmask = (plf_sprite_mask >> maskshift) >> maskshift;
      v &= ~plfmask;
      if (v != 0) {
        unsigned int col;
        col = sprite_col_nat[v] + 16;
        pixdata.apixels[window_pos] = col;
      }
      window_pos++;
   }
}

static void draw_sprites_normal_dp_lo_nat(struct sprite_entry *_GCCRES_ e)
{
   int *shift_lookup = (bpldualpfpri ? dblpf_ms2 : dblpf_ms1);
   uae_u16 *buf = spixels + e->first_pixel;
   int pos, window_pos;

   buf -= e->pos;

   window_pos = e->pos + ((DIW_DDF_OFFSET - DISPLAY_LEFT_SHIFT) );
   window_pos += pixels_offset;
   unsigned max=e->max;
   for (pos = e->pos; pos < max; pos++) {
      int maskshift, plfmask;
      unsigned int v = buf[pos];

      maskshift = shift_lookup[pixdata.apixels[window_pos]];
      plfmask = (plf_sprite_mask >> maskshift) >> maskshift;
      v &= ~plfmask;
      if (v != 0) {
        unsigned int col;
        col = sprite_col_nat[v] + 16 + 128;
        pixdata.apixels[window_pos] = col;
      }
      window_pos++;
   }
}

static void draw_sprites_normal_sp_lo_at(struct sprite_entry *_GCCRES_ e)
{
   int *shift_lookup = dblpf_ms;
   uae_u16 *buf = spixels + e->first_pixel;
   uae_u8 *stbuf = spixstate.bytes + e->first_pixel;
   int pos, window_pos;

   buf -= e->pos;
   stbuf -= e->pos;

   window_pos = e->pos + ((DIW_DDF_OFFSET - DISPLAY_LEFT_SHIFT) );
   window_pos += pixels_offset;
   unsigned max=e->max;
   for (pos = e->pos; pos < max; pos++) {
      int maskshift, plfmask;
      unsigned int v = buf[pos];

      maskshift = shift_lookup[pixdata.apixels[window_pos]];
      plfmask = (plf_sprite_mask >> maskshift) >> maskshift;
      v &= ~plfmask;
      if (v != 0) {
        unsigned int col;
        int offs;
        offs = sprite_bit[v];
        if (stbuf[pos] & offs) {
          col = sprite_col_at[v] + 16;
    		} else {
          col = sprite_col_nat[v] + 16;
        }
        pixdata.apixels[window_pos] = col;
      }
      window_pos++;
   }
}

static void draw_sprites_normal_dp_lo_at(struct sprite_entry *_GCCRES_ e)
{
   int *shift_lookup = (bpldualpfpri ? dblpf_ms2 : dblpf_ms1);
   uae_u16 *buf = spixels + e->first_pixel;
   uae_u8 *stbuf = spixstate.bytes + e->first_pixel;
   int pos, window_pos;

   buf -= e->pos;
   stbuf -= e->pos;

   window_pos = e->pos + ((DIW_DDF_OFFSET - DISPLAY_LEFT_SHIFT) );
   window_pos += pixels_offset;
   unsigned max=e->max;
   for (pos = e->pos; pos < max; pos++) {
      int maskshift, plfmask;
      unsigned int v = buf[pos];

      maskshift = shift_lookup[pixdata.apixels[window_pos]];
      plfmask = (plf_sprite_mask >> maskshift) >> maskshift;
      v &= ~plfmask;
      if (v != 0) {
        unsigned int col;
        int offs;
        offs = sprite_bit[v];
        if (stbuf[pos] & offs) {
          col = sprite_col_at[v] + 16 + 128;
    		} else {
          col = sprite_col_nat[v] + 16 + 128;
        }
        pixdata.apixels[window_pos] = col;
      }
      window_pos++;
   }
}

static void draw_sprites_normal_sp_hi_nat(struct sprite_entry *_GCCRES_ e)
{
   int *shift_lookup = dblpf_ms;
   uae_u16 *buf = spixels + e->first_pixel;
   int pos, window_pos;

   buf -= e->pos;

   window_pos = e->pos + ((DIW_DDF_OFFSET - DISPLAY_LEFT_SHIFT) );
   window_pos <<= 1;
   window_pos += pixels_offset;
   unsigned max=e->max;
   for (pos = e->pos; pos < max; pos ++) {
      int maskshift, plfmask;
      unsigned int v = buf[pos];

      maskshift = shift_lookup[pixdata.apixels[window_pos]];
      plfmask = (plf_sprite_mask >> maskshift) >> maskshift;
      v &= ~plfmask;
      if (v != 0) {
        unsigned int col;
        col = sprite_col_nat[v] + 16;
        pixdata.apixels_w[window_pos >> 1] = col | (col << 8);
      }
      window_pos += 2;
   }
}


static void draw_sprites_normal_dp_hi_nat(struct sprite_entry *_GCCRES_ e)
{
   int *shift_lookup = (bpldualpfpri ? dblpf_ms2 : dblpf_ms1);
   uae_u16 *buf = spixels + e->first_pixel;
   int pos, window_pos;

   buf -= e->pos;

   window_pos = e->pos + ((DIW_DDF_OFFSET - DISPLAY_LEFT_SHIFT) );
   window_pos <<= 1;
   window_pos += pixels_offset;
   unsigned max=e->max;
   for (pos = e->pos; pos < max; pos ++) {
      int maskshift, plfmask;
      unsigned int v = buf[pos];

      maskshift = shift_lookup[pixdata.apixels[window_pos]];
      plfmask = (plf_sprite_mask >> maskshift) >> maskshift;
      v &= ~plfmask;
      if (v != 0) {
        unsigned int col;
        col = sprite_col_nat[v] + 16 + 128;
        pixdata.apixels_w[window_pos >> 1] = col | (col << 8);
      }
      window_pos += 2;
   }
}

static void draw_sprites_normal_sp_hi_at(struct sprite_entry *_GCCRES_ e)
{
   int *shift_lookup = dblpf_ms;
   uae_u16 *buf = spixels + e->first_pixel;
   uae_u8 *stbuf = spixstate.bytes + e->first_pixel;
   int pos, window_pos;

   buf -= e->pos;
   stbuf -= e->pos;

   window_pos = e->pos + ((DIW_DDF_OFFSET - DISPLAY_LEFT_SHIFT) );
   window_pos <<= 1;
   window_pos += pixels_offset;
   unsigned max=e->max;
   for (pos = e->pos; pos < max; pos++) {
      int maskshift, plfmask;
      unsigned int v = buf[pos];

      maskshift = shift_lookup[pixdata.apixels[window_pos]];
      plfmask = (plf_sprite_mask >> maskshift) >> maskshift;
      v &= ~plfmask;
      if (v != 0) {
        unsigned int col;
        int offs;
        offs = sprite_bit[v];
        if (stbuf[pos] & offs) {
          col = sprite_col_at[v] + 16;
    		} else {
          col = sprite_col_nat[v] + 16;
        }
        pixdata.apixels_w[window_pos >> 1] = col | (col << 8);
      }
      window_pos += 2;
   }
}

static void draw_sprites_normal_dp_hi_at(struct sprite_entry *_GCCRES_ e)
{
   int *shift_lookup = (bpldualpfpri ? dblpf_ms2 : dblpf_ms1);
   uae_u16 *buf = spixels + e->first_pixel;
   uae_u8 *stbuf = spixstate.bytes + e->first_pixel;
   int pos, window_pos;

   buf -= e->pos;
   stbuf -= e->pos;

   window_pos = e->pos + ((DIW_DDF_OFFSET - DISPLAY_LEFT_SHIFT) );
   window_pos <<= 1;
   window_pos += pixels_offset;

   unsigned max=e->max;
   for (pos = e->pos; pos < max; pos++) {
      int maskshift, plfmask;
      unsigned int v = buf[pos];

      maskshift = shift_lookup[pixdata.apixels[window_pos]];
      plfmask = (plf_sprite_mask >> maskshift) >> maskshift;
      v &= ~plfmask;
      if (v != 0) {
        unsigned int col;
        int offs;
        offs = sprite_bit[v];
        if (stbuf[pos] & offs) {
          col = sprite_col_at[v] + 16 + 128;
    		} else {
          col = sprite_col_nat[v] + 16 + 128;
        }
        pixdata.apixels_w[window_pos >> 1] = col | (col << 8);
      }
      window_pos += 2;
   }
}

typedef void (*draw_sprites_func)(struct sprite_entry *_GCCRES_ e);
static draw_sprites_func draw_sprites_dp_hi[2]={
	draw_sprites_normal_dp_hi_nat, draw_sprites_normal_dp_hi_at };
static draw_sprites_func draw_sprites_sp_hi[2]={
	draw_sprites_normal_sp_hi_nat, draw_sprites_normal_sp_hi_at };
static draw_sprites_func draw_sprites_dp_lo[2]={
	draw_sprites_normal_dp_lo_nat, draw_sprites_normal_dp_lo_at };
static draw_sprites_func draw_sprites_sp_lo[2]={
	draw_sprites_normal_sp_lo_nat, draw_sprites_normal_sp_lo_at };

static draw_sprites_func *draw_sprites_punt = draw_sprites_sp_lo;

/* When looking at this function and the ones that inline it, bear in mind
   what an optimizing compiler will do with this code.  All callers of this
   function only pass in constant arguments (except for E).  This means
   that many of the if statements will go away completely after inlining.  */

/* NOTE: This function is called for AGA modes *only* */
STATIC_INLINE void draw_sprites_aga_1 (struct sprite_entry *e, int ham, int dualpf,
				   int doubling, int skip, int has_attach)
{
   int *shift_lookup = dualpf ? (bpldualpfpri ? dblpf_ms2 : dblpf_ms1) : dblpf_ms;
   uae_u16 *buf = spixels + e->first_pixel;
   uae_u8 *stbuf = spixstate.bytes + e->first_pixel;
   int pos, window_pos;
   uae_u8 xor_val = (uae_u8)(dp_for_drawing->bplcon4 >> 8);

   buf -= e->pos;
   stbuf -= e->pos;

   window_pos = e->pos + ((DIW_DDF_OFFSET - DISPLAY_LEFT_SHIFT) << 1);
   if (skip)
      window_pos >>= 1;
   else if (doubling)
      window_pos <<= 1;
   window_pos += pixels_offset;
   for (pos = e->pos; pos < e->max; pos += 1 << skip) {
      int maskshift, plfmask;
      unsigned int v = buf[pos];

      /* The value in the shift lookup table is _half_ the shift count we
	   need.  This is because we can't shift 32 bits at once (undefined
	   behaviour in C).  */
      maskshift = shift_lookup[pixdata.apixels[window_pos]];
      plfmask = (plf_sprite_mask >> maskshift) >> maskshift;
      v &= ~plfmask;
      if (v != 0) {
        unsigned int col;
        int offs;
        offs = sprite_bit[v];
        if (has_attach && (stbuf[pos] & offs)) {
          col = sprite_col_at[v] + sbasecol[1];
    		} else {
          if(offs & 0x55)
            col = sprite_col_nat[v] + sbasecol[0];
          else
            col = sprite_col_nat[v] + sbasecol[1];
        }

      if (dualpf) {
			  spriteagadpfpixels[window_pos] = col;
				if (doubling)
					spriteagadpfpixels[window_pos + 1] = col;
			} else if (ham) {
				col = color_reg_get (&colors_for_drawing, col);
					col ^= xor_val;
				ham_linebuf[window_pos] = col;
				if (doubling)
					ham_linebuf[window_pos + 1] = col;
			} else {
				col ^= xor_val;
				if (doubling)
					pixdata.apixels_w[window_pos >> 1] = col | (col << 8);
				else
					pixdata.apixels[window_pos] = col;
			}
		}
		
		window_pos += 1 << doubling;
	}
}

// ENTRY, ham, dualpf, doubling, skip, has_attach
STATIC_INLINE void draw_sprites_aga_sp_lo_nat(struct sprite_entry *e)   { draw_sprites_aga_1 (e, 0, 0, 0, 1, 0); }
STATIC_INLINE void draw_sprites_aga_dp_lo_nat(struct sprite_entry *e)   { draw_sprites_aga_1 (e, 0, 1, 0, 1, 0); }
STATIC_INLINE void draw_sprites_aga_ham_lo_nat(struct sprite_entry *e)  { draw_sprites_aga_1 (e, 1, 0, 0, 1, 0); }

STATIC_INLINE void draw_sprites_aga_sp_lo_at(struct sprite_entry *e)    { draw_sprites_aga_1 (e, 0, 0, 0, 1, 1); }
STATIC_INLINE void draw_sprites_aga_dp_lo_at(struct sprite_entry *e)    { draw_sprites_aga_1 (e, 0, 1, 0, 1, 1); }
STATIC_INLINE void draw_sprites_aga_ham_lo_at(struct sprite_entry *e)   { draw_sprites_aga_1 (e, 1, 0, 0, 1, 1); }

STATIC_INLINE void draw_sprites_aga_sp_hi_nat(struct sprite_entry *e)   { draw_sprites_aga_1 (e, 0, 0, 0, 0, 0); }
STATIC_INLINE void draw_sprites_aga_dp_hi_nat(struct sprite_entry *e)   { draw_sprites_aga_1 (e, 0, 1, 0, 0, 0); }
STATIC_INLINE void draw_sprites_aga_ham_hi_nat(struct sprite_entry *e)  { draw_sprites_aga_1 (e, 1, 0, 0, 0, 0); }

STATIC_INLINE void draw_sprites_aga_sp_hi_at(struct sprite_entry *e)    { draw_sprites_aga_1 (e, 0, 0, 0, 0, 1); }
STATIC_INLINE void draw_sprites_aga_dp_hi_at(struct sprite_entry *e)    { draw_sprites_aga_1 (e, 0, 1, 0, 0, 1); }
STATIC_INLINE void draw_sprites_aga_ham_hi_at(struct sprite_entry *e)   { draw_sprites_aga_1 (e, 1, 0, 0, 0, 1); }

STATIC_INLINE void draw_sprites_aga_sp_shi_nat(struct sprite_entry *e)  { draw_sprites_aga_1 (e, 0, 0, 1, 0, 0); }
STATIC_INLINE void draw_sprites_aga_dp_shi_nat(struct sprite_entry *e)  { draw_sprites_aga_1 (e, 0, 1, 1, 0, 0); }
STATIC_INLINE void draw_sprites_aga_ham_shi_nat(struct sprite_entry *e) { draw_sprites_aga_1 (e, 1, 0, 1, 0, 0); }

STATIC_INLINE void draw_sprites_aga_sp_shi_at(struct sprite_entry *e)   { draw_sprites_aga_1 (e, 0, 0, 1, 0, 1); }
STATIC_INLINE void draw_sprites_aga_dp_shi_at(struct sprite_entry *e)   { draw_sprites_aga_1 (e, 0, 1, 1, 0, 1); }
STATIC_INLINE void draw_sprites_aga_ham_shi_at(struct sprite_entry *e)  { draw_sprites_aga_1 (e, 1, 0, 1, 0, 1); }

static draw_sprites_func draw_sprites_aga_sp_lo[2]={
	draw_sprites_aga_sp_lo_nat, draw_sprites_aga_sp_lo_at };
static draw_sprites_func draw_sprites_aga_sp_hi[2]={
	draw_sprites_aga_sp_hi_nat, draw_sprites_aga_sp_hi_at };
static draw_sprites_func draw_sprites_aga_sp_shi[2]={
	draw_sprites_aga_sp_shi_nat, draw_sprites_aga_sp_shi_at };

static draw_sprites_func draw_sprites_aga_dp_lo[2]={
	draw_sprites_aga_dp_lo_nat, draw_sprites_aga_dp_lo_at };
static draw_sprites_func draw_sprites_aga_dp_hi[2]={
	draw_sprites_aga_dp_hi_nat, draw_sprites_aga_dp_hi_at };
static draw_sprites_func draw_sprites_aga_dp_shi[2]={
	draw_sprites_aga_dp_shi_nat, draw_sprites_aga_dp_shi_at };

static draw_sprites_func draw_sprites_aga_ham_lo[2]={
	draw_sprites_aga_ham_lo_nat, draw_sprites_aga_ham_lo_at };
static draw_sprites_func draw_sprites_aga_ham_hi[2]={
	draw_sprites_aga_ham_hi_nat, draw_sprites_aga_ham_hi_at };
static draw_sprites_func draw_sprites_aga_ham_shi[2]={
	draw_sprites_aga_ham_shi_nat, draw_sprites_aga_ham_shi_at };

static __inline__ void decide_draw_sprites(void) 
{
  if (currprefs.chipset_mask & CSMASK_AGA)
  {
    int diff = RES_HIRES - bplres;
    if (diff > 0)
    { // doubling = 0, skip = 1
      if(bpldualpf)
      { // ham = 0, dualpf = 1
        draw_sprites_punt = draw_sprites_aga_dp_lo;
      }
      else if(dp_for_drawing->ham_seen)
      { // ham = 1, dualpf = 0
        draw_sprites_punt = draw_sprites_aga_ham_lo;
      }
      else
      { // ham = 0, dualpf = 0
        draw_sprites_punt = draw_sprites_aga_sp_lo;
      }
    }
    else if(diff == 0)
    { // doubling = 0, skip = 0
      if(bpldualpf)
      { // ham = 0, dualpf = 1
        draw_sprites_punt = draw_sprites_aga_dp_hi;
      }
      else if(dp_for_drawing->ham_seen)
      { // ham = 1, dualpf = 0
        draw_sprites_punt = draw_sprites_aga_ham_hi;
      }
      else
      { // ham = 0, dualpf = 0
        draw_sprites_punt = draw_sprites_aga_sp_hi;
      }
    }
    else
    { // doubling = 1, skip = 0
      if(bpldualpf)
      { // ham = 0, dualpf = 1
        draw_sprites_punt = draw_sprites_aga_dp_shi;
      }
      else if(dp_for_drawing->ham_seen)
      { // ham = 1, dualpf = 0
        draw_sprites_punt = draw_sprites_aga_ham_shi;
      }
      else
      { // ham = 0, dualpf = 0
        draw_sprites_punt = draw_sprites_aga_sp_shi;
      }
    }
  }
  else
  {
    if (bplres == 1)
  		if (bpldualpf)
  			draw_sprites_punt=draw_sprites_dp_hi;
  		else
  			draw_sprites_punt=draw_sprites_sp_hi;
  	else
  		if (bpldualpf)
  			draw_sprites_punt=draw_sprites_dp_lo;
  		else
  			draw_sprites_punt=draw_sprites_sp_lo;
	}
}


#define MERGE(a,b,mask,shift) {\
    uae_u32 tmp = mask & (a ^ (b >> shift)); \
    a ^= tmp; \
    b ^= (tmp << shift); \
}

#define MERGE_0(a,b,mask,shift) {\
   uae_u32 tmp = mask & (b>>shift); \
   a = tmp; \
   b ^= (tmp << shift); \
}

#define GETLONG(P) (*(uae_u32 *)P)
#define DATA_POINTER(n) (line_data[lineno] + (n)*MAX_WORDS_PER_LINE*2)

#define DO_SWLONG(A,V) {\
	uae_u8 *b = (uae_u8 *)(A); \
	uae_u32 v = (V); \
	*b++ = v >> 24; \
	*b++ = v >> 16; \
	*b++ = v >> 8; \
	*b = v; \
}

#ifndef UNROLL_PFIELD

static __inline__ void pfield_doline_1 (uae_u32 *_GCCRES_ pixels, int wordcount, int planes)
{
    while (wordcount-- > 0) {
	uae_u32 b0, b1, b2, b3, b4, b5, b6, b7;

	b0 = 0, b1 = 0, b2 = 0, b3 = 0, b4 = 0, b5 = 0, b6 = 0, b7 = 0;
	switch (planes) {
	case 8: b0 = GETLONG ((uae_u32 *)real_bplpt[7]); real_bplpt[7] += 4;
	case 7: b1 = GETLONG ((uae_u32 *)real_bplpt[6]); real_bplpt[6] += 4;
	case 6: b2 = GETLONG ((uae_u32 *)real_bplpt[5]); real_bplpt[5] += 4;
	case 5: b3 = GETLONG ((uae_u32 *)real_bplpt[4]); real_bplpt[4] += 4;
	case 4: b4 = GETLONG ((uae_u32 *)real_bplpt[3]); real_bplpt[3] += 4;
	case 3: b5 = GETLONG ((uae_u32 *)real_bplpt[2]); real_bplpt[2] += 4;
	case 2: b6 = GETLONG ((uae_u32 *)real_bplpt[1]); real_bplpt[1] += 4;
	case 1: b7 = GETLONG ((uae_u32 *)real_bplpt[0]); real_bplpt[0] += 4;
	}

	MERGE (b0, b1, 0x55555555, 1);
	MERGE (b2, b3, 0x55555555, 1);
	MERGE (b4, b5, 0x55555555, 1);
	MERGE (b6, b7, 0x55555555, 1);

	MERGE (b0, b2, 0x33333333, 2);
	MERGE (b1, b3, 0x33333333, 2);
	MERGE (b4, b6, 0x33333333, 2);
	MERGE (b5, b7, 0x33333333, 2);

	MERGE (b0, b4, 0x0f0f0f0f, 4);
	MERGE (b1, b5, 0x0f0f0f0f, 4);
	MERGE (b2, b6, 0x0f0f0f0f, 4);
	MERGE (b3, b7, 0x0f0f0f0f, 4);

	MERGE (b0, b1, 0x00ff00ff, 8);
	MERGE (b2, b3, 0x00ff00ff, 8);
	MERGE (b4, b5, 0x00ff00ff, 8);
	MERGE (b6, b7, 0x00ff00ff, 8);

	MERGE (b0, b2, 0x0000ffff, 16);
	DO_SWLONG(pixels, b0);
	DO_SWLONG(pixels + 4, b2);
	MERGE (b1, b3, 0x0000ffff, 16);
	DO_SWLONG(pixels + 2, b1);
	DO_SWLONG(pixels + 6, b3);
	MERGE (b4, b6, 0x0000ffff, 16);
	DO_SWLONG(pixels + 1, b4);
	DO_SWLONG(pixels + 5, b6);
	MERGE (b5, b7, 0x0000ffff, 16);
	DO_SWLONG(pixels + 3, b5);
	DO_SWLONG(pixels + 7, b7);
	pixels += 8;
    }
}

#define pfield_doline_n1(DTA,CNT) pfield_doline_1 (DTA, CNT, 1)
#define pfield_doline_n2(DTA,CNT) pfield_doline_1 (DTA, CNT, 2)
#define pfield_doline_n3(DTA,CNT) pfield_doline_1 (DTA, CNT, 3)
#define pfield_doline_n4(DTA,CNT) pfield_doline_1 (DTA, CNT, 4)
#define pfield_doline_n5(DTA,CNT) pfield_doline_1 (DTA, CNT, 5)
#define pfield_doline_n6(DTA,CNT) pfield_doline_1 (DTA, CNT, 6)
#define pfield_doline_n7(DTA,CNT) pfield_doline_1 (DTA, CNT, 7)
#define pfield_doline_n8(DTA,CNT) pfield_doline_1 (DTA, CNT, 8)

static _INLINE_ void pfield_doline (int lineno)
{
	return;
    uae4all_prof_start(11);
    int wordcount = dp_for_drawing->plflinelen;
    uae_u32 *data = pixdata.apixels_l + MAX_PIXELS_PER_LINE/4;

    real_bplpt[0] = DATA_POINTER (0);
    real_bplpt[1] = DATA_POINTER (1);
    real_bplpt[2] = DATA_POINTER (2);
    real_bplpt[3] = DATA_POINTER (3);
    real_bplpt[4] = DATA_POINTER (4);
    real_bplpt[5] = DATA_POINTER (5);
    real_bplpt[6] = DATA_POINTER (6);
    real_bplpt[7] = DATA_POINTER (7);

    switch (bplplanecnt) {
    default: break;
    case 0: uae4all_memclr(data, wordcount << 5); break;
    case 1: pfield_doline_n1 (data, wordcount); break;
    case 2: pfield_doline_n2 (data, wordcount); break;
    case 3: pfield_doline_n3 (data, wordcount); break;
    case 4: pfield_doline_n4 (data, wordcount); break;
    case 5: pfield_doline_n5 (data, wordcount); break;
    case 6: pfield_doline_n6 (data, wordcount); break;
    case 7: pfield_doline_n7 (data, wordcount); break;
    case 8: pfield_doline_n8 (data, wordcount); break;
    }
    uae4all_prof_end(11);
}

#else

#if defined(__SYMBIAN32__) && !defined(__WINS__) && defined(USE_ASSEMBLER_CODE)
   /* Assembler functions (arm_support.s) */
   #ifdef __cplusplus
      extern "C" {
   #endif
         void PFIELD_DOLINE_N4 (uae_u32 *_GCCRES_ pixels, int wordcount, uae_u8 *line_data, uae_u32 max_words);
         void PFIELD_DOLINE_N5 (uae_u32 *_GCCRES_ pixels, int wordcount, uae_u8 *line_data, uae_u32 max_words);
         void PFIELD_DOLINE_N6 (uae_u32 *_GCCRES_ pixels, int wordcount, uae_u8 *line_data, uae_u32 max_words);
         void PFIELD_DOLINE_N7 (uae_u32 *_GCCRES_ pixels, int wordcount, uae_u8 *line_data, uae_u32 max_words);
         void PFIELD_DOLINE_N8 (uae_u32 *_GCCRES_ pixels, int wordcount, uae_u8 *line_data, uae_u32 max_words);
   #ifdef __cplusplus
      }
   #endif
#endif

#ifdef USE_ARMNEON

#ifdef __cplusplus
  extern "C" {
#endif
    void ARM_doline_n1(uae_u32 *pixels, int wordcount, int lineno);
    void NEON_doline_n2(uae_u32 *pixels, int wordcount, int lineno);
    void NEON_doline_n3(uae_u32 *pixels, int wordcount, int lineno);
    void NEON_doline_n4(uae_u32 *pixels, int wordcount, int lineno);
    void NEON_doline_n6(uae_u32 *pixels, int wordcount, int lineno);
    void NEON_doline_n8(uae_u32 *pixels, int wordcount, int lineno);
#ifdef __cplusplus
  }
#endif

#endif

static void pfield_doline_n1 (uae_u32 *_GCCRES_ pixels, int wordcount, int lineno)
{
  uae_u8 *real_bplpt0;

   real_bplpt0 = DATA_POINTER (0);

   while (wordcount-- > 0) {
      uae_u32 b0,b1,b2,b3,b4,b5,b6,b7;
      b7 = GETLONG ((uae_u32 *)real_bplpt0); real_bplpt0 += 4;

      MERGE_0(b6, b7, 0x55555555, 1);

      MERGE_0(b4, b6, 0x33333333, 2);
      MERGE_0(b5, b7, 0x33333333, 2);

      MERGE_0(b0, b4, 0x0f0f0f0f, 4);
      MERGE_0(b1, b5, 0x0f0f0f0f, 4);
      MERGE_0(b2, b6, 0x0f0f0f0f, 4);
      MERGE_0(b3, b7, 0x0f0f0f0f, 4);

      MERGE (b0, b1, 0x00ff00ff, 8);
      MERGE (b2, b3, 0x00ff00ff, 8);
      MERGE (b4, b5, 0x00ff00ff, 8);
      MERGE (b6, b7, 0x00ff00ff, 8);

      MERGE (b0, b2, 0x0000ffff, 16);
      DO_SWLONG(pixels, b0);
      DO_SWLONG(pixels + 4, b2);
      MERGE (b1, b3, 0x0000ffff, 16);
      DO_SWLONG(pixels + 2, b1);
      DO_SWLONG(pixels + 6, b3);
      MERGE (b4, b6, 0x0000ffff, 16);
      DO_SWLONG(pixels + 1, b4);
      DO_SWLONG(pixels + 5, b6);
      MERGE (b5, b7, 0x0000ffff, 16);
      DO_SWLONG(pixels + 3, b5);
      DO_SWLONG(pixels + 7, b7);
      pixels += 8;
   }
}

static void pfield_doline_n2 (uae_u32 *_GCCRES_ pixels, int wordcount, int lineno)
{
  uae_u8 *real_bplpt[2];

   real_bplpt[0] = DATA_POINTER (0);
   real_bplpt[1] = DATA_POINTER (1);

   while (wordcount-- > 0) {
      uae_u32 b0,b1,b2,b3,b4,b5,b6,b7;
      b6 = GETLONG ((uae_u32 *)real_bplpt[1]); real_bplpt[1] += 4;
      b7 = GETLONG ((uae_u32 *)real_bplpt[0]); real_bplpt[0] += 4;

      MERGE (b6, b7, 0x55555555, 1);

      MERGE_0(b4, b6, 0x33333333, 2);
      MERGE_0(b5, b7, 0x33333333, 2);

      MERGE_0(b0, b4, 0x0f0f0f0f, 4);
      MERGE_0(b1, b5, 0x0f0f0f0f, 4);
      MERGE_0(b2, b6, 0x0f0f0f0f, 4);
      MERGE_0(b3, b7, 0x0f0f0f0f, 4);

      MERGE (b0, b1, 0x00ff00ff, 8);
      MERGE (b2, b3, 0x00ff00ff, 8);
      MERGE (b4, b5, 0x00ff00ff, 8);
      MERGE (b6, b7, 0x00ff00ff, 8);

      MERGE (b0, b2, 0x0000ffff, 16);
      DO_SWLONG(pixels, b0);
      DO_SWLONG(pixels + 4, b2);
      MERGE (b1, b3, 0x0000ffff, 16);
      DO_SWLONG(pixels + 2, b1);
      DO_SWLONG(pixels + 6, b3);
      MERGE (b4, b6, 0x0000ffff, 16);
      DO_SWLONG(pixels + 1, b4);
      DO_SWLONG(pixels + 5, b6);
      MERGE (b5, b7, 0x0000ffff, 16);
      DO_SWLONG(pixels + 3, b5);
      DO_SWLONG(pixels + 7, b7);
      pixels += 8;
   }
}

static void pfield_doline_n3 (uae_u32 *_GCCRES_ pixels, int wordcount, int lineno)
{
  uae_u8 *real_bplpt[3];

   real_bplpt[0] = DATA_POINTER (0);
   real_bplpt[1] = DATA_POINTER (1);
   real_bplpt[2] = DATA_POINTER (2);
   
   while (wordcount-- > 0) {
      uae_u32 b0,b1,b2,b3,b4,b5,b6,b7;
      b5 = GETLONG ((uae_u32 *)real_bplpt[2]); real_bplpt[2] += 4;
      b6 = GETLONG ((uae_u32 *)real_bplpt[1]); real_bplpt[1] += 4;
      b7 = GETLONG ((uae_u32 *)real_bplpt[0]); real_bplpt[0] += 4;

      MERGE_0(b4, b5, 0x55555555, 1);
      MERGE (b6, b7, 0x55555555, 1);

      MERGE (b4, b6, 0x33333333, 2);
      MERGE (b5, b7, 0x33333333, 2);

      MERGE_0(b0, b4, 0x0f0f0f0f, 4);
      MERGE_0(b1, b5, 0x0f0f0f0f, 4);
      MERGE_0(b2, b6, 0x0f0f0f0f, 4);
      MERGE_0(b3, b7, 0x0f0f0f0f, 4);

      MERGE (b0, b1, 0x00ff00ff, 8);
      MERGE (b2, b3, 0x00ff00ff, 8);
      MERGE (b4, b5, 0x00ff00ff, 8);
      MERGE (b6, b7, 0x00ff00ff, 8);

      MERGE (b0, b2, 0x0000ffff, 16);
      DO_SWLONG(pixels, b0);
      DO_SWLONG(pixels + 4, b2);
      MERGE (b1, b3, 0x0000ffff, 16);
      DO_SWLONG(pixels + 2, b1);
      DO_SWLONG(pixels + 6, b3);
      MERGE (b4, b6, 0x0000ffff, 16);
      DO_SWLONG(pixels + 1, b4);
      DO_SWLONG(pixels + 5, b6);
      MERGE (b5, b7, 0x0000ffff, 16);
      DO_SWLONG(pixels + 3, b5);
      DO_SWLONG(pixels + 7, b7);
      pixels += 8;
   }
}

static void pfield_doline_n4 (uae_u32 *_GCCRES_ pixels, int wordcount, int lineno)
{
#if defined(__SYMBIAN32__) && !defined(__WINS__) && defined(USE_ASSEMBLER_CODE)
   PFIELD_DOLINE_N4 (pixels, wordcount, (uae_u8 *)&line_data[lineno], MAX_WORDS_PER_LINE * 2);
#else

  uae_u8 *real_bplpt[4];

  real_bplpt[0] = DATA_POINTER (0);
  real_bplpt[1] = DATA_POINTER (1);
  real_bplpt[2] = DATA_POINTER (2);
  real_bplpt[3] = DATA_POINTER (3);

   while (wordcount-- > 0) {
      uae_u32 b0,b1,b2,b3,b4,b5,b6,b7;
      b4 = GETLONG ((uae_u32 *)real_bplpt[3]); real_bplpt[3] += 4;
      b5 = GETLONG ((uae_u32 *)real_bplpt[2]); real_bplpt[2] += 4;
      b6 = GETLONG ((uae_u32 *)real_bplpt[1]); real_bplpt[1] += 4;
      b7 = GETLONG ((uae_u32 *)real_bplpt[0]); real_bplpt[0] += 4;

      MERGE (b4, b5, 0x55555555, 1);
      MERGE (b6, b7, 0x55555555, 1);

      MERGE (b4, b6, 0x33333333, 2);
      MERGE (b5, b7, 0x33333333, 2);

      MERGE_0(b0, b4, 0x0f0f0f0f, 4);
      MERGE_0(b1, b5, 0x0f0f0f0f, 4);
      MERGE_0(b2, b6, 0x0f0f0f0f, 4);
      MERGE_0(b3, b7, 0x0f0f0f0f, 4);

      MERGE (b0, b1, 0x00ff00ff, 8);
      MERGE (b2, b3, 0x00ff00ff, 8);
      MERGE (b4, b5, 0x00ff00ff, 8);
      MERGE (b6, b7, 0x00ff00ff, 8);

      MERGE (b0, b2, 0x0000ffff, 16);
      DO_SWLONG(pixels, b0);
      DO_SWLONG(pixels + 4, b2);
      MERGE (b1, b3, 0x0000ffff, 16);
      DO_SWLONG(pixels + 2, b1);
      DO_SWLONG(pixels + 6, b3);
      MERGE (b4, b6, 0x0000ffff, 16);
      DO_SWLONG(pixels + 1, b4);
      DO_SWLONG(pixels + 5, b6);
      MERGE (b5, b7, 0x0000ffff, 16);
      DO_SWLONG(pixels + 3, b5);
      DO_SWLONG(pixels + 7, b7);
      pixels += 8;
   }
#endif
}

static void pfield_doline_n5 (uae_u32 *_GCCRES_ pixels, int wordcount, int lineno)
{
#if defined(__SYMBIAN32__) && !defined(__WINS__) && defined(USE_ASSEMBLER_CODE)
   PFIELD_DOLINE_N5 (pixels, wordcount, (uae_u8 *)&line_data[lineno], MAX_WORDS_PER_LINE * 2);
#else
  uae_u8 *real_bplpt[5];

   real_bplpt[0] = DATA_POINTER (0);
   real_bplpt[1] = DATA_POINTER (1);
   real_bplpt[2] = DATA_POINTER (2);
   real_bplpt[3] = DATA_POINTER (3);
   real_bplpt[4] = DATA_POINTER (4);

   while (wordcount-- > 0) {
      uae_u32 b0,b1,b2,b3,b4,b5,b6,b7;
      b3 = GETLONG ((uae_u32 *)real_bplpt[4]); real_bplpt[4] += 4;
      b4 = GETLONG ((uae_u32 *)real_bplpt[3]); real_bplpt[3] += 4;
      b5 = GETLONG ((uae_u32 *)real_bplpt[2]); real_bplpt[2] += 4;
      b6 = GETLONG ((uae_u32 *)real_bplpt[1]); real_bplpt[1] += 4;
      b7 = GETLONG ((uae_u32 *)real_bplpt[0]); real_bplpt[0] += 4;

      MERGE_0(b2, b3, 0x55555555, 1);
      MERGE (b4, b5, 0x55555555, 1);
      MERGE (b6, b7, 0x55555555, 1);

      MERGE_0(b0, b2, 0x33333333, 2);
      MERGE_0(b1, b3, 0x33333333, 2);
      MERGE (b4, b6, 0x33333333, 2);
      MERGE (b5, b7, 0x33333333, 2);

      MERGE (b0, b4, 0x0f0f0f0f, 4);
      MERGE (b1, b5, 0x0f0f0f0f, 4);
      MERGE (b2, b6, 0x0f0f0f0f, 4);
      MERGE (b3, b7, 0x0f0f0f0f, 4);

      MERGE (b0, b1, 0x00ff00ff, 8);
      MERGE (b2, b3, 0x00ff00ff, 8);
      MERGE (b4, b5, 0x00ff00ff, 8);
      MERGE (b6, b7, 0x00ff00ff, 8);

      MERGE (b0, b2, 0x0000ffff, 16);
      DO_SWLONG(pixels, b0);
      DO_SWLONG(pixels + 4, b2);
      MERGE (b1, b3, 0x0000ffff, 16);
      DO_SWLONG(pixels + 2, b1);
      DO_SWLONG(pixels + 6, b3);
      MERGE (b4, b6, 0x0000ffff, 16);
      DO_SWLONG(pixels + 1, b4);
      DO_SWLONG(pixels + 5, b6);
      MERGE (b5, b7, 0x0000ffff, 16);
      DO_SWLONG(pixels + 3, b5);
      DO_SWLONG(pixels + 7, b7);
      pixels += 8;
   }
#endif
}

static void pfield_doline_n6 (uae_u32 *_GCCRES_ pixels, int wordcount, int lineno)
{
#if defined(__SYMBIAN32__) && !defined(__WINS__) && defined(USE_ASSEMBLER_CODE)
   PFIELD_DOLINE_N6 (pixels, wordcount, (uae_u8 *)&line_data[lineno], MAX_WORDS_PER_LINE * 2);
#else
  uae_u8 *real_bplpt[6];

   real_bplpt[0] = DATA_POINTER (0);
   real_bplpt[1] = DATA_POINTER (1);
   real_bplpt[2] = DATA_POINTER (2);
   real_bplpt[3] = DATA_POINTER (3);
   real_bplpt[4] = DATA_POINTER (4);
   real_bplpt[5] = DATA_POINTER (5);
   
   while (wordcount-- > 0) {
      uae_u32 b0,b1,b2,b3,b4,b5,b6,b7;
      b2 = GETLONG ((uae_u32 *)real_bplpt[5]); real_bplpt[5] += 4;
      b3 = GETLONG ((uae_u32 *)real_bplpt[4]); real_bplpt[4] += 4;
      b4 = GETLONG ((uae_u32 *)real_bplpt[3]); real_bplpt[3] += 4;
      b5 = GETLONG ((uae_u32 *)real_bplpt[2]); real_bplpt[2] += 4;
      b6 = GETLONG ((uae_u32 *)real_bplpt[1]); real_bplpt[1] += 4;
      b7 = GETLONG ((uae_u32 *)real_bplpt[0]); real_bplpt[0] += 4;

      MERGE (b2, b3, 0x55555555, 1);
      MERGE (b4, b5, 0x55555555, 1);
      MERGE (b6, b7, 0x55555555, 1);

      MERGE_0(b0, b2, 0x33333333, 2);
      MERGE_0(b1, b3, 0x33333333, 2);
      MERGE (b4, b6, 0x33333333, 2);
      MERGE (b5, b7, 0x33333333, 2);

      MERGE (b0, b4, 0x0f0f0f0f, 4);
      MERGE (b1, b5, 0x0f0f0f0f, 4);
      MERGE (b2, b6, 0x0f0f0f0f, 4);
      MERGE (b3, b7, 0x0f0f0f0f, 4);

      MERGE (b0, b1, 0x00ff00ff, 8);
      MERGE (b2, b3, 0x00ff00ff, 8);
      MERGE (b4, b5, 0x00ff00ff, 8);
      MERGE (b6, b7, 0x00ff00ff, 8);

      MERGE (b0, b2, 0x0000ffff, 16);
      DO_SWLONG(pixels, b0);
      DO_SWLONG(pixels + 4, b2);
      MERGE (b1, b3, 0x0000ffff, 16);
      DO_SWLONG(pixels + 2, b1);
      DO_SWLONG(pixels + 6, b3);
      MERGE (b4, b6, 0x0000ffff, 16);
      DO_SWLONG(pixels + 1, b4);
      DO_SWLONG(pixels + 5, b6);
      MERGE (b5, b7, 0x0000ffff, 16);
      DO_SWLONG(pixels + 3, b5);
      DO_SWLONG(pixels + 7, b7);
      pixels += 8;
   }
#endif
}

static void pfield_doline_n7 (uae_u32 *_GCCRES_ pixels, int wordcount, int lineno)
{
#if defined(__SYMBIAN32__) && !defined(__WINS__) && defined(USE_ASSEMBLER_CODE)
   PFIELD_DOLINE_N7 (pixels, wordcount, (uae_u8 *)&line_data[lineno], MAX_WORDS_PER_LINE * 2);
#else
  uae_u8 *real_bplpt[7];
   real_bplpt[0] = DATA_POINTER (0);
   real_bplpt[1] = DATA_POINTER (1);
   real_bplpt[2] = DATA_POINTER (2);
   real_bplpt[3] = DATA_POINTER (3);
   real_bplpt[4] = DATA_POINTER (4);
   real_bplpt[5] = DATA_POINTER (5);
   real_bplpt[6] = DATA_POINTER (6);

   while (wordcount-- > 0) {
      uae_u32 b0,b1,b2,b3,b4,b5,b6,b7;
      b1 = GETLONG ((uae_u32 *)real_bplpt[6]); real_bplpt[6] += 4;
      b2 = GETLONG ((uae_u32 *)real_bplpt[5]); real_bplpt[5] += 4;
      b3 = GETLONG ((uae_u32 *)real_bplpt[4]); real_bplpt[4] += 4;
      b4 = GETLONG ((uae_u32 *)real_bplpt[3]); real_bplpt[3] += 4;
      b5 = GETLONG ((uae_u32 *)real_bplpt[2]); real_bplpt[2] += 4;
      b6 = GETLONG ((uae_u32 *)real_bplpt[1]); real_bplpt[1] += 4;
      b7 = GETLONG ((uae_u32 *)real_bplpt[0]); real_bplpt[0] += 4;

      MERGE_0(b0, b1, 0x55555555, 1);
      MERGE (b2, b3, 0x55555555, 1);
      MERGE (b4, b5, 0x55555555, 1);
      MERGE (b6, b7, 0x55555555, 1);

      MERGE (b0, b2, 0x33333333, 2);
      MERGE (b1, b3, 0x33333333, 2);
      MERGE (b4, b6, 0x33333333, 2);
      MERGE (b5, b7, 0x33333333, 2);

      MERGE (b0, b4, 0x0f0f0f0f, 4);
      MERGE (b1, b5, 0x0f0f0f0f, 4);
      MERGE (b2, b6, 0x0f0f0f0f, 4);
      MERGE (b3, b7, 0x0f0f0f0f, 4);

      MERGE (b0, b1, 0x00ff00ff, 8);
      MERGE (b2, b3, 0x00ff00ff, 8);
      MERGE (b4, b5, 0x00ff00ff, 8);
      MERGE (b6, b7, 0x00ff00ff, 8);

      MERGE (b0, b2, 0x0000ffff, 16);
      DO_SWLONG(pixels, b0);
      DO_SWLONG(pixels + 4, b2);
      MERGE (b1, b3, 0x0000ffff, 16);
      DO_SWLONG(pixels + 2, b1);
      DO_SWLONG(pixels + 6, b3);
      MERGE (b4, b6, 0x0000ffff, 16);
      DO_SWLONG(pixels + 1, b4);
      DO_SWLONG(pixels + 5, b6);
      MERGE (b5, b7, 0x0000ffff, 16);
      DO_SWLONG(pixels + 3, b5);
      DO_SWLONG(pixels + 7, b7);
      pixels += 8;
   }
#endif
}

static void pfield_doline_n8 (uae_u32 *_GCCRES_ pixels, int wordcount, int lineno)
{
#if defined(__SYMBIAN32__) && !defined(__WINS__) && defined(USE_ASSEMBLER_CODE)
   PFIELD_DOLINE_N8 (pixels, wordcount, (uae_u8 *)&line_data[lineno], MAX_WORDS_PER_LINE * 2);
#else
  uae_u8 *real_bplpt[8];

  real_bplpt[0] = DATA_POINTER (0);
  real_bplpt[1] = DATA_POINTER (1);
  real_bplpt[2] = DATA_POINTER (2);
  real_bplpt[3] = DATA_POINTER (3);
  real_bplpt[4] = DATA_POINTER (4);
  real_bplpt[5] = DATA_POINTER (5);
  real_bplpt[6] = DATA_POINTER (6);
  real_bplpt[7] = DATA_POINTER (7);

   while (wordcount-- > 0) {
      uae_u32 b0,b1,b2,b3,b4,b5,b6,b7;
      b0 = GETLONG ((uae_u32 *)real_bplpt[7]); real_bplpt[7] += 4;
      b1 = GETLONG ((uae_u32 *)real_bplpt[6]); real_bplpt[6] += 4;
      b2 = GETLONG ((uae_u32 *)real_bplpt[5]); real_bplpt[5] += 4;
      b3 = GETLONG ((uae_u32 *)real_bplpt[4]); real_bplpt[4] += 4;
      b4 = GETLONG ((uae_u32 *)real_bplpt[3]); real_bplpt[3] += 4;
      b5 = GETLONG ((uae_u32 *)real_bplpt[2]); real_bplpt[2] += 4;
      b6 = GETLONG ((uae_u32 *)real_bplpt[1]); real_bplpt[1] += 4;
      b7 = GETLONG ((uae_u32 *)real_bplpt[0]); real_bplpt[0] += 4;

      MERGE (b0, b1, 0x55555555, 1);
      MERGE (b2, b3, 0x55555555, 1);
      MERGE (b4, b5, 0x55555555, 1);
      MERGE (b6, b7, 0x55555555, 1);

      MERGE (b0, b2, 0x33333333, 2);
      MERGE (b1, b3, 0x33333333, 2);
      MERGE (b4, b6, 0x33333333, 2);
      MERGE (b5, b7, 0x33333333, 2);

      MERGE (b0, b4, 0x0f0f0f0f, 4);
      MERGE (b1, b5, 0x0f0f0f0f, 4);
      MERGE (b2, b6, 0x0f0f0f0f, 4);
      MERGE (b3, b7, 0x0f0f0f0f, 4);

      MERGE (b0, b1, 0x00ff00ff, 8);
      MERGE (b2, b3, 0x00ff00ff, 8);
      MERGE (b4, b5, 0x00ff00ff, 8);
      MERGE (b6, b7, 0x00ff00ff, 8);

      MERGE (b0, b2, 0x0000ffff, 16);
      DO_SWLONG(pixels, b0);
      DO_SWLONG(pixels + 4, b2);
      MERGE (b1, b3, 0x0000ffff, 16);
      DO_SWLONG(pixels + 2, b1);
      DO_SWLONG(pixels + 6, b3);
      MERGE (b4, b6, 0x0000ffff, 16);
      DO_SWLONG(pixels + 1, b4);
      DO_SWLONG(pixels + 5, b6);
      MERGE (b5, b7, 0x0000ffff, 16);
      DO_SWLONG(pixels + 3, b5);
      DO_SWLONG(pixels + 7, b7);
      pixels += 8;
   }
#endif
}

static void pfield_doline_n0 (uae_u32 *_GCCRES_ pixels, int wordcount, int lineno)
{
	uae4all_memclr(pixels, wordcount << 5);
}

static void pfield_doline_dummy (uae_u32 *_GCCRES_ pixels, int wordcount, int lineno)
{
}

typedef void (*pfield_doline_func)(uae_u32 *_GCCRES_, int, int);
#ifdef USE_ARMNEON

static pfield_doline_func pfield_doline_n[16]={
	pfield_doline_n0, ARM_doline_n1, NEON_doline_n2, NEON_doline_n3,
	NEON_doline_n4, pfield_doline_n5, NEON_doline_n6, pfield_doline_n7,
	NEON_doline_n8, pfield_doline_dummy,pfield_doline_dummy,pfield_doline_dummy,
	pfield_doline_dummy,pfield_doline_dummy,pfield_doline_dummy,pfield_doline_dummy
};

#else

static pfield_doline_func pfield_doline_n[16]={
	pfield_doline_n0, pfield_doline_n1,pfield_doline_n2,pfield_doline_n3,
	pfield_doline_n4, pfield_doline_n5,pfield_doline_n6,pfield_doline_n7,
	pfield_doline_n8, pfield_doline_dummy,pfield_doline_dummy,pfield_doline_dummy,
	pfield_doline_dummy,pfield_doline_dummy,pfield_doline_dummy,pfield_doline_dummy
};
#endif

static __inline__ void pfield_doline (int lineno)
{
  pfield_doline_n[bplplanecnt](pixdata.apixels_l + MAX_PIXELS_PER_LINE/4,dp_for_drawing->plflinelen,lineno);
}

#endif

void init_row_map (void)
{
  int i;
#ifdef __PSP2__
  SDL_Surface *target = vita_filters_get_emu_surface();
#else
  SDL_Surface *target = prSDLScreen;
#endif
  int surface_height = target->h;

	gfx_mem = (char *)target->pixels;
	gfx_rowbytes = target->pitch;
  for (i = 0; i < gfxHeight + 1; i++) {
		int safe_i = (i < surface_height) ? i : (surface_height - 1);
		if (safe_i < 0) safe_i = 0;
		row_map[i] = gfx_mem + gfx_rowbytes * safe_i;
  }
}

static _INLINE_ void init_aspect_maps (void)
{
    int i, maxl;

    int visible_height = mainMenu_displayedLines;
    if (visible_height <= 0) visible_height = GFXVIDINFO_HEIGHT;
    if (visible_height > GFXVIDINFO_HEIGHT) visible_height = GFXVIDINFO_HEIGHT;

    if (native2amiga_line_map)
	free (native2amiga_line_map);
    if (amiga2aspect_line_map)
	free (amiga2aspect_line_map);

    /* At least for this array the +1 is necessary. */
    amiga2aspect_line_map = (int *)xmalloc (sizeof (int) * (MAXVPOS + 1)*2 + 1);
    native2amiga_line_map = (int *)xmalloc (sizeof (int) * visible_height);

    maxl = (MAXVPOS + 1);
    min_ypos_for_screen = minfirstline;
    max_drawn_amiga_line = -1;
    for (i = 0; i < maxl; i++) {
	int v = (int) (i - min_ypos_for_screen);
	if (v >= visible_height && max_drawn_amiga_line == -1)
	    max_drawn_amiga_line = i - min_ypos_for_screen;
	if (i < min_ypos_for_screen || v >= visible_height)
	    v = -1;
	amiga2aspect_line_map[i] = v;
    }

    for (i = visible_height; i--;)
	native2amiga_line_map[i] = -1;

    for (i = maxl-1; i >= min_ypos_for_screen; i--) {
	int j;
	if (amiga2aspect_line_map[i] == -1)
	    continue;
	for (j = amiga2aspect_line_map[i]; j < visible_height && native2amiga_line_map[j] == -1; j++)
	    native2amiga_line_map[j] = i;
    }
}

/*
 * One drawing frame has been finished. Tell the graphics code about it.
 */
static __inline__ void do_flush_screen ()
{
	flush_block ();
  unlockscr ();
}

static int drawing_color_matches;
static enum { color_match_acolors, color_match_full } color_match_type;

/* Set up colors_for_drawing to the state at the beginning of the currently drawn
   line.  Try to avoid copying color tables around whenever possible.  */
static __inline__ void adjust_drawing_colors (int ctable, int need_full)
{
    if (drawing_color_matches != ctable)
    {
		if (need_full)
		{
			color_reg_cpy (&colors_for_drawing, curr_color_tables + ctable);
			color_match_type = color_match_full;
		}
		else
		{
			uae4all_memcpy (colors_for_drawing.acolors, curr_color_tables[ctable].acolors,
			sizeof colors_for_drawing.acolors);
			color_match_type = color_match_acolors;
		}
		drawing_color_matches = ctable;
    }
    else if (need_full && color_match_type != color_match_full)
    {
		color_reg_cpy (&colors_for_drawing, &curr_color_tables[ctable]);
		color_match_type = color_match_full;
    }
}

static _INLINE_ void do_color_changes (line_draw_func worker_border, line_draw_func worker_pfield)
{
    int i;
    int lastpos = var_VISIBLE_LEFT_BORDER;

    for (i = dip_for_drawing->first_color_change; i <= dip_for_drawing->last_color_change; i++)
    {
		int regno = curr_color_changes[i].regno;
		unsigned int value = curr_color_changes[i].value;
		int nextpos, nextpos_in_range;
		if (i == dip_for_drawing->last_color_change)
			nextpos = var_VISIBLE_RIGHT_BORDER;
		else
			nextpos = coord_hw_to_window_x (curr_color_changes[i].linepos << 1);

		nextpos_in_range = nextpos;
		if (nextpos > var_VISIBLE_RIGHT_BORDER)
			nextpos_in_range = var_VISIBLE_RIGHT_BORDER;

		if (nextpos_in_range > lastpos)
		{
			if (lastpos < playfield_start)
			{
			int t = nextpos_in_range <= playfield_start ? nextpos_in_range : playfield_start;
			(*worker_border) (lastpos, t);
			lastpos = t;
			}
		}
		if (nextpos_in_range > lastpos)
		{
			if (lastpos >= playfield_start && lastpos < playfield_end)
			{
			int t = nextpos_in_range <= playfield_end ? nextpos_in_range : playfield_end;
			(*worker_pfield) (lastpos, t);
			lastpos = t;
			}
		}
		if (nextpos_in_range > lastpos)
		{
			if (lastpos >= playfield_end)
			(*worker_border) (lastpos, nextpos_in_range);
			lastpos = nextpos_in_range;
		}
		if (i != dip_for_drawing->last_color_change)
		{
			if (regno != -1)
			{
			color_reg_set (&colors_for_drawing, regno, value);
			colors_for_drawing.acolors[regno] = getxcolor (value);
			}
		}
		if (lastpos >= var_VISIBLE_RIGHT_BORDER)
			break;
    }
}

/* We only save hardware registers during the hardware frame. Now, when
 * drawing the frame, we expand the data into a slightly more useful
 * form. */
static __inline__ void pfield_expand_dp_bplcon (void)
{
    int brdblank_2;
    static int b2;

    bplres = dp_for_drawing->bplres;
    bplplanecnt = dp_for_drawing->nr_planes;
    bplham = dp_for_drawing->ham_seen;

    if (currprefs.chipset_mask & CSMASK_AGA) {
    	/* The KILLEHB bit exists in ECS, but is apparently meant for Genlock
    	 * stuff, and it's set by some demos (e.g. Andromeda Seven Seas) */
    	bplehb = ((dp_for_drawing->bplcon0 & 0xFCC0) == 0x6000 && !(dp_for_drawing->bplcon2 & 0x200));
        bpldualpf2of = (dp_for_drawing->bplcon3 >> 10) & 7;
        sbasecol[0] = ((dp_for_drawing->bplcon4 >> 4) & 15) << 4;
        sbasecol[1] = ((dp_for_drawing->bplcon4 >> 0) & 15) << 4;
    } else {
    	bplehb = (dp_for_drawing->bplcon0 & 0xFC00) == 0x6000;
    }
    plf1pri = dp_for_drawing->bplcon2 & 7;
    plf2pri = (dp_for_drawing->bplcon2 >> 3) & 7;
    plf_sprite_mask = 0xFFFF0000 << (4 * plf2pri);
    plf_sprite_mask |= (0x0000FFFF << (4 * plf1pri)) & 0xFFFF;
    bpldualpf = (dp_for_drawing->bplcon0 & 0x400) == 0x400;
    bpldualpfpri = (dp_for_drawing->bplcon2 & 0x40) == 0x40;
}

static __inline__ void pfield_draw_line_1 (int lineno) {
   pfield_doline (lineno);

   adjust_drawing_colors (dp_for_drawing->ctable, dp_for_drawing->ham_seen || bplehb);
   
   /* The problem is that we must call decode_ham() BEFORE we do the
    * sprites. */
   if (dp_for_drawing->ham_seen)
   {
      init_ham_decoding ();
      if (dip_for_drawing->nr_color_changes == 0)
      {
         /* The easy case: need to do HAM decoding only once for the
          * full line. */
         decode_ham (var_VISIBLE_LEFT_BORDER, var_VISIBLE_RIGHT_BORDER);
      }
      else
      {
         do_color_changes (dummy_worker, decode_ham);
         adjust_drawing_colors (dp_for_drawing->ctable, dp_for_drawing->ham_seen || bplehb);
      }
      bplham = dp_for_drawing->ham_at_start;
   }
}

static __inline__ void pfield_draw_line (int lineno, int gfx_ypos)
{
   xlinebuffer = row_map[gfx_ypos];
	 if(mainMenu_displayHires)
	 		xlinebuffer -= (var_LINETOSCR_X_ADJUST_BYTES + moveX) << 1;
	 else
   		xlinebuffer -= var_LINETOSCR_X_ADJUST_BYTES + moveX;

   dp_for_drawing = line_decisions + lineno;
   dip_for_drawing = curr_drawinfo + lineno;
   
	if (dp_for_drawing->plfleft != -1)
	{
		pfield_expand_dp_bplcon ();
		pfield_init_linetoscr ();
		pfield_draw_line_1 (lineno);
      
		/* Lines in which sprites are drawn (transparent color is ignored),
		* have to be redrawn as well.
		*/
		if (dip_for_drawing->nr_sprites)
		{
			int i;
			decide_draw_sprites();
			for (i = 0; i < dip_for_drawing->nr_sprites; i++) {
      	struct sprite_entry *e = curr_sprite_entries + dip_for_drawing->first_sprite_entry + i;
      	draw_sprites_punt[e->has_attached](e);
			}
		}
   
		/* Line was changed or sprites have been drawn in it? */
		do_color_changes ((void (*)(int, int))pfield_do_fill_line, (void (*)(int, int))pfield_do_linetoscr);
	}
	else
	{
		adjust_drawing_colors (dp_for_drawing->ctable, 0);
		if (dip_for_drawing->nr_color_changes == 0)
		{
			fill_line ();
		}
		else
		{
			playfield_start = var_VISIBLE_RIGHT_BORDER;
			playfield_end = var_VISIBLE_RIGHT_BORDER;
			do_color_changes((void (*)(int, int))pfield_do_fill_line, (void (*)(int, int))pfield_do_fill_line);
		}
	}
}

static _INLINE_ void init_drawing_frame (void)
{
    init_hardware_for_drawing_frame ();

    linestate_first_undecided = 0;

    thisframe_y_adjust = minfirstline;

    thisframe_y_adjust_real = thisframe_y_adjust + moveY;
    max_ypos_thisframe = (maxvpos - thisframe_y_adjust);

    max_diwstop = 0;
    min_diwstart = 10000;

    drawing_color_matches = -1;
    
    if (currprefs.chipset_mask & CSMASK_AGA)
    	ham_lastcolor_pix0 = colors_for_drawing.color_regs_aga[0];
    else
    	ham_lastcolor_pix0 = colors_for_drawing.color_uae_regs_ecs[0];
}

/*
 * Some code to put status information on the screen.
 */
#define TD_PADX 10
#define TD_PADY 2
#define TD_WIDTH 32
#define TD_LED_WIDTH 24
#define TD_LED_HEIGHT 4

#define TD_RIGHT 1
#define TD_BOTTOM 2

static int td_pos = (TD_RIGHT|TD_BOTTOM);

#define TD_NUM_WIDTH 7
#define TD_NUM_HEIGHT 7

#define TD_TOTAL_HEIGHT (TD_PADY * 2 + TD_NUM_HEIGHT)

static const char *numbers = { /* ugly */
"------ ------ ------ ------ ------ ------ ------ ------ ------ ------ "
"-xxxxx ---xx- -xxxxx -xxxxx -x---x -xxxxx -xxxxx -xxxxx -xxxxx -xxxxx "
"-x---x ----x- -----x -----x -x---x -x---- -x---- -----x -x---x -x---x "
"-x---x ----x- -xxxxx -xxxxx -xxxxx -xxxxx -xxxxx ----x- -xxxxx -xxxxx "
"-x---x ----x- -x---- -----x -----x -----x -x---x ---x-- -x---x -----x "
"-xxxxx ----x- -xxxxx -xxxxx -----x -xxxxx -xxxxx ---x-- -xxxxx -xxxxx "
"------ ------ ------ ------ ------ ------ ------ ------ ------ ------ "
};

static const char *letters = { /* ugly */
"------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ "
"-xxxxx -xxxxx -xxxxx -xxxx- -xxxxx -xxxxx -xxxxx -x---x --xx-- -----x -x--x- -x---- -x---x -x---x --xxx- -xxxx- -xxxx- -xxxx- -xxxxx -xxxxx -x---x -x---x -x---x -x---x -x---x -xxxxx "
"-x---x -x---x -x---- -x---x -x---- -x---- -x---- -x---x --xx-- -----x -x-x-- -x---- -xxxxx -xx--x -x---x -x---x -x---- -x---x -x---- ---x-- -x---x -x---x --x-x- --x-x- -x---x ----x- "
"-xxxxx -xxxxx -x---- -x---x -xxxxx -xxxx- -xxxxx -xxxxx --xx-- -----x -xx--- -x---- -x---x -x-x-x -x---x -xxxx- -x---- -xxxx- -xxxxx ---x-- -x---x -x---x ---x-- ---x-- -x-x-x ---x-- "
"-x---x -x---x -x---- -x---x -x---- -x---- -x---x -x---x --xx-- -x---x -x-x-- -x---- -x---x -x--xx -x---x -x---- -x---- -x-x-- -----x ---x-- -x---x -xx-xx --x-x- ---x-- -xx-xx --x--- "
"-x---x -xxxxx -xxxxx -xxxx- -xxxxx -x---- -xxxxx -x---x --xx-- -xxxxx -x--x- -xxxx- -x---x -x---x --xxx- -x---- -xxxx- -x--xx -xxxxx ---x-- --xxx- ---x-- -x---x ---x-- -x---x -xxxxx "
"------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ ------ "
};


static __inline__ void putpixel (int x, xcolnr c8)
{
	uae_u16 *p = (uae_u16 *)xlinebuffer + x;
	*p = c8;
}

static _INLINE_ void write_tdnumber (int x, int y, int num)
{
    int j;
    uae_u8 *numptr;
    numptr = (uae_u8 *)(numbers + num * TD_NUM_WIDTH + 10 * TD_NUM_WIDTH * y);
    for (j = 0; j < TD_NUM_WIDTH; j++) {
		putpixel (x + j, *numptr == 'x' ? xcolors[0xfff] : xcolors[0x000]);
		numptr++;
    }
}

static _INLINE_ void write_tdletter (int x, int y, char ch)
{
    int j;
    uae_u8 *numptr;
	
    numptr = (uae_u8 *)(letters + (ch-65) * TD_NUM_WIDTH + 26 * TD_NUM_WIDTH * y);
  
	for (j = 0; j < TD_NUM_WIDTH; j++) {
	putpixel (x + j, *numptr == 'x' ? xcolors[0xfff] : xcolors[0x000]);
	numptr++;
    }
}static _INLINE_ void status_led_info (int led, int *track, int *on, int *on_rgb, int *off_rgb)
{
    if (led > 0) {
        *track = gui_data.drive_track[led - 1];
        *on = gui_data.drive_motor[led - 1];
        *on_rgb = 0x0f0;
        *off_rgb = 0x040;
    } else if (led < -1) {
        *track = idletime_percent;
        *on = 1;
        *on_rgb = 0x666;
        *off_rgb = 0x666;
    } else if (led < 0) {
        *track = gui_data.fps;
        *on = gui_data.powerled;
        *on_rgb = 0xf00;
        *off_rgb = 0x400;
    } else {
        *track = -2;
        int state = is_cd32_mode() ? ((gui_data.cdled != HDLED_OFF) ? gui_data.cdled : gui_data.hdled) : gui_data.hdled;
        switch (state) {
            case HDLED_OFF:
                *on = 0;
                *on_rgb = 0x004;
                *off_rgb = 0x004;
                break;
            case HDLED_READ:
                *on = 1;
                *on_rgb = 0x00f;
                *off_rgb = 0x004;
                break;
            default:
                *on = 1;
                *on_rgb = 0xf00;
                *off_rgb = 0x400;
                break;
        }
    }
}

static _INLINE_ int status_area_lines (void)
{
    return auto_display_area_lines > 0 ? auto_display_area_lines : mainMenu_displayedLines;
}

static _INLINE_ void draw_status_line (int line, int top_mode)
{
    int x, y, i, j, led, on;
    int on_rgb, off_rgb, c;
    int track;
    int gfxvid_width;

    if (auto_display_status_width > 0)
        gfxvid_width = auto_display_status_width;
    else if (mainMenu_displayHires)
        gfxvid_width = var_GFXVIDINFO_WIDTH * 2;
    else
        gfxvid_width = var_GFXVIDINFO_WIDTH;

    if (prSDLScreen != NULL) {
        int row_pixels = (int)(prSDLScreen->pitch / GFXVIDINFO_PIXBYTES);
        if (gfxvid_width > row_pixels)
            gfxvid_width = row_pixels;
    }
    if (gfxvid_width < TD_PADX + TD_LED_WIDTH)
        gfxvid_width = TD_PADX + TD_LED_WIDTH;

    if (td_pos & TD_RIGHT)
        x = gfxvid_width - TD_PADX - 6 * TD_WIDTH;
    else
        x = TD_PADX;

    y = top_mode ? line : line - (status_area_lines() - TD_TOTAL_HEIGHT);
    xlinebuffer = row_map[line];
    x += 100 - (TD_WIDTH * (mainMenu_drives - 1)) - TD_WIDTH;

    if (x + TD_LED_WIDTH + TD_WIDTH * (mainMenu_drives + 2) > gfxvid_width)
        x = gfxvid_width - TD_LED_WIDTH - TD_WIDTH * (mainMenu_drives + 2);
    if (x < TD_PADX)
        x = TD_PADX;

    uae4all_memclr(xlinebuffer + (x - 4) * GFXVIDINFO_PIXBYTES, (gfxvid_width - x + 4) * GFXVIDINFO_PIXBYTES);

    for (led = -2; led < (mainMenu_drives + 1); led++) {
        status_led_info(led, &track, &on, &on_rgb, &off_rgb);
        c = xcolors[on ? on_rgb : off_rgb];

        for (j = 0; j < TD_LED_WIDTH; j++)
            putpixel(x + j, c);

        if (y >= TD_PADY && y - TD_PADY < TD_NUM_HEIGHT) {
            if (track >= 0) {
                int tn = track >= 100 ? 3 : 2;
                int offs = (TD_LED_WIDTH - tn * TD_NUM_WIDTH) / 2;
                if (track >= 100) {
                    write_tdnumber(x + offs, y - TD_PADY, track / 100);
                    offs += TD_NUM_WIDTH;
                }
                write_tdnumber(x + offs, y - TD_PADY, (track / 10) % 10);
                write_tdnumber(x + offs + TD_NUM_WIDTH, y - TD_PADY, track % 10);
            } else if (is_cd32_mode()) {
                int offs = (TD_LED_WIDTH - 2 * TD_NUM_WIDTH) / 2;
                write_tdletter(x + offs, y - TD_PADY, 'C');
                write_tdletter(x + offs + TD_NUM_WIDTH, y - TD_PADY, 'D');
            } else if (nr_units(currprefs.mountinfo) > 0) {
                int offs = (TD_LED_WIDTH - 2 * TD_NUM_WIDTH) / 2;
                write_tdletter(x + offs, y - TD_PADY, 'H');
                write_tdletter(x + offs + TD_NUM_WIDTH, y - TD_PADY, 'D');
            }
        }
        x += TD_WIDTH;
    }
}

static _INLINE_ void draw_status_vertical (int line)
{
    int gfxvid_width;
    int x;
    int i;
    int segment_h = 7;
    int segment_gap = 3;
    int count = mainMenu_drives + 3;
    int total_h;
    int first_y;
    int segment;
    int on;
    int track;
    int on_rgb;
    int off_rgb;
    int c;

    if (auto_display_status_width > 0)
        gfxvid_width = auto_display_status_width;
    else if (mainMenu_displayHires)
        gfxvid_width = var_GFXVIDINFO_WIDTH * 2;
    else
        gfxvid_width = var_GFXVIDINFO_WIDTH;

    if (prSDLScreen != NULL) {
        int row_pixels = (int)(prSDLScreen->pitch / GFXVIDINFO_PIXBYTES);
        if (gfxvid_width > row_pixels)
            gfxvid_width = row_pixels;
    }
    if (gfxvid_width < TD_PADX + 24)
        gfxvid_width = TD_PADX + 24;

    if (count < 3) count = 3;
    if (count > 8) count = 8;
    total_h = count * segment_h + (count - 1) * segment_gap;
    first_y = (status_area_lines() - total_h) / 2;
    x = gfxvid_width - TD_PADX - 10;
    if (x < TD_PADX)
        x = TD_PADX;
    xlinebuffer = row_map[line];

    uae4all_memclr(xlinebuffer + (x - 2) * GFXVIDINFO_PIXBYTES, 14 * GFXVIDINFO_PIXBYTES);

    segment = (line - first_y) / (segment_h + segment_gap);
    if (segment < 0 || segment >= count || (line - first_y) % (segment_h + segment_gap) >= segment_h)
        return;

    status_led_info(segment - 2, &track, &on, &on_rgb, &off_rgb);
    c = xcolors[on ? on_rgb : off_rgb];
    for (i = 0; i < 10; i++)
        putpixel(x + i, c);
}

void check_all_prefs(void)
{

	check_prefs_changed_audio ();
	check_prefs_changed_custom ();
	init_row_map ();
	init_aspect_maps ();
	notice_screen_contents_lost ();
	notice_new_xcolors ();
}


static int auto_crop_first = -1;
static int auto_crop_last = -1;
static int auto_crop_shrink_timer = 0;
static int auto_crop_cached_start = -1;
static int auto_crop_throttle = 0;

void reset_auto_crop(void)
{
    auto_crop_first = -1;
    auto_crop_last = -1;
    auto_crop_shrink_timer = 0;
    auto_crop_cached_start = -1;
    auto_crop_throttle = 0;
    reset_auto_display();
}

static _INLINE_ void finish_drawing_frame (void)
{
	int i;

	lockscr();

	int auto_display = 0;
	int auto_start_line = -1;

	if (auto_display_needs_clear > 0 && !displayAutoMode) {
#ifdef __PSP2__
		SDL_Surface *clear_target = vita_filters_get_emu_surface();
		uae4all_memclr (gfx_mem, gfx_rowbytes * (unsigned)(clear_target != NULL ? clear_target->h : mainMenu_displayedLines));
#else
		uae4all_memclr (gfx_mem, gfx_rowbytes * (unsigned)(prSDLScreen != NULL ? prSDLScreen->h : mainMenu_displayedLines));
#endif
		auto_display_needs_clear--;
	}

	if (displayAutoMode) {
		int auto_scan_end = linestate_first_undecided;
		if (auto_scan_end > maxvpos + 1)
			auto_scan_end = maxvpos + 1;
		if (auto_scan_end < minfirstline)
			auto_scan_end = minfirstline;

		struct AutoDisplayRect frameRect;
		auto_display_scan_decisions (line_decisions, curr_drawinfo, auto_scan_end,
			diwfirstword, diwlastword, plffirstline, plflastline,
			minfirstline, maxvpos, max_diwlastword,
			AUTO_DISPLAY_SURFACE_HEIGHT, &frameRect);
		auto_display_commit (&autoDisplayRect, &frameRect, minfirstline, maxvpos,
			AUTO_DISPLAY_SURFACE_HEIGHT, AUTO_DISPLAY_SHRINK_FRAMES, &auto_display_timer);
		if (autoDisplayRect.valid) {
			int vleft, vright, vadj;
			int max_units = max_diwlastword;
#ifdef __PSP2__
			SDL_Surface *target_surf = vita_filters_get_emu_surface();
#else
			SDL_Surface *target_surf = prSDLScreen;
#endif
			if (target_surf != NULL) {
				int surface_units = autoDisplayRect.hires ? (target_surf->w >> 1) : target_surf->w;
				if (surface_units < max_units)
					max_units = surface_units;
			}
			auto_display = 1;
			mainMenu_displayHires = autoDisplayRect.hires;
			auto_display_source (&autoDisplayRect, max_units, &vleft, &vright, &vadj, &auto_start_line);
			var_GFXVIDINFO_WIDTH = vright - vleft;
			var_VISIBLE_LEFT_BORDER = vleft;
			var_VISIBLE_RIGHT_BORDER = vright;
			var_LINETOSCR_X_ADJUST_BYTES = vadj - moveX;
			auto_display_status_width = (vright - vleft) * (autoDisplayRect.hires ? 2 : 1);

			int rect_changed = (auto_display_needs_clear > 0) ||
				last_cleared_auto_rect.left != autoDisplayRect.left ||
				last_cleared_auto_rect.width != autoDisplayRect.width ||
				last_cleared_auto_rect.top != autoDisplayRect.top ||
				last_cleared_auto_rect.height != autoDisplayRect.height ||
				last_cleared_auto_rect.hires != autoDisplayRect.hires ||
				!last_cleared_auto_rect.valid;

			if (rect_changed) {
				uae4all_memclr (gfx_mem, gfx_rowbytes * (unsigned)(target_surf != NULL ? target_surf->h : mainMenu_displayedLines));
				last_cleared_auto_rect = autoDisplayRect;
				if (auto_display_needs_clear > 0)
					auto_display_needs_clear--;
				write_log ("[VITA] auto geometry: rect %d,%d %dx%d hires=%d w=%d ladj=%d\n",
					autoDisplayRect.left, autoDisplayRect.top, autoDisplayRect.width,
					autoDisplayRect.height, autoDisplayRect.hires, var_GFXVIDINFO_WIDTH,
					var_LINETOSCR_X_ADJUST_BYTES);
			}
		}
	}

	if(mainMenu_displayHires)
	{
		pfield_do_linetoscr=(line_draw_func *)pfield_do_linetoscr_0_640;
		pfield_do_fill_line=(line_draw_func *)pfield_do_fill_line_0_640;
	}
	else
	{
		pfield_do_linetoscr=(line_draw_func *)pfield_do_linetoscr_0;
		pfield_do_fill_line=(line_draw_func *)pfield_do_fill_line_0;
	}

	int window_first = minfirstline;
	int window_last = maxvpos;
	int default_start = (window_first + window_last - mainMenu_displayedLines) / 2;
	if (default_start < window_first)
		default_start = window_first;
	int start_line = default_start;

	if (!auto_display && mainMenu_autoCrop && mainMenu_displayedLines < 286) {
		if (auto_crop_cached_start != -1 && (++auto_crop_throttle % 16) != 0) {
			start_line = auto_crop_cached_start;
		} else {
			const int crop_margin = 8;
			int scan_start = window_first;
			int scan_end = window_last + 1;
			if (scan_end > linestate_first_undecided)
				scan_end = linestate_first_undecided;
			if (scan_end <= scan_start)
				scan_end = scan_start + 1;

			int frame_first = -1;
			int frame_last = -1;
			for (int l = scan_start; l < scan_end; l++) {
				struct draw_info *dip = curr_drawinfo + l;
				/* Only actual bitplanes and hardware sprites represent visible game graphics.
				 * Color changes alone occur during blank Copper palette setups at line 26/310. */
				if ((line_decisions[l].plfleft != -1 && line_decisions[l].nr_planes > 0) ||
				    dip->nr_sprites > 0) {
					if (frame_first == -1) frame_first = l;
					frame_last = l;
				}
			}

			/* The hardware DIW is the reliable per-game envelope. Use it as
			 * a fallback and union it with rendered-line detection so blank
			 * score/footer lines are not discarded. */
			int diw_first = plffirstline;
			int diw_last = plflastline - 1;
			if (diw_first >= window_first && diw_first <= window_last &&
			    diw_last >= diw_first && diw_last <= window_last) {
				if (frame_first == -1 || diw_first < frame_first)
					frame_first = diw_first;
				if (frame_last == -1 || diw_last > frame_last)
					frame_last = diw_last;
			}

			if (frame_first == -1) frame_first = default_start;
			if (frame_last < frame_first) frame_last = scan_end - 1;

			frame_first -= crop_margin;
			frame_last += crop_margin;
			if (frame_first < window_first) frame_first = window_first;
			if (frame_last > window_last) frame_last = window_last;

			/* Expand immediately, but delay shrinking. This keeps the game
			 * stable during screen transitions while still adapting when the
			 * game genuinely selects another vertical mode. */
			if (auto_crop_first == -1) {
				auto_crop_first = frame_first;
				auto_crop_last = frame_last;
				auto_crop_shrink_timer = 0;
			} else {
				if (frame_first < auto_crop_first) {
					auto_crop_first = frame_first;
					auto_crop_shrink_timer = 0;
				}
				if (frame_last > auto_crop_last) {
					auto_crop_last = frame_last;
					auto_crop_shrink_timer = 0;
				}
				if (frame_first > auto_crop_first || frame_last < auto_crop_last) {
					auto_crop_shrink_timer++;
					if (auto_crop_shrink_timer >= 60) {
						auto_crop_first = frame_first;
						auto_crop_last = frame_last;
						auto_crop_shrink_timer = 0;
					}
				} else {
					auto_crop_shrink_timer = 0;
				}
			}

			if (auto_crop_first != -1 && auto_crop_last >= auto_crop_first) {
				int active_height = auto_crop_last - auto_crop_first + 1;
				if (mainMenu_displayedLines >= active_height) {
					/* Display mode fits the whole game: center active area with balanced margins */
					int margin = (mainMenu_displayedLines - active_height) / 2;
					start_line = auto_crop_first - margin;
				} else {
					int active_midpoint = auto_crop_first + active_height / 2;
					start_line = active_midpoint - mainMenu_displayedLines / 2;
				}
			}
			auto_crop_cached_start = start_line;
		}
	}

	if (auto_display) {
		start_line = auto_start_line;
		if (start_line < window_first)
			start_line = window_first;
		if (start_line + autoDisplayRect.height - 1 > window_last)
			start_line = window_last - autoDisplayRect.height + 1;
		if (start_line < window_first)
			start_line = window_first;
	} else {
#if defined(__PSP2__)
		int screen_offset_lines = (mainMenu_screenOffsetY * mainMenu_displayedLines) / 544;
		start_line += moveY - screen_offset_lines;
#else
		start_line += moveY;
#endif

		if (start_line < window_first)
			start_line = window_first;
		int max_start_line = window_last - mainMenu_displayedLines + 1;
		if (max_start_line < window_first)
			max_start_line = window_first;
		if (start_line > max_start_line)
			start_line = max_start_line;
	}

	int draw_lines = auto_display ? autoDisplayRect.height : mainMenu_displayedLines;
	if (draw_lines > mainMenu_displayedLines)
		draw_lines = mainMenu_displayedLines;
	auto_display_area_lines = auto_display ? draw_lines : 0;

	for (i = 0; i < draw_lines; i++) {
		int active_line = start_line + i;
		if (active_line < minfirstline || active_line >= linestate_first_undecided || active_line > maxvpos)
			pfield_draw_line (minfirstline, i);
		else
			pfield_draw_line (active_line, i);
	}

		/* HD LED off delay */
		static int countdown = HDLED_TIMEOUT;
		if (gui_data.hdled != HDLED_OFF) 
		{
			if (countdown-- <= 0) {
				gui_data.hdled = HDLED_OFF;
				countdown = HDLED_TIMEOUT;
			}
		} else {
			countdown = HDLED_TIMEOUT;
		}

		/* CD LED off delay */
		static int cd_countdown = HDLED_TIMEOUT;
		if (gui_data.cdled != HDLED_OFF) 
		{
			if (cd_countdown-- <= 0) {
				gui_data.cdled = HDLED_OFF;
				cd_countdown = HDLED_TIMEOUT;
			}
		} else {
			cd_countdown = HDLED_TIMEOUT;
		}

	if (mainMenu_showStatus == 0 || mainMenu_showStatus == 1)
	{
		int top_mode = mainMenu_showStatus == 1;
		int first_line = top_mode ? 0 : status_area_lines() - TD_TOTAL_HEIGHT;
		if (first_line < 0) first_line = 0;
		for (i = 0; i < TD_TOTAL_HEIGHT && first_line + i < status_area_lines(); i++)
			draw_status_line(first_line + i, top_mode);
	}
	else if (mainMenu_showStatus == 3)
	{
		for (i = 0; i < status_area_lines(); i++)
			draw_status_vertical(i);
	}
	drawfinished=1;
	do_flush_screen ();
}

void vsync_handle_redraw (int long_frame, int lof_changed)
{
#ifdef __PSP2__
	SDL_Surface *redraw_target = vita_filters_get_emu_surface();
	if(redraw_target != NULL && gfx_mem != (char *)redraw_target->pixels)
	{
    init_row_map();
	}
#else
	if(gfx_mem != (char *)prSDLScreen->pixels)
	{
		// These may have changed in vsync_handler
    init_row_map();
	}
#endif

	last_redraw_point++;
	count_frame ();
	if (lof_changed || ! interlace_seen || last_redraw_point >= 2 || long_frame) {
		last_redraw_point = 0;
		interlace_seen = 0;
      
		if (framecnt == 0)
			finish_drawing_frame ();
		
		/* At this point, we have finished both the hardware and the
		 * drawing frame. Essentially, we are outside of all loops and
		 * can do some things which would cause confusion if they were
		 * done at other times.
		 */
		if (savestate_state == STATE_DOSAVE)
		{
			custom_prepare_savestate ();
			savestate_state = STATE_SAVE;
			pause_sound();
			save_thumb(SCREENSHOT, screenshot_filename);
			save_state (savestate_filename, "Description!");
			resume_sound();
			gui_set_message("Saved", 50);
			savestate_state = 0;
		}
		else if (savestate_state == STATE_DORESTORE)
		{
			pause_sound();
			savestate_state = STATE_RESTORE;
			uae_reset ();
		}

		if (quit_program < 0) {
			quit_program = -quit_program;
			set_special (SPCFLAG_BRK);
#ifdef USE_FAME_CORE
			m68k_release_timeslice();
#endif
			filesys_prepare_reset (); 
			return;
		}

		framecnt = fs_framecnt;

		if (framecnt == 0)
			init_drawing_frame ();
	}
}

void hsync_record_line_state (int lineno)
{
  if (framecnt != 0)
  	return;

  linestate_first_undecided = lineno + 1;
}

void reset_drawing (void)
{
    max_diwstop = 0;

    linestate_first_undecided = 0;
    
    xlinebuffer = gfx_mem;

    init_aspect_maps ();

    init_row_map();

    last_redraw_point = 0;

    uae4all_memclr(spixels, sizeof spixels);
    uae4all_memclr(&spixstate, sizeof spixstate);

    reset_auto_crop();
    init_drawing_frame ();
}

void drawing_init ()
{
    native2amiga_line_map = 0;
    amiga2aspect_line_map = 0;
    reset_auto_crop();
    gen_pfield_tables();
}


void moveVertical(int value)
{
	moveY += value;
	if(moveY<-40)
		moveY=-40;
	else if(moveY>80)
		moveY=80;
}
