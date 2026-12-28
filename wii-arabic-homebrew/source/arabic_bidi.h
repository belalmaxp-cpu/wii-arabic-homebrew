/*
 * arabic_bidi.h — Strict Arabic-Only BiDi Reordering & Line Prep for Wii
 * Part of libwiiarabic
 *
 * Guarantees:
 * - Pure C99, zero heap allocation.
 * - Any line without Arabic characters bypasses BiDi completely (verbatim LTR).
 * - Preserves embedded English/Latin words, acronyms, URLs, and numbers in LTR order.
 * - Mirrors paired brackets inside RTL context: ( ) [ ] { } < > « »
 * - Keeps Tashkeel attached immediately after its base shaped letter when reversed.
 */

#ifndef WII_ARABIC_BIDI_H
#define WII_ARABIC_BIDI_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    WII_DIR_LTR = 0,
    WII_DIR_RTL = 1
} WiiTextDirection;

typedef struct {
    WiiTextDirection direction;
    bool contains_arabic;
    size_t codepoint_count;
} WiiBidiLineInfo;

/* Returns true if codepoint is an ASCII/European or Arabic-Indic digit */
bool wii_bidi_is_digit(uint32_t cp);

/* Mirrors paired brackets for RTL display (returns original if not paired) */
uint32_t wii_bidi_mirror_char(uint32_t cp);

/*
 * Shapes Arabic contextual forms AND converts a single logical line into
 * visual order suitable for simple LTR glyph-by-glyph renderers (FreeTypeGX,
 * GRRLIB, SDL_ttf, or pre-shaped BRFNT strings).
 *
 * IMPORTANT: Word-wrap long paragraphs BEFORE calling this function!
 */
size_t wii_arabic_process_line_utf32(
    const uint32_t *logical_src,
    size_t src_len,
    uint32_t *visual_dst,
    size_t dst_cap,
    WiiBidiLineInfo *out_info
);

/* Convenience UTF-8 wrapper for single-line processing. */
size_t wii_arabic_process_line_utf8(
    const char *logical_utf8,
    char *visual_utf8,
    size_t dst_cap,
    WiiBidiLineInfo *out_info
);

#ifdef __cplusplus
}
#endif

#endif /* WII_ARABIC_BIDI_H */
