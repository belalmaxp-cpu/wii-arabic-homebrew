/*
 * brfnt_inspect.c — Safe Read-Only BRFNT Header Inspector
 * Part of libwiiarabic
 */

#include "brfnt_inspect.h"
#include "arabic_bidi.h"
#include <string.h>

static uint16_t read_u16_be(const uint8_t *p) {
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

static uint32_t read_u32_be(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) |
           ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  |
           ((uint32_t)p[3]);
}

bool wii_brfnt_inspect_buffer(const uint8_t *data, size_t len, WiiBrfntInfo *out) {
    if (!data || !out || len < 16) return false;
    memset(out, 0, sizeof(*out));

    /* Check RFNT magic ("RFNT" = 0x52464E54) */
    if (data[0] != 'R' || data[1] != 'F' || data[2] != 'N' || data[3] != 'T') {
        return false;
    }

    out->valid_magic = true;
    uint16_t bom = read_u16_be(data + 4);
    out->big_endian = (bom == 0xFEFF);
    out->version = read_u16_be(data + 6);
    out->file_size = read_u32_be(data + 8);
    uint16_t header_size = read_u16_be(data + 12);
    out->block_count = read_u16_be(data + 14);

    if (!out->big_endian || header_size < 16 || header_size > len) {
        return false;
    }

    size_t offset = header_size;
    for (uint16_t b = 0; b < out->block_count && offset + 8 <= len; ++b) {
        const uint8_t *blk = data + offset;
        uint32_t blk_size = read_u32_be(blk + 4);
        if (blk_size < 8 || offset + blk_size > len) break;

        if (memcmp(blk, "FINF", 4) == 0 && blk_size >= 20) {
            out->line_feed = blk[9];
            out->encoding = blk[11];
            out->max_width = blk[13];
            out->max_height = blk[14];
        } else if (memcmp(blk, "TGLP", 4) == 0 && blk_size >= 20) {
            out->cell_width = blk[8];
            out->cell_height = blk[9];
            out->texture_format = blk[19];
        } else if (memcmp(blk, "CMAP", 4) == 0 && blk_size >= 16) {
            out->cmap_sections++;
            uint16_t code_begin = read_u16_be(blk + 8);
            uint16_t code_end = read_u16_be(blk + 10);
            if (code_begin <= 0x064A && code_end >= 0x0621) {
                out->has_arabic_base = true;
            }
            if (code_begin <= 0xFEFC && code_end >= 0xFE80) {
                out->has_pres_forms_b = true;
            }
        }

        offset += blk_size;
    }

    return true;
}

size_t wii_brfnt_preshape_utf8(const char *logical_utf8, char *dst_utf8, size_t dst_cap) {
    WiiBidiLineInfo info;
    return wii_arabic_process_line_utf8(logical_utf8, dst_utf8, dst_cap, &info);
}
