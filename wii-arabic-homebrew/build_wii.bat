@echo off
setlocal

if "%DEVKITPPC%"=="" (
  if exist "C:\devkitPro\devkitPPC" (
    set "DEVKITPRO=C:\devkitPro"
    set "DEVKITPPC=C:\devkitPro\devkitPPC"
    set "PATH=C:\devkitPro\msys2\usr\bin;C:\devkitPro\devkitPPC\bin;%PATH%"
  ) else (
    echo DEVKITPPC not found. Install devkitPro for Windows and run:
    echo   dkp-pacman -S devkitPPC libogc ppc-freetype ppc-zlib
    pause
    exit /b 1
  )
)

make clean && make
if errorlevel 1 (
  echo Build failed. Make sure devkitPPC, libogc, ppc-freetype, and ppc-zlib are installed.
  pause
  exit /b 1
)

if not exist "sd_ready\apps\wii_arabic_kit\fonts" mkdir "sd_ready\apps\wii_arabic_kit\fonts"
copy /Y "wii_arabic_kit.dol" "sd_ready\apps\wii_arabic_kit\boot.dol" >nul
copy /Y "meta.xml" "sd_ready\apps\wii_arabic_kit\meta.xml" >nul
if exist "icon.png" copy /Y "icon.png" "sd_ready\apps\wii_arabic_kit\icon.png" >nul
if exist "sample_sd\arabic_test.txt" copy /Y "sample_sd\arabic_test.txt" "sd_ready\arabic_test.txt" >nul

echo Copy NotoNaskhArabic-Regular.ttf and DejaVuSans.ttf into this folder.> "sd_ready\apps\wii_arabic_kit\fonts\PLACE_FONTS_HERE.txt"

echo.
echo DONE! Copy sd_ready\apps\wii_arabic_kit to your Wii SD card's apps\ folder.
pause
