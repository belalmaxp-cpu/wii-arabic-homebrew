# Wii Arabic Kit (`libwiiarabic`)

Complete, compilable Nintendo Wii Homebrew application and reusable C99 Arabic text-rendering library built for **devkitPPC**, **libogc**, and the **Homebrew Channel**.

## What This Project Solves

The Nintendo Wii's built-in font system (**BRFNT** / `wbf1.brfna` / `wbf2.brfna`) has **no Complex Text Layout (CTL) engine**, **no contextual shaping**, and **no Unicode Bidirectional (BiDi) algorithm**. Raw Arabic strings render as disconnected, isolated, backwards characters.

`libwiiarabic` provides:
1. **Zero-heap C99 Arabic Shaper** (`source/arabic_shaper.c`): Shapes all Arabic letters (`U+0621..U+064A`), Tatweel, and common extended letters into Unicode Presentation Forms-B/A, collapses mandatory Lam-Alef ligatures (`لا لأ لإ لآ`), and preserves Tashkeel diacritics transparently.
2. **Strict Arabic-Only BiDi Engine** (`source/arabic_bidi.c`): Any line without Arabic characters bypasses shaping and BiDi completely—keeping English, French, Spanish, Japanese, numbers, and alignment **100% untouched**.
3. **Dual-Font FreeType2 Script Router** (`source/arabic_font.c`): Routes Arabic codepoints to your Arabic TTF (`NotoNaskhArabic-Regular.ttf` / `Amiri-Regular.ttf`) while keeping all Latin/English/numeric glyphs on your app's original font (`DejaVuSans.ttf`). Uses a fixed 256-slot 32-byte-aligned GX `I8` tiled glyph cache for Wii MEM1/MEM2 budgets.
4. **Safe Read-Only BRFNT Inspector** (`source/brfnt_inspect.c`): Parses `RFNT` font headers from SD safely read-only and provides a static pre-shaping helper (`wii_brfnt_preshape_utf8`) for legacy bitmap font engines. **Never writes to Wii NAND.**

## Prerequisites

Install **devkitPro** and the Wii toolchain via `dkp-pacman`:

```bash
dkp-pacman -S devkitPPC libogc ppc-freetype ppc-zlib
```

*(Optional: to enable compile-time HarfBuzz/FriBidi integration, also install `ppc-harfbuzz ppc-fribidi` and build with `make USE_SYSTEM_HARFBUZZ=1`.)*

## Building

### 1. Run Host C99 Unit Tests (works without devkitPPC)
```bash
make host-test
```

### 2. Compile for Nintendo Wii (`boot.dol`)
```bash
make
```
Produces `wii_arabic_kit.elf` and `wii_arabic_kit.dol`.

## SD Card / Homebrew Channel Installation

Copy the following layout onto your FAT32 SD card:

```text
sd:/
├── arabic_test.txt                            (optional UTF-8 custom Arabic test file)
└── apps/
    └── wii_arabic_kit/
        ├── boot.dol                           (renamed from wii_arabic_kit.dol)
        ├── meta.xml
        └── fonts/
            ├── DejaVuSans.ttf                 (original Latin font — freely licensed)
            └── NotoNaskhArabic-Regular.ttf    (Arabic font — SIL Open Font License)
```

Alternatively, run:
```bash
make install-sd SD_PATH=/path/to/sd
```

## Controls (Wiimote)

- **D-Pad Left / Right**: Switch diagnostic screens (Shaper + RTL, Mixed BiDi, SD Reader, BRFNT Inspector)
- **D-Pad Up / Down**: Cycle sample Arabic/English/mixed phrases
- **A Button**: Toggle right-alignment on RTL lines
- **HOME Button**: Exit cleanly back to the Homebrew Channel

## Hardware & System Menu Limitations

- **Homebrew Applications (Full Support)**: Integrate `arabic_shaper.c` + `arabic_bidi.c` + `arabic_font.c` into any `devkitPPC` homebrew app (`FreeTypeGX`, `GRRLIB`, `libwiigui`, `SDL_ttf`, or raw `GX`).
- **Nintendo Wii System Menu (Restricted)**: Official System Menu (`wbf1.brfna` / `wbf2.brfna`) runs statically compiled PowerPC code with fixed LTR layout boxes, tight memory buffers, and static BRFNT bitmap sheets. It cannot run runtime Arabic shaping or BiDi without replacing/patching core System Menu binaries, which carries NAND brick risk if done without **BootMii (boot2/IOS)** and **Priiloader**. This kit intentionally **never modifies Wii NAND**.
