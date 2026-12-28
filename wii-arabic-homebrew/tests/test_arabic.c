/*
 * test_arabic.c — Host C99 Unit Test Suite for libwiiarabic
 * Compile & run: make host-test
 */

#include <stdio.h>
#include <string.h>
#include <assert.h>
#include "arabic_shaper.h"
#include "arabic_bidi.h"
#include "brfnt_inspect.h"

static int tests_passed = 0;

static void check(int cond, const char *name) {
    if (!cond) {
        fprintf(stderr, "FAIL: %s\n", name);
        assert(cond);
    }
    printf("PASS: %s\n", name);
    tests_passed++;
}

static void test_english_untouched(void) {
    const char *eng = "Wii Homebrew Channel v4.3 (IOS80) - 64 MB MEM2";
    char out[256];
    WiiBidiLineInfo info;

    check(!wii_has_arabic_utf8(eng), "English detected as non-Arabic");
    size_t n = wii_arabic_process_line_utf8(eng, out, sizeof(out), &info);
    check(n == strlen(eng), "English length unchanged");
    check(strcmp(eng, out) == 0, "English bytes identical (verbatim pass-through)");
    check(info.direction == WII_DIR_LTR && !info.contains_arabic, "English stays LTR");
}

static void test_contextual_shaping_marhaba(void) {
    /* مرحبا = م (0645) ر (0631) ح (062D) ب (0628) ا (0627) */
    uint32_t raw[] = { 0x0645, 0x0631, 0x062D, 0x0628, 0x0627 };
    uint32_t shaped[16];
    WiiArabicForm forms[16];
    size_t n = wii_arabic_shape_utf32(raw, 5, shaped, 16, forms);

    check(n == 5, "مرحبا keeps 5 glyphs");
    check(shaped[0] == 0xFEE3 && forms[0] == WII_FORM_INITIAL,  "MEEM initial U+FEE3");
    check(shaped[1] == 0xFEAE && forms[1] == WII_FORM_FINAL,    "REH final U+FEAE (right-joining only)");
    check(shaped[2] == 0xFEA3 && forms[2] == WII_FORM_INITIAL,  "HAH initial U+FEA3 (after right-joining REH)");
    check(shaped[3] == 0xFE92 && forms[3] == WII_FORM_MEDIAL,   "BEH medial U+FE92");
    check(shaped[4] == 0xFE8E && forms[4] == WII_FORM_FINAL,    "ALEF final U+FE8E");
}

static void test_lam_alef_ligatures(void) {
    /* Isolated: لا */
    uint32_t iso[] = { 0x0644, 0x0627 };
    uint32_t out[16];
    WiiArabicForm forms[16];
    size_t n1 = wii_arabic_shape_utf32(iso, 2, out, 16, forms);
    check(n1 == 1 && out[0] == 0xFEFB && forms[0] == WII_FORM_LIGATURE_ISO, "Isolated Lam-Alef U+FEFB");

    /* Connected final: بلا (ب connects to Lam-Alef) */
    uint32_t fin[] = { 0x0628, 0x0644, 0x0627 };
    size_t n2 = wii_arabic_shape_utf32(fin, 3, out, 16, forms);
    check(n2 == 2 && out[0] == 0xFE91 && out[1] == 0xFEFC && forms[1] == WII_FORM_LIGATURE_FIN,
          "Final Lam-Alef U+FEFC after BEH");

    /* With Hamza above: لأ */
    uint32_t hamza[] = { 0x0644, 0x0623 };
    size_t n3 = wii_arabic_shape_utf32(hamza, 2, out, 16, forms);
    check(n3 == 1 && out[0] == 0xFEF7, "Isolated Lam-Alef Hamza Above U+FEF7");
}

static void test_tashkeel_transparent(void) {
    /* كَتَبَ = ك + Fatha + ت + Fatha + ب + Fatha */
    uint32_t raw[] = { 0x0643, 0x064E, 0x062A, 0x064E, 0x0628, 0x064E };
    uint32_t out[16];
    size_t n = wii_arabic_shape_utf32(raw, 6, out, 16, NULL);
    check(n == 6, "Tashkeel marks preserved");
    check(out[0] == 0xFEDB, "KAF initial despite following Fatha");
    check(out[1] == 0x064E, "Fatha preserved after KAF");
    check(out[2] == 0xFE98, "TEH medial despite surrounding Fathas");
    check(out[4] == 0xFE90, "BEH final despite preceding Fatha");
}

static void test_bidi_mixed_line_and_brackets(void) {
    /* Logical: "جهاز Wii (v4.3)" */
    uint32_t raw[] = {
        0x062C, 0x0647, 0x0627, 0x0632, ' ',
        'W', 'i', 'i', ' ',
        '(', 'v', '4', '.', '3', ')'
    };
    uint32_t visual[32];
    WiiBidiLineInfo info;
    size_t n = wii_arabic_process_line_utf32(raw, sizeof(raw)/sizeof(raw[0]), visual, 32, &info);
    check(info.direction == WII_DIR_RTL && info.contains_arabic, "Mixed line resolves RTL base direction");
    check(n == sizeof(raw)/sizeof(raw[0]), "Mixed line keeps length");

    /* Visually in LTR order, Arabic word "جهاز" sits on the RIGHT end */
    check(visual[n - 1] == 0xFE9F, "Rightmost visual glyph is initial JEEM U+FE9F");
    check(visual[n - 4] == 0xFEAF, "Leftmost glyph of جهاز is isolated ZAIN U+FEAF");

    /* Find "Wii" and ensure it remains strictly left-to-right */
    int found_wii = 0;
    for (size_t i = 0; i + 2 < n; ++i) {
        if (visual[i] == 'W' && visual[i+1] == 'i' && visual[i+2] == 'i') found_wii = 1;
    }
    check(found_wii, "Embedded English 'Wii' stays strictly LTR");

    /* Find "v4.3" and ensure it remains strictly left-to-right */
    int found_ver = 0;
    for (size_t i = 0; i + 3 < n; ++i) {
        if (visual[i] == 'v' && visual[i+1] == '4' && visual[i+2] == '.' && visual[i+3] == '3') {
            found_ver = 1;
        }
    }
    check(found_ver, "Embedded version 'v4.3' stays strictly LTR");
}

static void test_brfnt_inspector_readonly(void) {
    /* Minimal synthetic RFNT big-endian header + CMAP covering Arabic U+0621..U+064A */
    uint8_t buf[64];
    memset(buf, 0, sizeof(buf));
    buf[0] = 'R'; buf[1] = 'F'; buf[2] = 'N'; buf[3] = 'T';
    buf[4] = 0xFE; buf[5] = 0xFF; /* Big-endian BOM */
    buf[6] = 0x01; buf[7] = 0x04; /* Version */
    buf[11] = 64;                 /* File size */
    buf[13] = 16;                 /* Header size */
    buf[15] = 1;                  /* 1 block */

    /* CMAP block at offset 16 */
    buf[16] = 'C'; buf[17] = 'M'; buf[18] = 'A'; buf[19] = 'P';
    buf[23] = 20;                 /* Block size */
    buf[24] = 0x06; buf[25] = 0x21; /* code_begin = U+0621 */
    buf[26] = 0x06; buf[27] = 0x4A; /* code_end   = U+064A */

    WiiBrfntInfo info;
    check(wii_brfnt_inspect_buffer(buf, sizeof(buf), &info), "Parses valid RFNT header");
    check(info.big_endian && info.has_arabic_base && !info.has_pres_forms_b,
          "Detects base Arabic CMAP and missing Presentation Forms-B");
}

int main(void) {
    printf("=== libwiiarabic C99 Unit Tests ===\n");
    test_english_untouched();
    test_contextual_shaping_marhaba();
    test_lam_alef_ligatures();
    test_tashkeel_transparent();
    test_bidi_mixed_line_and_brackets();
    test_brfnt_inspector_readonly();
    printf("=== All %d checks passed! ===\n", tests_passed);
    return 0;
}
