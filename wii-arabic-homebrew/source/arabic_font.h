/*
 * arabic_font.h — Dual-Font FreeType2 Script Router & GX Glyph Cache for Wii
 * Part of libwiiarabic
 *
 * Strictly routes ONLY Arabic codepoints (U+0600..06FF, U+FB50..FDFF, U+FE70..FEFF)
 * to the Arabic TTF face. All Latin, English, European, and symbol codepoints stay
 * on the application's original font face untouched.
 */

#ifndef WII_ARABIC_FONT_H
#define WII_ARABIC_FONT_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct WiiArabicFont WiiArabicFont;

/* Initialize dual-font context using FreeType2 (on Wii or when WII_USE_FREETYPE is defined). */
WiiArabicFont *wii_arabic_font_init(
    const char *latin_ttf_path,
    const char *arabic_ttf_path,
    int pixel_size
);

/* Release FreeType faces and GX texture cache. */
void wii_arabic_font_destroy(WiiArabicFont *font);

/* Returns true if both faces loaded; returns false if arabic face missing (graceful fallback). */
bool wii_arabic_font_has_arabic_face(const WiiArabicFont *font);

/* Measure pixel width of a single logical UTF-8 line (shapes Arabic internally if present). */
int wii_arabic_font_measure_width(WiiArabicFont *font, const char *logical_utf8);

/*
 * Draw a single UTF-8 line onto the GX framebuffer:
 * - If the line contains NO Arabic: draws left-aligned at (x, baseline_y) using ONLY latin_face.
 * - If the line contains Arabic: shapes + BiDi reorders, routes Arabic glyphs to arabic_face
 *   and Latin/number glyphs to latin_face, and draws right-aligned when right_align_rtl is true.
 */
void wii_arabic_font_draw_line(
    WiiArabicFont *font,
    const char *logical_utf8,
    int x,
    int right_edge_x,
    int baseline_y,
    uint32_t rgba_color,
    bool right_align_rtl
);

#ifdef __cplusplus
}
#endif

#endif /* WII_ARABIC_FONT_H */
