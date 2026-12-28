/*
 * main.c — Wii Arabic Kit Homebrew Channel Application
 *
 * Interactive Nintendo Wii diagnostic & verification app for libwiiarabic:
 * - Screen 0: Side-by-side Naive vs Shaped+RTL rendering test
 * - Screen 1: Mixed Arabic + English + Numbers BiDi isolation test
 * - Screen 2: SD Card UTF-8 file tester (sd:/arabic_test.txt)
 * - Screen 3: Safe Read-Only BRFNT / Font Asset Inspector
 *
 * Controls (Wiimote):
 * - LEFT / RIGHT : Switch diagnostic screen
 * - UP / DOWN    : Cycle Arabic test phrases
 * - A            : Toggle right-alignment on RTL lines
 * - HOME         : Clean exit to Homebrew Channel
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __wii__
#include <gccore.h>
#include <wiiuse/wpad.h>
#include <fat.h>
#endif

#include "arabic_shaper.h"
#include "arabic_bidi.h"
#include "arabic_font.h"
#include "brfnt_inspect.h"
#include "gx_display.h"

#define LATIN_FONT_PATH  "sd:/apps/wii_arabic_kit/fonts/DejaVuSans.ttf"
#define ARABIC_FONT_PATH "sd:/apps/wii_arabic_kit/fonts/NotoNaskhArabic-Regular.ttf"
#define TEST_TEXT_PATH   "sd:/arabic_test.txt"
#define BRFNT_TEST_PATH  "sd:/apps/wii_arabic_kit/fonts/wbf1.brfna"

static const char *kTestPhrases[] = {
    "مرحبا بك في جهاز نينتندو وي",
    "السَّلَامُ عَلَيْكُمْ وَرَحْمَةُ اللَّهِ",
    "تشغيل تطبيقات Homebrew Channel على إصدار v4.3 (IOS80)",
    "لا توجد أخطاء لأن الأحرف العربية متصلة بالكامل",
    "الذاكرة المتاحة: 24 MB MEM1 و 64 MB MEM2",
    "English text remains strictly Left-to-Right with its original font."
};
static const int kPhraseCount = (int)(sizeof(kTestPhrases) / sizeof(kTestPhrases[0]));

static void draw_raw_naive_line(
    WiiArabicFont *font,
    const char *utf8,
    int x,
    int right_edge_x,
    int baseline_y,
    uint32_t color
) {
    /* Intentionally bypasses shaping and BiDi to demonstrate standard Wii output */
    wii_arabic_font_draw_line(font, utf8, x, right_edge_x, baseline_y, color, false);
}

static size_t read_sd_file(const char *path, uint8_t *buf, size_t cap) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return 0;
    size_t n = fread(buf, 1, cap - 1, fp);
    buf[n] = '\0';
    fclose(fp);
    return n;
}

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

#ifdef __wii__
    wii_gx_init();
    WPAD_Init();
    bool fat_ok = fatInitDefault();
#else
    bool fat_ok = false;
#endif

    WiiArabicFont *title_font = wii_arabic_font_init(LATIN_FONT_PATH, ARABIC_FONT_PATH, 26);
    WiiArabicFont *body_font  = wii_arabic_font_init(LATIN_FONT_PATH, ARABIC_FONT_PATH, 20);

    char sd_text_buf[512];
    size_t sd_text_len = 0;
    if (fat_ok) {
        sd_text_len = read_sd_file(TEST_TEXT_PATH, (uint8_t *)sd_text_buf, sizeof(sd_text_buf));
    }

    WiiBrfntInfo brfnt_info;
    bool brfnt_loaded = false;
    if (fat_ok) {
        static uint8_t brfnt_buf[128 * 1024];
        size_t n = read_sd_file(BRFNT_TEST_PATH, brfnt_buf, sizeof(brfnt_buf));
        if (n >= 16) {
            brfnt_loaded = wii_brfnt_inspect_buffer(brfnt_buf, n, &brfnt_info);
        }
    }

    int screen = 0;
    int phrase_idx = 0;
    bool right_align_rtl = true;
    bool running = true;

    while (running) {
#ifdef __wii__
        WPAD_ScanPads();
        u32 pressed = WPAD_ButtonsDown(0);
        if (pressed & WPAD_BUTTON_HOME) running = false;
        if (pressed & WPAD_BUTTON_LEFT) screen = (screen + 3) % 4;
        if (pressed & WPAD_BUTTON_RIGHT) screen = (screen + 1) % 4;
        if (pressed & WPAD_BUTTON_UP) phrase_idx = (phrase_idx + kPhraseCount - 1) % kPhraseCount;
        if (pressed & WPAD_BUTTON_DOWN) phrase_idx = (phrase_idx + 1) % kPhraseCount;
        if (pressed & WPAD_BUTTON_A) right_align_rtl = !right_align_rtl;
#else
        running = false;
#endif

        wii_gx_begin_frame(0x0B1120FF);

        /* Header Bar */
        wii_gx_draw_rect(0, 0, 640, 56, 0x0F172AFF);
        wii_gx_draw_rect(0, 55, 640, 1, 0x1E293BFF);
        wii_arabic_font_draw_line(title_font, "Wii Arabic Kit", 32, 608, 36, 0xF8FAFCFF, false);

        const char *tab_titles[4] = {
            "1/4 Shaper + RTL",
            "2/4 Mixed BiDi",
            "3/4 SD Test File",
            "4/4 BRFNT Inspector"
        };
        wii_arabic_font_draw_line(body_font, tab_titles[screen], 400, 608, 35, 0x38BDF8FF, false);

        /* Content Area (Safe Area for 480i/480p overscan: 36..604, 72..416) */
        if (screen == 0) {
            const char *phrase = kTestPhrases[phrase_idx];

            /* Panel 1: Shaped + BiDi RTL Output */
            wii_gx_draw_rect(36, 84, 568, 124, 0x111827FF);
            wii_arabic_font_draw_line(body_font, "libwiiarabic (Shaped RTL):", 52, 588, 114, 0x34D399FF, false);
            wii_arabic_font_draw_line(title_font, phrase, 52, 588, 168, 0xF8FAFCFF, right_align_rtl);

            /* Panel 2: Reference English-Only Line (Guaranteed Untouched) */
            wii_gx_draw_rect(36, 226, 568, 110, 0x111827FF);
            wii_arabic_font_draw_line(body_font, "English Isolation Check (Untouched LTR):", 52, 588, 256, 0x94A3B8FF, false);
            wii_arabic_font_draw_line(body_font, kTestPhrases[5], 52, 588, 300, 0xE2E8F0FF, false);

            /* Raw font status note if Arabic TTF missing */
            if (!wii_arabic_font_has_arabic_face(title_font)) {
                wii_arabic_font_draw_line(body_font, "Copy NotoNaskhArabic-Regular.ttf to SD fonts/", 52, 588, 376, 0xFBBF24FF, false);
            } else {
                wii_arabic_font_draw_line(body_font, "Dual-font routing active (Latin + Arabic TTF)", 52, 588, 376, 0x64748BFF, false);
            }
        } else if (screen == 1) {
            wii_gx_draw_rect(36, 84, 568, 270, 0x111827FF);
            wii_arabic_font_draw_line(body_font, "Mixed Arabic + English + Numbers BiDi Test", 52, 588, 114, 0x38BDF8FF, false);
            wii_arabic_font_draw_line(body_font, kTestPhrases[2], 52, 588, 174, 0xF8FAFCFF, true);
            wii_arabic_font_draw_line(body_font, kTestPhrases[3], 52, 588, 228, 0xF8FAFCFF, true);
            wii_arabic_font_draw_line(body_font, kTestPhrases[4], 52, 588, 282, 0xF8FAFCFF, true);
            draw_raw_naive_line(body_font, "Press LEFT/RIGHT to change screen", 52, 588, 330, 0x94A3B8FF);
        } else if (screen == 2) {
            wii_gx_draw_rect(36, 84, 568, 270, 0x111827FF);
            wii_arabic_font_draw_line(body_font, "SD Card UTF-8 Reader: sd:/arabic_test.txt", 52, 588, 114, 0x38BDF8FF, false);
            if (sd_text_len > 0) {
                wii_arabic_font_draw_line(title_font, sd_text_buf, 52, 588, 198, 0xF8FAFCFF, right_align_rtl);
            } else {
                wii_arabic_font_draw_line(body_font, "File not found. Create UTF-8 sd:/arabic_test.txt", 52, 588, 198, 0x94A3B8FF, false);
            }
        } else {
            wii_gx_draw_rect(36, 84, 568, 270, 0x111827FF);
            wii_arabic_font_draw_line(body_font, "Read-Only BRFNT Header Inspector (NAND Safe)", 52, 588, 114, 0x38BDF8FF, false);
            if (brfnt_loaded) {
                char info_line[128];
                snprintf(info_line, sizeof(info_line),
                         "RFNT v%u | Blocks: %u | Arabic U+06xx: %s | Forms-B: %s",
                         brfnt_info.version,
                         brfnt_info.block_count,
                         brfnt_info.has_arabic_base ? "YES" : "NO",
                         brfnt_info.has_pres_forms_b ? "YES" : "NO");
                wii_arabic_font_draw_line(body_font, info_line, 52, 588, 186, 0xE2E8F0FF, false);
            } else {
                wii_arabic_font_draw_line(body_font, "Optional: copy wbf1.brfna into fonts/ to inspect", 52, 588, 186, 0x94A3B8FF, false);
                wii_arabic_font_draw_line(body_font, "Never flashes or modifies Wii NAND System Menu.", 52, 588, 224, 0x34D399FF, false);
            }
        }

        /* Footer Controls Hint */
        wii_gx_draw_rect(0, 424, 640, 56, 0x0F172AFF);
        wii_arabic_font_draw_line(body_font, "D-Pad L/R: Screen   U/D: Phrase   A: Align   HOME: Exit", 36, 604, 458, 0x94A3B8FF, false);

        wii_gx_end_frame();
    }

    wii_arabic_font_destroy(body_font);
    wii_arabic_font_destroy(title_font);
    wii_gx_shutdown();
    return 0;
}
