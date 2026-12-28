/*
 * brfnt_inspect.h — Safe Read-Only BRFNT Inspector & Static Pre-Shaper
 * Part of libwiiarabic
 *
 * Inspects Nintendo Wii Binary Revolution Font (RFNT) files read-only from SD.
 * NEVER writes to Wii NAND or System Menu partitions.
 */

#ifndef WII_BRFNT_INSPECT_H
#define WII_BRFNT_INSPECT_H

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    bool valid_magic;
    bool big_endian;
    uint16_t version;
    uint32_t file_size;
    uint16_t block_count;
    uint8_t encoding;        /* 0=UTF-8, 1=UTF-16, 2=Shift-JIS, 3=CP1252 */
    uint8_t line_feed;
    uint8_t max_width;
    uint8_t max_height;
    uint8_t texture_format;  /* GX format e.g. I4=0, IA4=2, I8=1 */
    uint16_t cell_width;
    uint16_t cell_height;
    bool has_arabic_base;    /* Any glyph in U+0621..U+064A */
    bool has_pres_forms_b;   /* Any glyph in U+FE80..U+FEFC */
    uint32_t cmap_sections;
} WiiBrfntInfo;

/* Parses a BRFNT binary buffer safely in read-only mode. */
bool wii_brfnt_inspect_buffer(const uint8_t *data, size_t len, WiiBrfntInfo *out);

/* Helper that pre-shapes + visually orders a UTF-8 string for legacy BRFNT/bitmap engines. */
size_t wii_brfnt_preshape_utf8(const char *logical_utf8, char *dst_utf8, size_t dst_cap);

#ifdef __cplusplus
}
#endif

#endif /* WII_BRFNT_INSPECT_H */
