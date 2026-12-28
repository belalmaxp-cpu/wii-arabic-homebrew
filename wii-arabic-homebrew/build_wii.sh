#!/usr/bin/env bash
set -euo pipefail

if [ -z "${DEVKITPPC:-}" ]; then
  if [ -d "/opt/devkitpro/devkitPPC" ]; then
    export DEVKITPRO="/opt/devkitpro"
    export DEVKITPPC="/opt/devkitpro/devkitPPC"
  else
    echo "DEVKITPPC not found. Install devkitPro and run:"
    echo "  dkp-pacman -S devkitPPC libogc ppc-freetype ppc-zlib"
    exit 1
  fi
fi

make clean
make

mkdir -p sd_ready/apps/wii_arabic_kit/fonts
cp wii_arabic_kit.dol sd_ready/apps/wii_arabic_kit/boot.dol
cp meta.xml sd_ready/apps/wii_arabic_kit/meta.xml
[ -f icon.png ] && cp icon.png sd_ready/apps/wii_arabic_kit/icon.png
[ -f sample_sd/arabic_test.txt ] && cp sample_sd/arabic_test.txt sd_ready/arabic_test.txt
cat << 'EOF' > sd_ready/apps/wii_arabic_kit/fonts/PLACE_FONTS_HERE.txt
Copy these two open-licensed TTF fonts here:
1. NotoNaskhArabic-Regular.ttf
2. DejaVuSans.ttf
EOF

echo ""
echo "DONE! Copy sd_ready/apps/wii_arabic_kit into your Wii SD card's apps/ folder."
