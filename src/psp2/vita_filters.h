#ifndef VITA_FILTERS_H
#define VITA_FILTERS_H

#include <SDL.h>

#ifdef __cplusplus
extern "C" {
#endif

SDL_Surface *vita_filters_ensure_emu_surface(int w, int h, SDL_PixelFormat *fmt);
SDL_Surface *vita_filters_get_emu_surface(void);
void vita_filters_release_emu_surface(void);
int vita_filters_is_active(void);
int vita_filters_is_native_grid(void);
void vita_filters_reset_clear(void);
void vita_filters_get_source_crop(int *sx, int *sy, int *sw, int *sh);
void vita_filters_get_output_size_for_rect(int rw, int rh, int hires, int *ow, int *oh);
void vita_filters_get_output_size(int *ow, int *oh);
void vita_filters_present(void);
void vita_reset_auto_display_scaling(void);

#ifdef __cplusplus
}
#endif

#endif
