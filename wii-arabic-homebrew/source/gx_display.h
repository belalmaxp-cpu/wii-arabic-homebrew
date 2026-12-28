/*
 * gx_display.h — libogc GX / VIDEO 2D Display Helper for Nintendo Wii
 * Part of Wii Arabic Kit
 */

#ifndef WII_GX_DISPLAY_H
#define WII_GX_DISPLAY_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Initialize VIDEO (480i/480p NTSC/PAL auto-detect), double-buffered XFB, and GX FIFO. */
void wii_gx_init(void);

/* Begin a 2D orthographic frame (640x480 logical coordinates). */
void wii_gx_begin_frame(uint32_t clear_rgba);

/* End frame, copy EFB to next XFB, flush GX, and wait for VSync. */
void wii_gx_end_frame(void);

/* Draw a solid RGBA rectangle in 2D screen space. */
void wii_gx_draw_rect(int x, int y, int w, int h, uint32_t rgba);

/* Draw a single tiled GX_TF_I8 alpha glyph tinted with rgba_color. */
void wii_gx_draw_i8_glyph(
    uint8_t *tiled_i8_buf,
    int tex_w,
    int tex_h,
    int dst_x,
    int dst_y,
    int draw_w,
    int draw_h,
    uint32_t rgba_color
);

/* Clean shutdown before exiting to Homebrew Channel. */
void wii_gx_shutdown(void);

#ifdef __cplusplus
}
#endif

#endif /* WII_GX_DISPLAY_H */
