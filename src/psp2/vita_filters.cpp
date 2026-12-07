#ifdef __PSP2__

#include "vita_filters.h"
#include "menu_config.h"
#include "auto_display.h"
#include <arm_neon.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

extern SDL_Surface *prSDLScreen;
extern int displayAutoMode;
extern struct AutoDisplayRect autoDisplayRect;

static SDL_Surface *s_emu_surface = NULL;
static int s_clear_frames = 0;
static int s_last_dx = -1;
static int s_last_dy = -1;
static int s_last_ow = -1;
static int s_last_oh = -1;
static int s_lut_sw = -1;
static int s_lut_dw = -1;
static int s_lut_mode = 0;
static int s_lut_chunks = 0;
static uint16_t s_sx_lut[960];
static uint16_t s_chunk_off[120];
static uint8x8_t s_chunk_m0[120];
static uint8x8_t s_chunk_m1[120];
static int s_lut_sh = -1;
static int s_lut_dh = -1;
static uint16_t s_sy_lut[544];

SDL_Surface *vita_filters_ensure_emu_surface(int w, int h, SDL_PixelFormat *fmt)
{
    if (w < 1) w = 320;
    if (h < 1) h = 240;

    if (s_emu_surface != NULL && s_emu_surface->w == w && s_emu_surface->h == h)
        return s_emu_surface;

    if (s_emu_surface != NULL) {
        SDL_FreeSurface(s_emu_surface);
        s_emu_surface = NULL;
    }

    Uint32 rmask = fmt ? fmt->Rmask : 0xF800;
    Uint32 gmask = fmt ? fmt->Gmask : 0x07E0;
    Uint32 bmask = fmt ? fmt->Bmask : 0x001F;
    Uint32 amask = fmt ? fmt->Amask : 0;

    s_emu_surface = SDL_CreateRGBSurface(SDL_SWSURFACE, w, h, 16, rmask, gmask, bmask, amask);
    if (s_emu_surface)
        SDL_FillRect(s_emu_surface, NULL, 0);

    s_clear_frames = 3;
    s_last_dx = -1;
    s_last_dy = -1;
    s_last_ow = -1;
    s_last_oh = -1;
    s_lut_sw = -1;
    s_lut_sh = -1;
    return s_emu_surface;
}

SDL_Surface *vita_filters_get_emu_surface(void)
{
    if (vita_filters_is_active())
        return s_emu_surface;
    return prSDLScreen;
}

void vita_filters_release_emu_surface(void)
{
    if (s_emu_surface != NULL) {
        SDL_FreeSurface(s_emu_surface);
        s_emu_surface = NULL;
    }
    s_clear_frames = 0;
    s_last_dx = -1;
    s_last_dy = -1;
    s_last_ow = -1;
    s_last_oh = -1;
    s_lut_sw = -1;
    s_lut_sh = -1;
}

int vita_filters_is_active(void)
{
    return (mainMenu_shader >= 2 && mainMenu_shader <= 6 &&
            s_emu_surface != NULL && prSDLScreen != NULL) ? 1 : 0;
}

void vita_filters_reset_clear(void)
{
    s_clear_frames = 3;
    s_last_dx = -1;
    s_last_dy = -1;
    s_last_ow = -1;
    s_last_oh = -1;
}

static void vita_filters_get_active_rect(int *rw, int *rh, int *hires)
{
    if (displayAutoMode && autoDisplayRect.valid && autoDisplayRect.width > 0 && autoDisplayRect.height > 0) {
        *rw = autoDisplayRect.width;
        *rh = autoDisplayRect.height;
        *hires = autoDisplayRect.hires ? 1 : 0;
    } else {
        *rw = visibleAreaWidth;
        *rh = mainMenu_displayedLines;
        *hires = 0;
    }
}

void vita_filters_get_source_crop(int *sx, int *sy, int *sw, int *sh)
{
    SDL_Surface *src = vita_filters_get_emu_surface();
    int max_w = src ? src->w : visibleAreaWidth;
    int max_h = src ? src->h : mainMenu_displayedLines;
    int rw = 0, rh = 0, hires = 0;
    vita_filters_get_active_rect(&rw, &rh, &hires);

    int cw = hires ? (rw * 2) : rw;
    int ch = rh;

    if (cw < 1) cw = 1;
    if (ch < 1) ch = 1;
    if (cw > max_w) cw = max_w;
    if (ch > max_h) ch = max_h;

    if (sx) *sx = 0;
    if (sy) *sy = 0;
    if (sw) *sw = cw;
    if (sh) *sh = ch;
}

static void vita_filters_get_scales(int sw, int sh, int dst_max_w, int dst_max_h, int *sx_out, int *sy_out)
{
    int sx = (sw <= 480 && sw * 2 <= dst_max_w) ? 2 : 1;
    int sy = (sh <= 300 && sh * 2 <= dst_max_h) ? 2 : 1;
    *sx_out = sx;
    *sy_out = sy;
}

static void vita_filters_compute_native_size(int rw, int rh, int *dw_out, int *dh_out)
{
    int max_w = prSDLScreen ? prSDLScreen->w : 960;
    int max_h = prSDLScreen ? prSDLScreen->h : 544;
    if (!displayAutoMode) {
        *dw_out = max_w;
        *dh_out = max_h;
        return;
    }
    if (rw < 1) rw = 1;
    if (rh < 1) rh = 1;
    int cap_w = max_w < 960 ? max_w : 960;
    int cap_h = max_h < 544 ? max_h : 544;
    float sx = (float)cap_w / (float)rw;
    float sy = (float)cap_h / (float)rh;
    float scale = sx < sy ? sx : sy;
    int dw = (int)((float)rw * scale + 0.5f);
    int dh = (int)((float)rh * scale + 0.5f);
    if (dw < 1) dw = 1;
    if (dh < 1) dh = 1;
    if (dw > cap_w) dw = cap_w;
    if (dh > cap_h) dh = cap_h;
    *dw_out = dw;
    *dh_out = dh;
}

void vita_filters_get_output_size_for_rect(int rw, int rh, int hires, int *ow, int *oh)
{
    int cw = hires ? (rw * 2) : rw;
    int ch = rh;
    if (s_emu_surface) {
        if (cw > s_emu_surface->w) cw = s_emu_surface->w;
        if (ch > s_emu_surface->h) ch = s_emu_surface->h;
    }
    if (cw < 1) cw = 1;
    if (ch < 1) ch = 1;

    if (!vita_filters_is_active()) {
        if (ow) *ow = cw;
        if (oh) *oh = ch;
        return;
    }

    if (mainMenu_shader >= 3 && mainMenu_shader <= 5) {
        int dw = 0, dh = 0;
        vita_filters_compute_native_size(rw, rh, &dw, &dh);
        if (ow) *ow = dw;
        if (oh) *oh = dh;
        return;
    }

    int fx = 1, fy = 1;
    vita_filters_get_scales(cw, ch, prSDLScreen->w, prSDLScreen->h, &fx, &fy);
    if (ow) *ow = cw * fx;
    if (oh) *oh = ch * fy;
}

void vita_filters_get_output_size(int *ow, int *oh)
{
    int rw = 0, rh = 0, hires = 0;
    vita_filters_get_active_rect(&rw, &rh, &hires);
    vita_filters_get_output_size_for_rect(rw, rh, hires, ow, oh);
}

static inline uint16_t rgb565_scale_25(uint16_t p)
{
    return (uint16_t)((p & 0xE79CU) >> 2);
}

static inline uint16_t rgb565_scale_37(uint16_t p)
{
    return (uint16_t)(((p & 0xE79CU) >> 2) + ((p & 0xC718U) >> 3));
}

static inline uint16_t rgb565_scale_50(uint16_t p)
{
    return (uint16_t)((p & 0xF7DEU) >> 1);
}

static inline uint16_t rgb565_avg50(uint16_t a, uint16_t b)
{
    return (uint16_t)((a & b) + (((a ^ b) & 0xF7DEU) >> 1));
}

static void ensure_sx_lut(int sw, int dw)
{
    if (s_lut_sw == sw && s_lut_dw == dw)
        return;
    if (dw > 960)
        dw = 960;
    for (int x = 0; x < dw; x++) {
        int sx = (x * sw) / dw;
        if (sx >= sw)
            sx = sw - 1;
        s_sx_lut[x] = (uint16_t)sx;
    }
    int nchunks = dw >> 3;
    int max_span = 0;
    for (int c = 0; c < nchunks; c++) {
        int x = c << 3;
        int span = (int)s_sx_lut[x + 7] - (int)s_sx_lut[x] + 1;
        if (span > max_span)
            max_span = span;
    }
    int mode = 0;
    int tbl_win = 0;
    if (nchunks > 0 && sw >= 8 && max_span <= 8) {
        mode = 1;
        tbl_win = 8;
    } else if (nchunks > 0 && sw >= 16 && max_span <= 16) {
        mode = 2;
        tbl_win = 16;
    }
    if (mode != 0) {
        for (int c = 0; c < nchunks; c++) {
            int x = c << 3;
            int s0 = (int)s_sx_lut[x];
            int base = (s0 + tbl_win <= sw) ? s0 : (sw - tbl_win);
            s_chunk_off[c] = (uint16_t)base;
            uint8_t mb[16];
            for (int k = 0; k < 8; k++) {
                uint8_t b = (uint8_t)(((int)s_sx_lut[x + k] - base) * 2);
                mb[k * 2] = b;
                mb[k * 2 + 1] = (uint8_t)(b + 1);
            }
            s_chunk_m0[c] = vld1_u8(mb);
            s_chunk_m1[c] = vld1_u8(mb + 8);
        }
    }
    s_lut_mode = mode;
    s_lut_chunks = nchunks;
    s_lut_sw = sw;
    s_lut_dw = dw;
}

static void ensure_sy_lut(int sh, int dh)
{
    if (s_lut_sh == sh && s_lut_dh == dh)
        return;
    if (dh > 544)
        dh = 544;
    for (int y = 0; y < dh; y++) {
        int sy = (y * sh) / dh;
        if (sy >= sh)
            sy = sh - 1;
        s_sy_lut[y] = (uint16_t)sy;
    }
    s_lut_sh = sh;
    s_lut_dh = dh;
}

static inline uint16x8_t neon_scale_37(uint16x8_t p, uint16x8_t m25, uint16x8_t m12)
{
    return vaddq_u16(vshrq_n_u16(vandq_u16(p, m25), 2),
                     vshrq_n_u16(vandq_u16(p, m12), 3));
}

static inline const uint16_t *prepare_base_row(const uint16_t *srow, uint16_t *scratch, int sw, int dw)
{
    if (sw == dw)
        return srow;
    if (dw == sw * 2) {
        int x = 0;
        for (; x + 8 <= sw; x += 8) {
            uint16x8_t p = vld1q_u16(srow + x);
            uint16x8x2_t z = vzipq_u16(p, p);
            vst1q_u16(scratch + x * 2, z.val[0]);
            vst1q_u16(scratch + x * 2 + 8, z.val[1]);
        }
        for (; x < sw; x++) {
            uint16_t v = srow[x];
            scratch[x * 2] = v;
            scratch[x * 2 + 1] = v;
        }
        return scratch;
    }
    int x = 0;
    if (s_lut_mode == 1) {
        int nchunks = s_lut_chunks;
        uint8_t *dst8 = (uint8_t *)scratch;
        for (int c = 0; c < nchunks; c++, dst8 += 16) {
            uint8x16_t q = vld1q_u8((const uint8_t *)(srow + s_chunk_off[c]));
            uint8x8x2_t tbl;
            tbl.val[0] = vget_low_u8(q);
            tbl.val[1] = vget_high_u8(q);
            uint8x8_t r0 = vtbl2_u8(tbl, s_chunk_m0[c]);
            uint8x8_t r1 = vtbl2_u8(tbl, s_chunk_m1[c]);
            vst1q_u8(dst8, vcombine_u8(r0, r1));
        }
        x = nchunks << 3;
    } else if (s_lut_mode == 2) {
        int nchunks = s_lut_chunks;
        uint8_t *dst8 = (uint8_t *)scratch;
        for (int c = 0; c < nchunks; c++, dst8 += 16) {
            const uint8_t *sp = (const uint8_t *)(srow + s_chunk_off[c]);
            uint8x16_t q0 = vld1q_u8(sp);
            uint8x16_t q1 = vld1q_u8(sp + 16);
            uint8x8x4_t tbl;
            tbl.val[0] = vget_low_u8(q0);
            tbl.val[1] = vget_high_u8(q0);
            tbl.val[2] = vget_low_u8(q1);
            tbl.val[3] = vget_high_u8(q1);
            uint8x8_t r0 = vtbl4_u8(tbl, s_chunk_m0[c]);
            uint8x8_t r1 = vtbl4_u8(tbl, s_chunk_m1[c]);
            vst1q_u8(dst8, vcombine_u8(r0, r1));
        }
        x = nchunks << 3;
    }
    for (; x < dw; x++)
        scratch[x] = srow[s_sx_lut[x]];
    return scratch;
}

static void render_sharp_bilinear(const uint16_t *src, int spitch, int sw, int sh,
                                  uint16_t *dst, int dpitch, int sx, int sy)
{
    for (int y = 0; y < sh; y++) {
        const uint16_t *srow = src + (size_t)y * spitch;
        uint16_t *d0 = dst + (size_t)(y * sy) * dpitch;
        if (sx == 2) {
            int x = 0;
            for (; x + 8 <= sw; x += 8) {
                uint16x8_t p = vld1q_u16(srow + x);
                uint16x8x2_t z = vzipq_u16(p, p);
                vst1q_u16(d0 + x * 2, z.val[0]);
                vst1q_u16(d0 + x * 2 + 8, z.val[1]);
            }
            for (; x < sw; x++) {
                uint16_t v = srow[x];
                d0[x * 2] = v;
                d0[x * 2 + 1] = v;
            }
        } else {
            memcpy(d0, srow, (size_t)sw * 2);
        }
        if (sy == 2) {
            uint16_t *d1 = d0 + dpitch;
            memcpy(d1, d0, (size_t)(sw * sx) * 2);
        }
    }
}

static void render_native_scanlines(const uint16_t *src, int spitch, int sw, int sh,
                                    uint16_t *dst, int dpitch, int dw, int dh)
{
    if (dw > 960) dw = 960;
    if (dh > 544) dh = 544;
    uint16_t base_buf[960] __attribute__((aligned(16)));
    const uint16x8_t m50 = vdupq_n_u16(0xF7DEU);
    ensure_sx_lut(sw, dw);
    ensure_sy_lut(sh, dh);
    int base_sy = -1;
    const uint16_t *base = base_buf;

    for (int y = 0; y < dh; y++) {
        int sy = s_sy_lut[y];
        if (sy != base_sy) {
            base = prepare_base_row(src + (size_t)sy * spitch, base_buf, sw, dw);
            base_sy = sy;
        }
        uint16_t *drow = dst + (size_t)y * dpitch;
        if (y & 1) {
            int k = 0;
            for (; k + 16 <= dw; k += 16) {
                uint16x8_t p0 = vld1q_u16(base + k);
                uint16x8_t p1 = vld1q_u16(base + k + 8);
                vst1q_u16(drow + k, vshrq_n_u16(vandq_u16(p0, m50), 1));
                vst1q_u16(drow + k + 8, vshrq_n_u16(vandq_u16(p1, m50), 1));
            }
            for (; k + 8 <= dw; k += 8) {
                uint16x8_t p0 = vld1q_u16(base + k);
                vst1q_u16(drow + k, vshrq_n_u16(vandq_u16(p0, m50), 1));
            }
            for (; k < dw; k++)
                drow[k] = rgb565_scale_50(base[k]);
        } else {
            memcpy(drow, base, (size_t)dw * 2);
        }
    }
}

static void render_native_aperture(const uint16_t *src, int spitch, int sw, int sh,
                                   uint16_t *dst, int dpitch, int dw, int dh)
{
    if (dw > 960) dw = 960;
    if (dh > 544) dh = 544;
    uint16_t base_buf[960] __attribute__((aligned(16)));
    uint16_t row_even[960] __attribute__((aligned(16)));
    const uint16x8_t m25 = vdupq_n_u16(0xE79CU);
    const uint16x8_t m12 = vdupq_n_u16(0xC718U);
    const uint16x8_t m50 = vdupq_n_u16(0xF7DEU);
    const uint16x8_t mR = vdupq_n_u16(0xF800U);
    const uint16x8_t mnR = vdupq_n_u16(0x07FFU);
    const uint16x8_t mG = vdupq_n_u16(0x07E0U);
    const uint16x8_t mnG = vdupq_n_u16(0xF81FU);
    const uint16x8_t mB = vdupq_n_u16(0x001FU);
    const uint16x8_t mnB = vdupq_n_u16(0xFFE0U);
    ensure_sx_lut(sw, dw);
    ensure_sy_lut(sh, dh);
    int even_sy = -1;

    for (int y = 0; y < dh; y++) {
        int sy = s_sy_lut[y];
        if (sy != even_sy) {
            const uint16_t *base = prepare_base_row(src + (size_t)sy * spitch, base_buf, sw, dw);
            int x = 0;
            for (; x + 24 <= dw; x += 24) {
                uint16x8x3_t p = vld3q_u16(base + x);
                uint16x8_t d0 = neon_scale_37(p.val[0], m25, m12);
                uint16x8_t d1 = neon_scale_37(p.val[1], m25, m12);
                uint16x8_t d2 = neon_scale_37(p.val[2], m25, m12);
                uint16x8x3_t out;
                out.val[0] = vorrq_u16(vandq_u16(p.val[0], mR), vandq_u16(d0, mnR));
                out.val[1] = vorrq_u16(vandq_u16(p.val[1], mG), vandq_u16(d1, mnG));
                out.val[2] = vorrq_u16(vandq_u16(p.val[2], mB), vandq_u16(d2, mnB));
                vst3q_u16(row_even + x, out);
            }
            for (; x + 3 <= dw; x += 3) {
                uint16_t p0 = base[x];
                uint16_t p1 = base[x + 1];
                uint16_t p2 = base[x + 2];
                uint16_t d0 = rgb565_scale_37(p0);
                uint16_t d1 = rgb565_scale_37(p1);
                uint16_t d2 = rgb565_scale_37(p2);
                row_even[x] = (uint16_t)((p0 & 0xF800U) | (d0 & 0x07FFU));
                row_even[x + 1] = (uint16_t)((p1 & 0x07E0U) | (d1 & 0xF81FU));
                row_even[x + 2] = (uint16_t)((p2 & 0x001FU) | (d2 & 0xFFE0U));
            }
            if (x < dw) {
                uint16_t p0 = base[x];
                uint16_t d0 = rgb565_scale_37(p0);
                row_even[x] = (uint16_t)((p0 & 0xF800U) | (d0 & 0x07FFU));
                x++;
            }
            if (x < dw) {
                uint16_t p1 = base[x];
                uint16_t d1 = rgb565_scale_37(p1);
                row_even[x] = (uint16_t)((p1 & 0x07E0U) | (d1 & 0xF81FU));
            }
            even_sy = sy;
        }
        uint16_t *drow = dst + (size_t)y * dpitch;
        if (y & 1) {
            int k = 0;
            for (; k + 16 <= dw; k += 16) {
                uint16x8_t p0 = vld1q_u16(row_even + k);
                uint16x8_t p1 = vld1q_u16(row_even + k + 8);
                vst1q_u16(drow + k, vshrq_n_u16(vandq_u16(p0, m50), 1));
                vst1q_u16(drow + k + 8, vshrq_n_u16(vandq_u16(p1, m50), 1));
            }
            for (; k + 8 <= dw; k += 8) {
                uint16x8_t p0 = vld1q_u16(row_even + k);
                vst1q_u16(drow + k, vshrq_n_u16(vandq_u16(p0, m50), 1));
            }
            for (; k < dw; k++)
                drow[k] = rgb565_scale_50(row_even[k]);
        } else {
            memcpy(drow, row_even, (size_t)dw * 2);
        }
    }
}

static void render_native_lcd_grid(const uint16_t *src, int spitch, int sw, int sh,
                                   uint16_t *dst, int dpitch, int dw, int dh)
{
    if (dw > 960) dw = 960;
    if (dh > 544) dh = 544;
    uint16_t base_buf[960] __attribute__((aligned(16)));
    uint16_t row_cell[960] __attribute__((aligned(16)));
    uint16_t row_gap[960] __attribute__((aligned(16)));
    const uint16x8_t m25 = vdupq_n_u16(0xE79CU);
    const uint16x8_t m12 = vdupq_n_u16(0xC718U);
    ensure_sx_lut(sw, dw);
    ensure_sy_lut(sh, dh);
    int base_sy = -1;
    int cell_sy = -1;
    int gap_sy = -1;
    const uint16_t *base = base_buf;
    int ym3 = 0;

    for (int y = 0; y < dh; y++) {
        int sy = s_sy_lut[y];
        if (sy != base_sy) {
            base = prepare_base_row(src + (size_t)sy * spitch, base_buf, sw, dw);
            base_sy = sy;
        }
        uint16_t *drow = dst + (size_t)y * dpitch;
        if (ym3 == 2) {
            if (gap_sy != sy) {
                int x = 0;
                for (; x + 24 <= dw; x += 24) {
                    uint16x8x3_t p = vld3q_u16(base + x);
                    uint16x8x3_t out;
                    out.val[0] = neon_scale_37(p.val[0], m25, m12);
                    out.val[1] = neon_scale_37(p.val[1], m25, m12);
                    out.val[2] = vshrq_n_u16(vandq_u16(p.val[2], m25), 2);
                    vst3q_u16(row_gap + x, out);
                }
                for (; x + 3 <= dw; x += 3) {
                    row_gap[x] = rgb565_scale_37(base[x]);
                    row_gap[x + 1] = rgb565_scale_37(base[x + 1]);
                    row_gap[x + 2] = rgb565_scale_25(base[x + 2]);
                }
                for (; x < dw; x++)
                    row_gap[x] = rgb565_scale_37(base[x]);
                gap_sy = sy;
            }
            memcpy(drow, row_gap, (size_t)dw * 2);
        } else {
            if (cell_sy != sy) {
                int x = 0;
                for (; x + 24 <= dw; x += 24) {
                    uint16x8x3_t p = vld3q_u16(base + x);
                    uint16x8x3_t out;
                    out.val[0] = p.val[0];
                    out.val[1] = p.val[1];
                    out.val[2] = neon_scale_37(p.val[2], m25, m12);
                    vst3q_u16(row_cell + x, out);
                }
                for (; x + 3 <= dw; x += 3) {
                    row_cell[x] = base[x];
                    row_cell[x + 1] = base[x + 1];
                    row_cell[x + 2] = rgb565_scale_37(base[x + 2]);
                }
                for (; x < dw; x++)
                    row_cell[x] = base[x];
                cell_sy = sy;
            }
            memcpy(drow, row_cell, (size_t)dw * 2);
        }
        if (++ym3 == 3)
            ym3 = 0;
    }
}

static void render_scale2x(const uint16_t *src, int spitch, int sw, int sh,
                           uint16_t *dst, int dpitch, int sx, int sy)
{
    uint16_t row0[960] __attribute__((aligned(16)));
    uint16_t row1[960] __attribute__((aligned(16)));

    if (sx == 1 && sy == 2) {
        int copy_w = sw <= 960 ? sw : 960;
        for (int y = 0; y < sh; y++) {
            const uint16_t *row_u = src + (size_t)(y > 0 ? y - 1 : 0) * spitch;
            const uint16_t *row_c = src + (size_t)y * spitch;
            const uint16_t *row_d = src + (size_t)(y + 1 < sh ? y + 1 : sh - 1) * spitch;
            uint16_t *out0 = dst + (size_t)(y * 2) * dpitch;
            uint16_t *out1 = out0 + dpitch;
            for (int x = 0; x < copy_w; x++) {
                uint16_t E = row_c[x];
                uint16_t B = row_u[x];
                uint16_t H = row_d[x];
                uint16_t D = row_c[x > 0 ? x - 1 : 0];
                uint16_t F = row_c[x + 1 < sw ? x + 1 : sw - 1];
                if (B != H && D != F) {
                    row0[x] = (D == B || B == F) ? rgb565_avg50(E, B) : E;
                    row1[x] = (D == H || H == F) ? rgb565_avg50(E, H) : E;
                } else {
                    row0[x] = E;
                    row1[x] = E;
                }
            }
            memcpy(out0, row0, (size_t)copy_w * 2);
            memcpy(out1, row1, (size_t)copy_w * 2);
        }
        return;
    }

    if (sx != 2 || sy != 2) {
        render_sharp_bilinear(src, spitch, sw, sh, dst, dpitch, sx, sy);
        return;
    }

    int max_x = sw <= 480 ? sw : 480;
    for (int y = 0; y < sh; y++) {
        const uint16_t *row_u = src + (size_t)(y > 0 ? y - 1 : 0) * spitch;
        const uint16_t *row_c = src + (size_t)y * spitch;
        const uint16_t *row_d = src + (size_t)(y + 1 < sh ? y + 1 : sh - 1) * spitch;
        uint16_t *out0 = dst + (size_t)(y * 2) * dpitch;
        uint16_t *out1 = out0 + dpitch;

        if (max_x > 0) {
            uint16_t E = row_c[0];
            uint16_t B = row_u[0];
            uint16_t H = row_d[0];
            uint16_t D = E;
            uint16_t F = max_x > 1 ? row_c[1] : E;
            if (B != H && D != F) {
                row0[0] = (D == B) ? D : E;
                row0[1] = (B == F) ? F : E;
                row1[0] = (D == H) ? D : E;
                row1[1] = (H == F) ? F : E;
            } else {
                row0[0] = E;
                row0[1] = E;
                row1[0] = E;
                row1[1] = E;
            }
        }
        for (int x = 1; x < max_x - 1; x++) {
            uint16_t E = row_c[x];
            uint16_t B = row_u[x];
            uint16_t H = row_d[x];
            if (B != H) {
                uint16_t D = row_c[x - 1];
                uint16_t F = row_c[x + 1];
                if (D != F) {
                    row0[x * 2] = (D == B) ? D : E;
                    row0[x * 2 + 1] = (B == F) ? F : E;
                    row1[x * 2] = (D == H) ? D : E;
                    row1[x * 2 + 1] = (H == F) ? F : E;
                    continue;
                }
            }
            row0[x * 2] = E;
            row0[x * 2 + 1] = E;
            row1[x * 2] = E;
            row1[x * 2 + 1] = E;
        }
        if (max_x > 1) {
            int x = max_x - 1;
            uint16_t E = row_c[x];
            uint16_t B = row_u[x];
            uint16_t H = row_d[x];
            uint16_t D = row_c[x - 1];
            uint16_t F = (x + 1 < sw) ? row_c[x + 1] : E;
            if (B != H && D != F) {
                row0[x * 2] = (D == B) ? D : E;
                row0[x * 2 + 1] = (B == F) ? F : E;
                row1[x * 2] = (D == H) ? D : E;
                row1[x * 2 + 1] = (H == F) ? F : E;
            } else {
                row0[x * 2] = E;
                row0[x * 2 + 1] = E;
                row1[x * 2] = E;
                row1[x * 2 + 1] = E;
            }
        }
        memcpy(out0, row0, (size_t)(max_x * 2) * 2);
        memcpy(out1, row1, (size_t)(max_x * 2) * 2);
    }
}

static void clear_u16_rect(uint16_t *base, int pitch_u16, int x, int y, int w, int h)
{
    if (w <= 0 || h <= 0)
        return;
    size_t bytes = (size_t)w * 2;
    for (int row = 0; row < h; row++)
        memset(base + (size_t)(y + row) * pitch_u16 + x, 0, bytes);
}

static void clear_outer_if_needed(int dx, int dy, int ow, int oh)
{
    if (dx != s_last_dx || dy != s_last_dy || ow != s_last_ow || oh != s_last_oh) {
        s_clear_frames = 3;
        s_last_dx = dx;
        s_last_dy = dy;
        s_last_ow = ow;
        s_last_oh = oh;
    }
    if (s_clear_frames <= 0)
        return;

    uint16_t *dst = (uint16_t *)prSDLScreen->pixels;
    int dpitch = prSDLScreen->pitch >> 1;
    int W = prSDLScreen->w;
    int H = prSDLScreen->h;
    if (dx < 0) dx = 0;
    if (dy < 0) dy = 0;
    if (dx + ow > W) ow = W - dx;
    if (dy + oh > H) oh = H - dy;

    clear_u16_rect(dst, dpitch, 0, 0, W, dy);
    clear_u16_rect(dst, dpitch, 0, dy + oh, W, H - (dy + oh));
    clear_u16_rect(dst, dpitch, 0, dy, dx, oh);
    clear_u16_rect(dst, dpitch, dx + ow, dy, W - (dx + ow), oh);
    s_clear_frames--;
}

void vita_filters_present(void)
{
    if (!vita_filters_is_active())
        return;

    int rw = 0, rh = 0, hires = 0;
    vita_filters_get_active_rect(&rw, &rh, &hires);

    int sx = 0, sy = 0, sw = 0, sh = 0;
    vita_filters_get_source_crop(&sx, &sy, &sw, &sh);

    const uint16_t *src_ptr = (const uint16_t *)((const uint8_t *)s_emu_surface->pixels + (size_t)sy * s_emu_surface->pitch) + sx;
    int spitch = s_emu_surface->pitch >> 1;
    uint16_t *dst_ptr = (uint16_t *)prSDLScreen->pixels;
    int dpitch = prSDLScreen->pitch >> 1;

    if (mainMenu_shader >= 3 && mainMenu_shader <= 5) {
        int dw = 0, dh = 0;
        vita_filters_compute_native_size(rw, rh, &dw, &dh);
        int max_w = prSDLScreen->w < 960 ? prSDLScreen->w : 960;
        int max_h = prSDLScreen->h < 544 ? prSDLScreen->h : 544;
        if (dw > max_w) dw = max_w;
        if (dh > max_h) dh = max_h;
        int dx = (prSDLScreen->w > dw) ? ((prSDLScreen->w - dw) / 2) : 0;
        int dy = (prSDLScreen->h > dh) ? ((prSDLScreen->h - dh) / 2) : 0;
        clear_outer_if_needed(dx, dy, dw, dh);
        uint16_t *native_dst = dst_ptr + (size_t)dy * dpitch + dx;
        if (mainMenu_shader == 3)
            render_native_scanlines(src_ptr, spitch, sw, sh, native_dst, dpitch, dw, dh);
        else if (mainMenu_shader == 4)
            render_native_aperture(src_ptr, spitch, sw, sh, native_dst, dpitch, dw, dh);
        else
            render_native_lcd_grid(src_ptr, spitch, sw, sh, native_dst, dpitch, dw, dh);
        return;
    }

    int fx = 1, fy = 1;
    vita_filters_get_scales(sw, sh, prSDLScreen->w, prSDLScreen->h, &fx, &fy);
    int ow = sw * fx;
    int oh = sh * fy;
    clear_outer_if_needed(0, 0, ow, oh);

    if (mainMenu_shader == 6)
        render_scale2x(src_ptr, spitch, sw, sh, dst_ptr, dpitch, fx, fy);
    else
        render_sharp_bilinear(src_ptr, spitch, sw, sh, dst_ptr, dpitch, fx, fy);
}

#endif
