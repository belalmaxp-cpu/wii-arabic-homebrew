/*
 * arabic_shaper.h — Zero-dependency C99 Arabic Contextual Shaper for Nintendo Wii
 * Part of libwiiarabic (devkitPPC / libogc / Homebrew Channel compatible)
 *
 * Guarantees:
 * - Pure C99, zero dynamic memory allocation (MEM1/MEM2 safe).
 * - Handles all standard Arabic letters (U+0621..U+064A), Tatweel, and common
 *   extended letters (Persian/Urdu safe fallback).
 * - Preserves Tashkeel diacritics (U+064B..U+065F, U+0670) transparently so
 *   neighbor joining still connects vocalized words accurately.
 * - Collapses mandatory Lam-Alef ligatures (U+FEF5..U+FEFC) in isolated/final forms.
 * - Strings with NO Arabic codepoints are left completely untouched.
 */

#ifndef WII_ARABIC_SHAPER_H
#define WII_ARABIC_SHAPER_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    WII_JOIN_NONE = 0,
    WII_JOIN_RIGHT = 1,
    WII_JOIN_DUAL = 2,
    WII_JOIN_TRANSPARENT = 3
} WiiArabicJoinType;

typedef enum {
    WII_FORM_ISOLATED = 0,
    WII_FORM_FINAL = 1,
    WII_FORM_INITIAL = 2,
    WII_FORM_MEDIAL = 3,
    WII_FORM_LIGATURE_ISO = 4,
    WII_FORM_LIGATURE_FIN = 5
} WiiArabicForm;

typedef struct {
    uint32_t base;      /* Original Unicode scalar (e.g. U+0628) */
    uint32_t isolated;  /* Presentation Form isolated */
    uint32_t final;     /* Presentation Form final (0 if none) */
    uint32_t initial;   /* Presentation Form initial (0 if none) */
    uint32_t medial;    /* Presentation Form medial (0 if none) */
    WiiArabicJoinType join;
} WiiArabicGlyphEntry;

/* UTF-8 <-> UTF-32 helpers */
size_t wii_utf8_decode_one(const char *src, size_t max_len, uint32_t *out_cp);
size_t wii_utf8_encode_one(uint32_t cp, char *dst, size_t cap);
size_t wii_utf8_to_utf32(const char *src, uint32_t *dst, size_t max_cps);
size_t wii_utf32_to_utf8(const uint32_t *src, size_t len, char *dst, size_t cap);

/* Arabic character classification */
bool wii_is_tashkeel(uint32_t cp);
bool wii_is_arabic_letter(uint32_t cp);
bool wii_is_arabic_presentation_form(uint32_t cp);
bool wii_is_arabic_script(uint32_t cp);
bool wii_has_arabic_utf32(const uint32_t *cps, size_t len);
bool wii_has_arabic_utf8(const char *utf8);

/* Glyph lookup & shaping */
const WiiArabicGlyphEntry *wii_arabic_lookup(uint32_t base_cp);
WiiArabicJoinType wii_arabic_join_type(uint32_t cp);

/*
 * Shapes an array of UTF-32 codepoints in-order (logical order preserved).
 * Non-Arabic codepoints pass through untouched.
 * Returns number of output codepoints written to dst.
 * Optional out_forms receives the resolved WiiArabicForm for each output item.
 */
size_t wii_arabic_shape_utf32(
    const uint32_t *src,
    size_t src_len,
    uint32_t *dst,
    size_t dst_cap,
    WiiArabicForm *out_forms
);

/* Convenience UTF-8 wrapper (logical order preserved). */
size_t wii_arabic_shape_utf8(const char *src, char *dst, size_t dst_cap);

#ifdef __cplusplus
}
#endif

#endif /* WII_ARABIC_SHAPER_H */
