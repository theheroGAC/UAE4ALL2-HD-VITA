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
static int s_last_ow = -1;
static int s_last_oh = -1;
static int s_lut_sw = -1;
static int s_lut_dw = -1;
static uint16_t s_sx_lut[960];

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
    s_last_ow = -1;
    s_last_oh = -1;
    s_lut_sw = -1;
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
    s_last_ow = -1;
    s_last_oh = -1;
    s_lut_sw = -1;
}

int vita_filters_is_active(void)
{
    return (mainMenu_shader >= 2 && mainMenu_shader <= 6 &&
            s_emu_surface != NULL && prSDLScreen != NULL) ? 1 : 0;
}

void vita_filters_reset_clear(void)
{
    s_clear_frames = 3;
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
    float sx = 960.0f / (float)rw;
    float sy = 544.0f / (float)rh;
    float scale = sx < sy ? sx : sy;
    int dw = (int)((float)rw * scale + 0.5f);
    int dh = (int)((float)rh * scale + 0.5f);
    if (dw < 1) dw = 1;
    if (dh < 1) dh = 1;
    if (dw > max_w) dw = max_w;
    if (dh > max_h) dh = max_h;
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
    s_lut_sw = sw;
    s_lut_dw = dw;
}

static void expand_row_to_base(const uint16_t *srow, uint16_t *base, int dw)
{
    int x = 0;
    for (; x + 4 <= dw; x += 4) {
        base[x] = srow[s_sx_lut[x]];
        base[x + 1] = srow[s_sx_lut[x + 1]];
        base[x + 2] = srow[s_sx_lut[x + 2]];
        base[x + 3] = srow[s_sx_lut[x + 3]];
    }
    for (; x < dw; x++)
        base[x] = srow[s_sx_lut[x]];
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
    uint16_t row_bright[960];
    uint16_t row_dark[960];
    const uint16x8_t m25 = vdupq_n_u16(0xE79CU);
    ensure_sx_lut(sw, dw);
    int prev_sy = -1;

    for (int y = 0; y < dh; y++) {
        int sy = (y * sh) / dh;
        if (sy >= sh) sy = sh - 1;
        if (sy != prev_sy) {
            expand_row_to_base(src + (size_t)sy * spitch, row_bright, dw);
            int x = 0;
            for (; x + 8 <= dw; x += 8) {
                uint16x8_t p = vld1q_u16(row_bright + x);
                vst1q_u16(row_dark + x, vshrq_n_u16(vandq_u16(p, m25), 2));
            }
            for (; x < dw; x++)
                row_dark[x] = rgb565_scale_25(row_bright[x]);
            prev_sy = sy;
        }
        uint16_t *drow = dst + (size_t)y * dpitch;
        memcpy(drow, (y & 1) ? row_dark : row_bright, (size_t)dw * 2);
    }
}

static void render_native_aperture(const uint16_t *src, int spitch, int sw, int sh,
                                   uint16_t *dst, int dpitch, int dw, int dh)
{
    uint16_t base[960];
    uint16_t row_even[960];
    uint16_t row_odd[960];
    const uint16x8_t m50 = vdupq_n_u16(0xF7DEU);
    ensure_sx_lut(sw, dw);
    int prev_sy = -1;

    for (int y = 0; y < dh; y++) {
        int sy = (y * sh) / dh;
        if (sy >= sh) sy = sh - 1;
        if (sy != prev_sy) {
            expand_row_to_base(src + (size_t)sy * spitch, base, dw);
            int x = 0;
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
            for (; x < dw; x++) {
                uint16_t p = base[x];
                uint16_t d = rgb565_scale_37(p);
                int phase = x % 3;
                if (phase == 0)
                    row_even[x] = (uint16_t)((p & 0xF800U) | (d & 0x07FFU));
                else if (phase == 1)
                    row_even[x] = (uint16_t)((p & 0x07E0U) | (d & 0xF81FU));
                else
                    row_even[x] = (uint16_t)((p & 0x001FU) | (d & 0xFFE0U));
            }
            int k = 0;
            for (; k + 8 <= dw; k += 8) {
                uint16x8_t p = vld1q_u16(row_even + k);
                vst1q_u16(row_odd + k, vshrq_n_u16(vandq_u16(p, m50), 1));
            }
            for (; k < dw; k++)
                row_odd[k] = rgb565_scale_50(row_even[k]);
            prev_sy = sy;
        }
        uint16_t *drow = dst + (size_t)y * dpitch;
        memcpy(drow, (y & 1) ? row_odd : row_even, (size_t)dw * 2);
    }
}

static void render_native_lcd_grid(const uint16_t *src, int spitch, int sw, int sh,
                                   uint16_t *dst, int dpitch, int dw, int dh)
{
    uint16_t base[960];
    uint16_t row_cell[960];
    uint16_t row_gap[960];
    const uint16x8_t m25 = vdupq_n_u16(0xE79CU);
    const uint16x8_t m12 = vdupq_n_u16(0xC718U);
    ensure_sx_lut(sw, dw);
    int prev_sy = -1;

    for (int y = 0; y < dh; y++) {
        int sy = (y * sh) / dh;
        if (sy >= sh) sy = sh - 1;
        if (sy != prev_sy) {
            expand_row_to_base(src + (size_t)sy * spitch, base, dw);
            memcpy(row_cell, base, (size_t)dw * 2);
            for (int x = 2; x < dw; x += 3)
                row_cell[x] = rgb565_scale_37(base[x]);
            int k = 0;
            for (; k + 8 <= dw; k += 8) {
                uint16x8_t p = vld1q_u16(base + k);
                uint16x8_t d = vaddq_u16(vshrq_n_u16(vandq_u16(p, m25), 2),
                                         vshrq_n_u16(vandq_u16(p, m12), 3));
                vst1q_u16(row_gap + k, d);
            }
            for (; k < dw; k++)
                row_gap[k] = rgb565_scale_37(base[k]);
            for (int x = 2; x < dw; x += 3)
                row_gap[x] = rgb565_scale_25(base[x]);
            prev_sy = sy;
        }
        uint16_t *drow = dst + (size_t)y * dpitch;
        memcpy(drow, (y % 3 == 2) ? row_gap : row_cell, (size_t)dw * 2);
    }
}

static void render_scale2x(const uint16_t *src, int spitch, int sw, int sh,
                           uint16_t *dst, int dpitch, int sx, int sy)
{
    if (sx == 1 && sy == 2) {
        for (int y = 0; y < sh; y++) {
            const uint16_t *row_u = src + (size_t)(y > 0 ? y - 1 : 0) * spitch;
            const uint16_t *row_c = src + (size_t)y * spitch;
            const uint16_t *row_d = src + (size_t)(y + 1 < sh ? y + 1 : sh - 1) * spitch;
            uint16_t *out0 = dst + (size_t)(y * 2) * dpitch;
            uint16_t *out1 = out0 + dpitch;
            for (int x = 0; x < sw; x++) {
                uint16_t E = row_c[x];
                uint16_t B = row_u[x];
                uint16_t H = row_d[x];
                uint16_t D = row_c[x > 0 ? x - 1 : 0];
                uint16_t F = row_c[x + 1 < sw ? x + 1 : sw - 1];
                if (B != H && D != F) {
                    out0[x] = (D == B || B == F) ? rgb565_avg50(E, B) : E;
                    out1[x] = (D == H || H == F) ? rgb565_avg50(E, H) : E;
                } else {
                    out0[x] = E;
                    out1[x] = E;
                }
            }
        }
        return;
    }

    if (sx != 2 || sy != 2) {
        render_sharp_bilinear(src, spitch, sw, sh, dst, dpitch, sx, sy);
        return;
    }

    for (int y = 0; y < sh; y++) {
        const uint16_t *row_u = src + (size_t)(y > 0 ? y - 1 : 0) * spitch;
        const uint16_t *row_c = src + (size_t)y * spitch;
        const uint16_t *row_d = src + (size_t)(y + 1 < sh ? y + 1 : sh - 1) * spitch;
        uint16_t *out0 = dst + (size_t)(y * 2) * dpitch;
        uint16_t *out1 = out0 + dpitch;

        for (int x = 0; x < sw; x++) {
            uint16_t E = row_c[x];
            uint16_t B = row_u[x];
            uint16_t H = row_d[x];
            uint16_t D = row_c[x > 0 ? x - 1 : 0];
            uint16_t F = row_c[x + 1 < sw ? x + 1 : sw - 1];

            if (B != H && D != F) {
                out0[x * 2] = (D == B) ? D : E;
                out0[x * 2 + 1] = (B == F) ? F : E;
                out1[x * 2] = (D == H) ? D : E;
                out1[x * 2 + 1] = (H == F) ? F : E;
            } else {
                out0[x * 2] = E;
                out0[x * 2 + 1] = E;
                out1[x * 2] = E;
                out1[x * 2 + 1] = E;
            }
        }
    }
}

static void clear_outer_if_needed(int ow, int oh)
{
    if (ow != s_last_ow || oh != s_last_oh) {
        s_clear_frames = 3;
        s_last_ow = ow;
        s_last_oh = oh;
    }
    if (s_clear_frames <= 0)
        return;

    if (oh < prSDLScreen->h) {
        SDL_Rect bot = { 0, (Sint16)oh, (Uint16)prSDLScreen->w, (Uint16)(prSDLScreen->h - oh) };
        SDL_FillRect(prSDLScreen, &bot, 0);
    }
    if (ow < prSDLScreen->w) {
        SDL_Rect rgt = { (Sint16)ow, 0, (Uint16)(prSDLScreen->w - ow), (Uint16)oh };
        SDL_FillRect(prSDLScreen, &rgt, 0);
    }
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
        if (dw > 960) dw = 960;
        clear_outer_if_needed(dw, dh);
        if (mainMenu_shader == 3)
            render_native_scanlines(src_ptr, spitch, sw, sh, dst_ptr, dpitch, dw, dh);
        else if (mainMenu_shader == 4)
            render_native_aperture(src_ptr, spitch, sw, sh, dst_ptr, dpitch, dw, dh);
        else
            render_native_lcd_grid(src_ptr, spitch, sw, sh, dst_ptr, dpitch, dw, dh);
        return;
    }

    int fx = 1, fy = 1;
    vita_filters_get_scales(sw, sh, prSDLScreen->w, prSDLScreen->h, &fx, &fy);
    int ow = sw * fx;
    int oh = sh * fy;
    clear_outer_if_needed(ow, oh);

    if (mainMenu_shader == 6)
        render_scale2x(src_ptr, spitch, sw, sh, dst_ptr, dpitch, fx, fy);
    else
        render_sharp_bilinear(src_ptr, spitch, sw, sh, dst_ptr, dpitch, fx, fy);
}

#endif
