/*
 * arabic_font.c — Dual-Font FreeType2 Script Router & GX I8 Texture Cache
 * Part of libwiiarabic
 *
 * Designed for Nintendo Wii PowerPC Broadway (729 MHz, 24 MB MEM1 / 64 MB MEM2).
 * Uses a fixed 256-slot glyph cache with 32-byte alignment required by GX textures.
 */

#include "arabic_font.h"
#include "arabic_shaper.h"
#include "arabic_bidi.h"
#include <stdlib.h>
#include <string.h>

#if defined(__wii__) || defined(WII_USE_FREETYPE)
#include <ft2build.h>
#include FT_FREETYPE_H
#endif

#ifdef __wii__
#include <gccore.h>
#include <malloc.h>
#include "gx_display.h"
#endif

#define WII_GLYPH_CACHE_SLOTS 256

typedef struct {
    bool valid;
    bool is_arabic_face;
    uint32_t codepoint;
    uint64_t last_used;
    int width;
    int height;
    int bearing_x;
    int bearing_y;
    int advance_x;
    int tex_w;
    int tex_h;
    uint8_t *tex_buf; /* 32-byte aligned GX I8 buffer */
} CachedGlyph;

struct WiiArabicFont {
    int pixel_size;
    bool has_latin;
    bool has_arabic;
    uint64_t tick;
    CachedGlyph cache[WII_GLYPH_CACHE_SLOTS];
#if defined(__wii__) || defined(WII_USE_FREETYPE)
    FT_Library ft_lib;
    FT_Face latin_face;
    FT_Face arabic_face;
#endif
};

static int align_up_8(int v) {
    return (v + 7) & ~7;
}

static void free_cached_glyph(CachedGlyph *g) {
    if (g->tex_buf) {
        free(g->tex_buf);
        g->tex_buf = NULL;
    }
    g->valid = false;
}

WiiArabicFont *wii_arabic_font_init(
    const char *latin_ttf_path,
    const char *arabic_ttf_path,
    int pixel_size
) {
    WiiArabicFont *font = (WiiArabicFont *)calloc(1, sizeof(WiiArabicFont));
    if (!font) return NULL;
    font->pixel_size = (pixel_size > 8 && pixel_size <= 72) ? pixel_size : 22;

#if defined(__wii__) || defined(WII_USE_FREETYPE)
    if (FT_Init_FreeType(&font->ft_lib) != 0) {
        free(font);
        return NULL;
    }

    if (latin_ttf_path && FT_New_Face(font->ft_lib, latin_ttf_path, 0, &font->latin_face) == 0) {
        FT_Set_Pixel_Sizes(font->latin_face, 0, font->pixel_size);
        font->has_latin = true;
    }

    if (arabic_ttf_path && FT_New_Face(font->ft_lib, arabic_ttf_path, 0, &font->arabic_face) == 0) {
        FT_Set_Pixel_Sizes(font->arabic_face, 0, font->pixel_size);
        font->has_arabic = true;
    }
#else
    (void)latin_ttf_path;
    (void)arabic_ttf_path;
#endif
    return font;
}

void wii_arabic_font_destroy(WiiArabicFont *font) {
    if (!font) return;
    for (int i = 0; i < WII_GLYPH_CACHE_SLOTS; ++i) {
        free_cached_glyph(&font->cache[i]);
    }
#if defined(__wii__) || defined(WII_USE_FREETYPE)
    if (font->arabic_face) FT_Done_Face(font->arabic_face);
    if (font->latin_face) FT_Done_Face(font->latin_face);
    if (font->ft_lib) FT_Done_FreeType(font->ft_lib);
#endif
    free(font);
}

bool wii_arabic_font_has_arabic_face(const WiiArabicFont *font) {
    return font && font->has_arabic;
}

#if defined(__wii__) || defined(WII_USE_FREETYPE)
static CachedGlyph *get_or_load_glyph(WiiArabicFont *font, uint32_t cp) {
    /* Strict Arabic-only font routing */
    bool want_arabic = wii_is_arabic_script(cp) && font->has_arabic;
    if (!want_arabic && !font->has_latin && font->has_arabic) {
        want_arabic = true; /* Last-resort fallback if no Latin face was provided */
    }

    font->tick++;
    int lru_idx = 0;
    uint64_t oldest = UINT64_MAX;

    for (int i = 0; i < WII_GLYPH_CACHE_SLOTS; ++i) {
        CachedGlyph *g = &font->cache[i];
        if (g->valid && g->codepoint == cp && g->is_arabic_face == want_arabic) {
            g->last_used = font->tick;
            return g;
        }
        if (!g->valid) {
            lru_idx = i;
            break;
        }
        if (g->last_used < oldest) {
            oldest = g->last_used;
            lru_idx = i;
        }
    }

    CachedGlyph *slot = &font->cache[lru_idx];
    free_cached_glyph(slot);

    FT_Face face = want_arabic ? font->arabic_face : font->latin_face;
    if (!face) return NULL;

    if (FT_Load_Char(face, (FT_ULong)cp, FT_LOAD_RENDER) != 0) {
        return NULL;
    }

    FT_GlyphSlot gs = face->glyph;
    int bw = (int)gs->bitmap.width;
    int bh = (int)gs->bitmap.rows;
    int tex_w = align_up_8(bw > 0 ? bw : 8);
    int tex_h = align_up_8(bh > 0 ? bh : 8);

    /* Pack linear FreeType 8-bit alpha into Wii GX I8 8x4 tile format */
    size_t buf_sz = (size_t)tex_w * (size_t)tex_h;
#ifdef __wii__
    uint8_t *tex = (uint8_t *)memalign(32, buf_sz);
#else
    uint8_t *tex = (uint8_t *)malloc(buf_sz);
#endif
    if (!tex) return NULL;
    memset(tex, 0, buf_sz);

    for (int y = 0; y < bh; ++y) {
        for (int x = 0; x < bw; ++x) {
            uint8_t alpha = gs->bitmap.buffer[y * gs->bitmap.pitch + x];
#ifdef __wii__
            /* GX_TF_I8 uses 8x4 tiles */
            int tile_x = x / 8;
            int tile_y = y / 4;
            int in_x = x % 8;
            int in_y = y % 4;
            int tiles_per_row = tex_w / 8;
            int dst_off = ((tile_y * tiles_per_row + tile_x) * 32) + (in_y * 8 + in_x);
            tex[dst_off] = alpha;
#else
            tex[y * tex_w + x] = alpha;
#endif
        }
    }

#ifdef __wii__
    DCFlushRange(tex, buf_sz);
#endif

    slot->valid = true;
    slot->is_arabic_face = want_arabic;
    slot->codepoint = cp;
    slot->last_used = font->tick;
    slot->width = bw;
    slot->height = bh;
    slot->bearing_x = gs->bitmap_left;
    slot->bearing_y = gs->bitmap_top;
    slot->advance_x = (int)(gs->advance.x >> 6);
    slot->tex_w = tex_w;
    slot->tex_h = tex_h;
    slot->tex_buf = tex;
    return slot;
}
#endif

int wii_arabic_font_measure_width(WiiArabicFont *font, const char *logical_utf8) {
    if (!font || !logical_utf8) return 0;
#if defined(__wii__) || defined(WII_USE_FREETYPE)
    uint32_t logical[1024];
    uint32_t visual[1024];
    size_t n = wii_utf8_to_utf32(logical_utf8, logical, 1024);
    WiiBidiLineInfo info;
    size_t m = wii_arabic_process_line_utf32(logical, n, visual, 1024, &info);
    int width = 0;
    for (size_t i = 0; i < m; ++i) {
        CachedGlyph *g = get_or_load_glyph(font, visual[i]);
        if (g) width += g->advance_x;
    }
    return width;
#else
    (void)logical_utf8;
    return 0;
#endif
}

void wii_arabic_font_draw_line(
    WiiArabicFont *font,
    const char *logical_utf8,
    int x,
    int right_edge_x,
    int baseline_y,
    uint32_t rgba_color,
    bool right_align_rtl
) {
    if (!font || !logical_utf8) return;
#if defined(__wii__) && defined(GX_TRUE)
    uint32_t logical[1024];
    uint32_t visual[1024];
    size_t n = wii_utf8_to_utf32(logical_utf8, logical, 1024);
    WiiBidiLineInfo info;
    size_t m = wii_arabic_process_line_utf32(logical, n, visual, 1024, &info);

    int pen_x = x;
    if (info.direction == WII_DIR_RTL && right_align_rtl) {
        int line_w = 0;
        for (size_t i = 0; i < m; ++i) {
            CachedGlyph *g = get_or_load_glyph(font, visual[i]);
            if (g) line_w += g->advance_x;
        }
        pen_x = right_edge_x - line_w;
    }

    for (size_t i = 0; i < m; ++i) {
        CachedGlyph *g = get_or_load_glyph(font, visual[i]);
        if (!g) continue;
        if (g->width > 0 && g->height > 0 && g->tex_buf) {
            int gx_x = pen_x + g->bearing_x;
            int gx_y = baseline_y - g->bearing_y;
            wii_gx_draw_i8_glyph(
                g->tex_buf,
                g->tex_w,
                g->tex_h,
                gx_x,
                gx_y,
                g->width,
                g->height,
                rgba_color
            );
        }
        pen_x += g->advance_x;
    }
#else
    (void)x;
    (void)right_edge_x;
    (void)baseline_y;
    (void)rgba_color;
    (void)right_align_rtl;
#endif
}
