/*
 * arabic_bidi.c — Strict Arabic-Only BiDi Reordering Engine for Nintendo Wii
 * Part of libwiiarabic
 */

#include "arabic_bidi.h"
#include "arabic_shaper.h"

typedef enum {
    BIDI_CLS_NEUTRAL = 0,
    BIDI_CLS_LTR     = 1,
    BIDI_CLS_RTL     = 2,
    BIDI_CLS_NUM     = 3,
    BIDI_CLS_MARK    = 4
} WiiBidiClass;

bool wii_bidi_is_digit(uint32_t cp) {
    return (cp >= '0' && cp <= '9') ||
           (cp >= 0x0660 && cp <= 0x0669) || /* Arabic-Indic digits */
           (cp >= 0x06F0 && cp <= 0x06F9);   /* Extended Arabic-Indic */
}

uint32_t wii_bidi_mirror_char(uint32_t cp) {
    switch (cp) {
        case '(':    return ')';
        case ')':    return '(';
        case '[':    return ']';
        case ']':    return '[';
        case '{':    return '}';
        case '}':    return '{';
        case '<':    return '>';
        case '>':    return '<';
        case 0x00AB: return 0x00BB; /* « <-> » */
        case 0x00BB: return 0x00AB;
        default:     return cp;
    }
}

static WiiBidiClass classify_cp(uint32_t cp) {
    if (wii_is_tashkeel(cp)) return BIDI_CLS_MARK;
    if (wii_bidi_is_digit(cp)) return BIDI_CLS_NUM;
    if (wii_is_arabic_letter(cp) || wii_is_arabic_presentation_form(cp) ||
        cp == 0x060C || cp == 0x061B || cp == 0x061F) {
        return BIDI_CLS_RTL;
    }
    if ((cp >= 'A' && cp <= 'Z') || (cp >= 'a' && cp <= 'z') ||
        (cp >= 0x00C0 && cp <= 0x024F) || /* Latin Extended */
        (cp >= 0x0370 && cp <= 0x03FF) || /* Greek */
        (cp >= 0x0400 && cp <= 0x04FF) || /* Cyrillic */
        (cp >= 0x3040 && cp <= 0x30FF) || /* Japanese Kana */
        (cp >= 0x4E00 && cp <= 0x9FFF)) { /* CJK */
        return BIDI_CLS_LTR;
    }
    return BIDI_CLS_NEUTRAL;
}

/* Reverses a slice of codepoints while keeping Tashkeel marks attached to their base letter */
static void reverse_rtl_keeping_marks(uint32_t *buf, size_t start, size_t end) {
    if (end <= start + 1) return;

    uint32_t temp[1024];
    size_t len = end - start;
    if (len > 1024) return;

    size_t out = 0;
    size_t i = end;
    while (i > start) {
        size_t cluster_end = i;
        size_t cluster_start = i - 1;
        while (cluster_start > start && wii_is_tashkeel(buf[cluster_start])) {
            cluster_start--;
        }
        /* Copy base glyph first, then its trailing diacritics in original order */
        for (size_t k = cluster_start; k < cluster_end; ++k) {
            temp[out++] = buf[k];
        }
        i = cluster_start;
    }

    for (size_t k = 0; k < len; ++k) {
        buf[start + k] = temp[k];
    }
}

static bool is_ltr_joiner_punct(uint32_t cp) {
    return cp == '.' || cp == ',' || cp == ':' || cp == '/' ||
           cp == '-' || cp == '_' || cp == '+' || cp == '%' ||
           cp == '#';
}

size_t wii_arabic_process_line_utf32(
    const uint32_t *logical_src,
    size_t src_len,
    uint32_t *visual_dst,
    size_t dst_cap,
    WiiBidiLineInfo *out_info
) {
    if (!logical_src || !visual_dst || dst_cap == 0) return 0;

    /* STRICT ARABIC-ONLY GATE: non-Arabic strings remain 100% unchanged */
    bool has_ar = wii_has_arabic_utf32(logical_src, src_len);
    if (!has_ar) {
        size_t n = (src_len < dst_cap) ? src_len : dst_cap;
        for (size_t i = 0; i < n; ++i) {
            visual_dst[i] = logical_src[i];
        }
        if (out_info) {
            out_info->direction = WII_DIR_LTR;
            out_info->contains_arabic = false;
            out_info->codepoint_count = n;
        }
        return n;
    }

    /* Step 1: Shape Arabic runs in logical order (preserves Latin/numbers) */
    uint32_t shaped[1024];
    size_t shaped_len = wii_arabic_shape_utf32(logical_src, src_len, shaped, 1024, NULL);
    if (shaped_len > dst_cap) shaped_len = dst_cap;

    /* Step 2: Determine base paragraph direction from first strong character */
    WiiTextDirection base_dir = WII_DIR_RTL;
    for (size_t i = 0; i < shaped_len; ++i) {
        WiiBidiClass c = classify_cp(shaped[i]);
        if (c == BIDI_CLS_RTL) { base_dir = WII_DIR_RTL; break; }
        if (c == BIDI_CLS_LTR) { base_dir = WII_DIR_LTR; break; }
    }

    /* Step 3: Resolve character classes and mirror brackets in RTL context */
    WiiBidiClass cls[1024];
    for (size_t i = 0; i < shaped_len; ++i) {
        cls[i] = classify_cp(shaped[i]);
    }

    /* Promote numbers & LTR-adjacent internal punctuation (e.g. "v4.3", "IOS80", "24/7", "64 MB") */
    for (size_t i = 0; i < shaped_len; ++i) {
        if (cls[i] == BIDI_CLS_NUM) {
            cls[i] = BIDI_CLS_LTR;
        } else if (is_ltr_joiner_punct(shaped[i]) && i > 0 && i + 1 < shaped_len) {
            WiiBidiClass prev = cls[i - 1];
            WiiBidiClass next = classify_cp(shaped[i + 1]);
            if ((prev == BIDI_CLS_LTR || prev == BIDI_CLS_NUM) &&
                (next == BIDI_CLS_LTR || next == BIDI_CLS_NUM)) {
                cls[i] = BIDI_CLS_LTR;
            }
        }
    }

    /* Keep single spaces inside multi-word English phrases (e.g. "Homebrew Channel") in LTR */
    for (size_t i = 1; i + 1 < shaped_len; ++i) {
        if (shaped[i] == ' ' && cls[i - 1] == BIDI_CLS_LTR && cls[i + 1] == BIDI_CLS_LTR) {
            cls[i] = BIDI_CLS_LTR;
        }
    }

    for (size_t i = 0; i < shaped_len; ++i) {
        visual_dst[i] = shaped[i];
    }

    if (base_dir == WII_DIR_RTL) {
        /* Mirror paired brackets only when NOT part of an embedded LTR run */
        for (size_t i = 0; i < shaped_len; ++i) {
            if (cls[i] != BIDI_CLS_LTR) {
                visual_dst[i] = wii_bidi_mirror_char(visual_dst[i]);
            }
        }

        /* Reverse the entire RTL line while keeping Tashkeel attached */
        reverse_rtl_keeping_marks(visual_dst, 0, shaped_len);

        /* Recompute classes on reversed buffer and flip each contiguous LTR run back to LTR */
        size_t i = 0;
        while (i < shaped_len) {
            WiiBidiClass c = classify_cp(visual_dst[i]);
            if (c == BIDI_CLS_LTR || c == BIDI_CLS_NUM) {
                size_t run_start = i;
                size_t run_end = i + 1;
                while (run_end < shaped_len) {
                    WiiBidiClass nc = classify_cp(visual_dst[run_end]);
                    if (nc == BIDI_CLS_LTR || nc == BIDI_CLS_NUM) {
                        run_end++;
                        continue;
                    }
                    if ((visual_dst[run_end] == ' ' || is_ltr_joiner_punct(visual_dst[run_end])) &&
                        run_end + 1 < shaped_len) {
                        WiiBidiClass look = classify_cp(visual_dst[run_end + 1]);
                        if (look == BIDI_CLS_LTR || look == BIDI_CLS_NUM) {
                            run_end++;
                            continue;
                        }
                    }
                    break;
                }
                /* Flip LTR run back to natural left-to-right reading order */
                size_t l = run_start, r = run_end - 1;
                while (l < r) {
                    uint32_t tmp = visual_dst[l];
                    visual_dst[l] = visual_dst[r];
                    visual_dst[r] = tmp;
                    l++;
                    r--;
                }
                i = run_end;
            } else {
                i++;
            }
        }
    } else {
        /* Base LTR paragraph containing embedded Arabic words:
         * Reverse only contiguous RTL Arabic runs while keeping LTR text untouched. */
        size_t i = 0;
        while (i < shaped_len) {
            WiiBidiClass c = cls[i];
            if (c == BIDI_CLS_RTL) {
                size_t run_start = i;
                size_t run_end = i + 1;
                while (run_end < shaped_len) {
                    WiiBidiClass nc = cls[run_end];
                    if (nc == BIDI_CLS_RTL || nc == BIDI_CLS_MARK) {
                        run_end++;
                        continue;
                    }
                    if (shaped[run_end] == ' ' && run_end + 1 < shaped_len && cls[run_end + 1] == BIDI_CLS_RTL) {
                        run_end++;
                        continue;
                    }
                    break;
                }
                reverse_rtl_keeping_marks(visual_dst, run_start, run_end);
                i = run_end;
            } else {
                i++;
            }
        }
    }

    if (out_info) {
        out_info->direction = base_dir;
        out_info->contains_arabic = true;
        out_info->codepoint_count = shaped_len;
    }
    return shaped_len;
}

size_t wii_arabic_process_line_utf8(
    const char *logical_utf8,
    char *visual_utf8,
    size_t dst_cap,
    WiiBidiLineInfo *out_info
) {
    if (!logical_utf8 || !visual_utf8 || dst_cap == 0) return 0;

    if (!wii_has_arabic_utf8(logical_utf8)) {
        size_t i = 0;
        while (logical_utf8[i] != '\0' && i + 1 < dst_cap) {
            visual_utf8[i] = logical_utf8[i];
            i++;
        }
        visual_utf8[i] = '\0';
        if (out_info) {
            out_info->direction = WII_DIR_LTR;
            out_info->contains_arabic = false;
            out_info->codepoint_count = i;
        }
        return i;
    }

    uint32_t logical[1024];
    uint32_t visual[1024];
    size_t n = wii_utf8_to_utf32(logical_utf8, logical, 1024);
    size_t m = wii_arabic_process_line_utf32(logical, n, visual, 1024, out_info);
    return wii_utf32_to_utf8(visual, m, visual_utf8, dst_cap);
}
