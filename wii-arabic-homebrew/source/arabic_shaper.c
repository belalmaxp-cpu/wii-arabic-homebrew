/*
 * arabic_shaper.c — Zero-dependency C99 Arabic Contextual Shaper for Nintendo Wii
 * Part of libwiiarabic
 */

#include "arabic_shaper.h"

/* Complete Presentation Forms-B table (U+0621..U+064A + Tatweel + common extended) */
static const WiiArabicGlyphEntry kArabicGlyphs[] = {
    /* Base     Iso     Fin     Ini     Med     JoinType */
    { 0x0621, 0xFE80, 0x0000, 0x0000, 0x0000, WII_JOIN_NONE  }, /* HAMZA */
    { 0x0622, 0xFE81, 0xFE82, 0x0000, 0x0000, WII_JOIN_RIGHT }, /* ALEF WITH MADDA ABOVE */
    { 0x0623, 0xFE83, 0xFE84, 0x0000, 0x0000, WII_JOIN_RIGHT }, /* ALEF WITH HAMZA ABOVE */
    { 0x0624, 0xFE85, 0xFE86, 0x0000, 0x0000, WII_JOIN_RIGHT }, /* WAW WITH HAMZA ABOVE */
    { 0x0625, 0xFE87, 0xFE88, 0x0000, 0x0000, WII_JOIN_RIGHT }, /* ALEF WITH HAMZA BELOW */
    { 0x0626, 0xFE89, 0xFE8A, 0xFE8B, 0xFE8C, WII_JOIN_DUAL  }, /* YEH WITH HAMZA ABOVE */
    { 0x0627, 0xFE8D, 0xFE8E, 0x0000, 0x0000, WII_JOIN_RIGHT }, /* ALEF */
    { 0x0628, 0xFE8F, 0xFE90, 0xFE91, 0xFE92, WII_JOIN_DUAL  }, /* BEH */
    { 0x0629, 0xFE93, 0xFE94, 0x0000, 0x0000, WII_JOIN_RIGHT }, /* TEH MARBUTA */
    { 0x062A, 0xFE95, 0xFE96, 0xFE97, 0xFE98, WII_JOIN_DUAL  }, /* TEH */
    { 0x062B, 0xFE99, 0xFE9A, 0xFE9B, 0xFE9C, WII_JOIN_DUAL  }, /* THEH */
    { 0x062C, 0xFE9D, 0xFE9E, 0xFE9F, 0xFEA0, WII_JOIN_DUAL  }, /* JEEM */
    { 0x062D, 0xFEA1, 0xFEA2, 0xFEA3, 0xFEA4, WII_JOIN_DUAL  }, /* HAH */
    { 0x062E, 0xFEA5, 0xFEA6, 0xFEA7, 0xFEA8, WII_JOIN_DUAL  }, /* KHAH */
    { 0x062F, 0xFEA9, 0xFEAA, 0x0000, 0x0000, WII_JOIN_RIGHT }, /* DAL */
    { 0x0630, 0xFEAB, 0xFEAC, 0x0000, 0x0000, WII_JOIN_RIGHT }, /* THAL */
    { 0x0631, 0xFEAD, 0xFEAE, 0x0000, 0x0000, WII_JOIN_RIGHT }, /* REH */
    { 0x0632, 0xFEAF, 0xFEB0, 0x0000, 0x0000, WII_JOIN_RIGHT }, /* ZAIN */
    { 0x0633, 0xFEB1, 0xFEB2, 0xFEB3, 0xFEB4, WII_JOIN_DUAL  }, /* SEEN */
    { 0x0634, 0xFEB5, 0xFEB6, 0xFEB7, 0xFEB8, WII_JOIN_DUAL  }, /* SHEEN */
    { 0x0635, 0xFEB9, 0xFEBA, 0xFEBB, 0xFEBC, WII_JOIN_DUAL  }, /* SAD */
    { 0x0636, 0xFEBD, 0xFEBE, 0xFEBF, 0xFEC0, WII_JOIN_DUAL  }, /* DAD */
    { 0x0637, 0xFEC1, 0xFEC2, 0xFEC3, 0xFEC4, WII_JOIN_DUAL  }, /* TAH */
    { 0x0638, 0xFEC5, 0xFEC6, 0xFEC7, 0xFEC8, WII_JOIN_DUAL  }, /* ZAH */
    { 0x0639, 0xFEC9, 0xFECA, 0xFECB, 0xFECC, WII_JOIN_DUAL  }, /* AIN */
    { 0x063A, 0xFECD, 0xFECE, 0xFECF, 0xFED0, WII_JOIN_DUAL  }, /* GHAIN */
    { 0x0640, 0x0640, 0x0640, 0x0640, 0x0640, WII_JOIN_DUAL  }, /* TATWEEL (KASHIDA) */
    { 0x0641, 0xFED1, 0xFED2, 0xFED3, 0xFED4, WII_JOIN_DUAL  }, /* FEH */
    { 0x0642, 0xFED5, 0xFED6, 0xFED7, 0xFED8, WII_JOIN_DUAL  }, /* QAF */
    { 0x0643, 0xFED9, 0xFEDA, 0xFEDB, 0xFEDC, WII_JOIN_DUAL  }, /* KAF */
    { 0x0644, 0xFEDD, 0xFEDE, 0xFEDF, 0xFEE0, WII_JOIN_DUAL  }, /* LAM */
    { 0x0645, 0xFEE1, 0xFEE2, 0xFEE3, 0xFEE4, WII_JOIN_DUAL  }, /* MEEM */
    { 0x0646, 0xFEE5, 0xFEE6, 0xFEE7, 0xFEE8, WII_JOIN_DUAL  }, /* NOON */
    { 0x0647, 0xFEE9, 0xFEEA, 0xFEEB, 0xFEEC, WII_JOIN_DUAL  }, /* HEH */
    { 0x0648, 0xFEED, 0xFEEE, 0x0000, 0x0000, WII_JOIN_RIGHT }, /* WAW */
    { 0x0649, 0xFEEF, 0xFEF0, 0x0000, 0x0000, WII_JOIN_RIGHT }, /* ALEF MAKSURA */
    { 0x064A, 0xFEF1, 0xFEF2, 0xFEF3, 0xFEF4, WII_JOIN_DUAL  }, /* YEH */
    /* Common extended Arabic-script letters (Presentation Forms-A) */
    { 0x067E, 0xFB56, 0xFB57, 0xFB58, 0xFB59, WII_JOIN_DUAL  }, /* PEH */
    { 0x0686, 0xFB7A, 0xFB7B, 0xFB7C, 0xFB7D, WII_JOIN_DUAL  }, /* TCHEH */
    { 0x0698, 0xFB8A, 0xFB8B, 0x0000, 0x0000, WII_JOIN_RIGHT }, /* JEH */
    { 0x06AF, 0xFB92, 0xFB93, 0xFB94, 0xFB95, WII_JOIN_DUAL  }, /* GAF */
};

static const size_t kArabicGlyphCount = sizeof(kArabicGlyphs) / sizeof(kArabicGlyphs[0]);

size_t wii_utf8_decode_one(const char *src, size_t max_len, uint32_t *out_cp) {
    if (!src || max_len == 0 || !out_cp) return 0;
    const uint8_t b0 = (uint8_t)src[0];
    if (b0 < 0x80) {
        *out_cp = b0;
        return 1;
    }
    if ((b0 & 0xE0) == 0xC0 && max_len >= 2) {
        const uint8_t b1 = (uint8_t)src[1];
        if ((b1 & 0xC0) == 0x80) {
            uint32_t cp = ((uint32_t)(b0 & 0x1F) << 6) | (uint32_t)(b1 & 0x3F);
            if (cp >= 0x80) {
                *out_cp = cp;
                return 2;
            }
        }
    } else if ((b0 & 0xF0) == 0xE0 && max_len >= 3) {
        const uint8_t b1 = (uint8_t)src[1];
        const uint8_t b2 = (uint8_t)src[2];
        if ((b1 & 0xC0) == 0x80 && (b2 & 0xC0) == 0x80) {
            uint32_t cp = ((uint32_t)(b0 & 0x0F) << 12) |
                          ((uint32_t)(b1 & 0x3F) << 6) |
                          (uint32_t)(b2 & 0x3F);
            if (cp >= 0x800 && !(cp >= 0xD800 && cp <= 0xDFFF)) {
                *out_cp = cp;
                return 3;
            }
        }
    } else if ((b0 & 0xF8) == 0xF0 && max_len >= 4) {
        const uint8_t b1 = (uint8_t)src[1];
        const uint8_t b2 = (uint8_t)src[2];
        const uint8_t b3 = (uint8_t)src[3];
        if ((b1 & 0xC0) == 0x80 && (b2 & 0xC0) == 0x80 && (b3 & 0xC0) == 0x80) {
            uint32_t cp = ((uint32_t)(b0 & 0x07) << 18) |
                          ((uint32_t)(b1 & 0x3F) << 12) |
                          ((uint32_t)(b2 & 0x3F) << 6) |
                          (uint32_t)(b3 & 0x3F);
            if (cp >= 0x10000 && cp <= 0x10FFFF) {
                *out_cp = cp;
                return 4;
            }
        }
    }
    *out_cp = 0xFFFD;
    return 1;
}

size_t wii_utf8_encode_one(uint32_t cp, char *dst, size_t cap) {
    if (!dst || cap == 0) return 0;
    if (cp < 0x80) {
        dst[0] = (char)cp;
        return 1;
    } else if (cp < 0x800 && cap >= 2) {
        dst[0] = (char)(0xC0 | (cp >> 6));
        dst[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    } else if (cp < 0x10000 && cap >= 3) {
        dst[0] = (char)(0xE0 | (cp >> 12));
        dst[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        dst[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    } else if (cp <= 0x10FFFF && cap >= 4) {
        dst[0] = (char)(0xF0 | (cp >> 18));
        dst[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
        dst[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
        dst[3] = (char)(0x80 | (cp & 0x3F));
        return 4;
    }
    return 0;
}

size_t wii_utf8_to_utf32(const char *src, uint32_t *dst, size_t max_cps) {
    if (!src || !dst || max_cps == 0) return 0;
    size_t src_len = 0;
    while (src[src_len] != '\0') src_len++;
    size_t pos = 0;
    size_t count = 0;
    while (pos < src_len && count < max_cps) {
        uint32_t cp = 0;
        size_t step = wii_utf8_decode_one(src + pos, src_len - pos, &cp);
        if (step == 0) break;
        dst[count++] = cp;
        pos += step;
    }
    return count;
}

size_t wii_utf32_to_utf8(const uint32_t *src, size_t len, char *dst, size_t cap) {
    if (!dst || cap == 0) return 0;
    size_t pos = 0;
    for (size_t i = 0; i < len; ++i) {
        if (pos + 4 >= cap) break;
        size_t n = wii_utf8_encode_one(src[i], dst + pos, cap - pos - 1);
        if (n == 0) break;
        pos += n;
    }
    dst[pos] = '\0';
    return pos;
}

bool wii_is_tashkeel(uint32_t cp) {
    return (cp >= 0x064B && cp <= 0x065F) || cp == 0x0670 ||
           (cp >= 0x06D6 && cp <= 0x06DC) || (cp >= 0x06DF && cp <= 0x06E4);
}

const WiiArabicGlyphEntry *wii_arabic_lookup(uint32_t base_cp) {
    size_t lo = 0;
    size_t hi = kArabicGlyphCount;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (kArabicGlyphs[mid].base == base_cp) {
            return &kArabicGlyphs[mid];
        } else if (kArabicGlyphs[mid].base < base_cp) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return NULL;
}

bool wii_is_arabic_letter(uint32_t cp) {
    return wii_arabic_lookup(cp) != NULL;
}

bool wii_is_arabic_presentation_form(uint32_t cp) {
    return (cp >= 0xFB50 && cp <= 0xFDFF) || (cp >= 0xFE70 && cp <= 0xFEFF);
}

bool wii_is_arabic_script(uint32_t cp) {
    return (cp >= 0x0600 && cp <= 0x06FF) ||
           (cp >= 0x0750 && cp <= 0x077F) ||
           (cp >= 0x08A0 && cp <= 0x08FF) ||
           wii_is_arabic_presentation_form(cp);
}

bool wii_has_arabic_utf32(const uint32_t *cps, size_t len) {
    if (!cps) return false;
    for (size_t i = 0; i < len; ++i) {
        if (wii_is_arabic_letter(cps[i]) || wii_is_arabic_presentation_form(cps[i])) {
            return true;
        }
    }
    return false;
}

bool wii_has_arabic_utf8(const char *utf8) {
    if (!utf8) return false;
    size_t len = 0;
    while (utf8[len] != '\0') len++;
    size_t pos = 0;
    while (pos < len) {
        uint32_t cp = 0;
        size_t step = wii_utf8_decode_one(utf8 + pos, len - pos, &cp);
        if (step == 0) break;
        if (wii_is_arabic_letter(cp) || wii_is_arabic_presentation_form(cp)) {
            return true;
        }
        pos += step;
    }
    return false;
}

WiiArabicJoinType wii_arabic_join_type(uint32_t cp) {
    if (wii_is_tashkeel(cp)) return WII_JOIN_TRANSPARENT;
    const WiiArabicGlyphEntry *entry = wii_arabic_lookup(cp);
    return entry ? entry->join : WII_JOIN_NONE;
}

static bool prev_joins_left(const uint32_t *src, size_t idx) {
    size_t j = idx;
    while (j > 0) {
        j--;
        WiiArabicJoinType t = wii_arabic_join_type(src[j]);
        if (t == WII_JOIN_TRANSPARENT) continue;
        return t == WII_JOIN_DUAL;
    }
    return false;
}

static bool next_joins_right(const uint32_t *src, size_t len, size_t idx) {
    size_t j = idx + 1;
    while (j < len) {
        WiiArabicJoinType t = wii_arabic_join_type(src[j]);
        if (t == WII_JOIN_TRANSPARENT) {
            j++;
            continue;
        }
        return (t == WII_JOIN_DUAL || t == WII_JOIN_RIGHT);
    }
    return false;
}

static uint32_t map_lam_alef_ligature(uint32_t alef, bool prev_connects) {
    switch (alef) {
        case 0x0622: return prev_connects ? 0xFEF6 : 0xFEF5; /* LAM WITH ALEF MADDA */
        case 0x0623: return prev_connects ? 0xFEF8 : 0xFEF7; /* LAM WITH ALEF HAMZA ABOVE */
        case 0x0625: return prev_connects ? 0xFEFA : 0xFEF9; /* LAM WITH ALEF HAMZA BELOW */
        case 0x0627: return prev_connects ? 0xFEFC : 0xFEFB; /* LAM WITH ALEF */
        default:     return 0;
    }
}

size_t wii_arabic_shape_utf32(
    const uint32_t *src,
    size_t src_len,
    uint32_t *dst,
    size_t dst_cap,
    WiiArabicForm *out_forms
) {
    if (!src || !dst || dst_cap == 0) return 0;

    /* Fast path: non-Arabic strings remain strictly untouched. */
    if (!wii_has_arabic_utf32(src, src_len)) {
        size_t n = (src_len < dst_cap) ? src_len : dst_cap;
        for (size_t i = 0; i < n; ++i) {
            dst[i] = src[i];
            if (out_forms) out_forms[i] = WII_FORM_ISOLATED;
        }
        return n;
    }

    size_t out = 0;
    size_t i = 0;
    while (i < src_len && out < dst_cap) {
        uint32_t cp = src[i];

        /* Check mandatory Lam-Alef ligature (skipping transparent Tashkeel between Lam & Alef) */
        if (cp == 0x0644) {
            size_t look = i + 1;
            while (look < src_len && wii_is_tashkeel(src[look])) {
                look++;
            }
            if (look < src_len) {
                bool connect_prev = prev_joins_left(src, i);
                uint32_t lig = map_lam_alef_ligature(src[look], connect_prev);
                if (lig != 0) {
                    dst[out] = lig;
                    if (out_forms) {
                        out_forms[out] = connect_prev ? WII_FORM_LIGATURE_FIN : WII_FORM_LIGATURE_ISO;
                    }
                    out++;
                    /* Preserve any Tashkeel marks between Lam and Alef right after the ligature */
                    for (size_t t = i + 1; t < look && out < dst_cap; ++t) {
                        dst[out] = src[t];
                        if (out_forms) out_forms[out] = WII_FORM_ISOLATED;
                        out++;
                    }
                    i = look + 1;
                    continue;
                }
            }
        }

        const WiiArabicGlyphEntry *entry = wii_arabic_lookup(cp);
        if (!entry) {
            dst[out] = cp;
            if (out_forms) out_forms[out] = WII_FORM_ISOLATED;
            out++;
            i++;
            continue;
        }

        bool connect_prev = prev_joins_left(src, i);
        bool connect_next = next_joins_right(src, src_len, i);

        uint32_t shaped = entry->isolated;
        WiiArabicForm form = WII_FORM_ISOLATED;

        if (entry->join == WII_JOIN_DUAL) {
            if (connect_prev && connect_next && entry->medial) {
                shaped = entry->medial;
                form = WII_FORM_MEDIAL;
            } else if (connect_prev && entry->final) {
                shaped = entry->final;
                form = WII_FORM_FINAL;
            } else if (connect_next && entry->initial) {
                shaped = entry->initial;
                form = WII_FORM_INITIAL;
            }
        } else if (entry->join == WII_JOIN_RIGHT) {
            if (connect_prev && entry->final) {
                shaped = entry->final;
                form = WII_FORM_FINAL;
            }
        }

        dst[out] = shaped;
        if (out_forms) out_forms[out] = form;
        out++;
        i++;
    }

    return out;
}

size_t wii_arabic_shape_utf8(const char *src, char *dst, size_t dst_cap) {
    if (!src || !dst || dst_cap == 0) return 0;
    if (!wii_has_arabic_utf8(src)) {
        size_t i = 0;
        while (src[i] != '\0' && i + 1 < dst_cap) {
            dst[i] = src[i];
            i++;
        }
        dst[i] = '\0';
        return i;
    }

    uint32_t raw[1024];
    uint32_t shaped[1024];
    size_t n = wii_utf8_to_utf32(src, raw, 1024);
    size_t m = wii_arabic_shape_utf32(raw, n, shaped, 1024, NULL);
    return wii_utf32_to_utf8(shaped, m, dst, dst_cap);
}
