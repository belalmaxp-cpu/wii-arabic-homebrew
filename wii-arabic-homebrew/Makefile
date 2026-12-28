#---------------------------------------------------------------------------------
# Makefile — Wii Arabic Kit (devkitPPC / libogc / Homebrew Channel)
#---------------------------------------------------------------------------------
# Build for Nintendo Wii:
#   dkp-pacman -S devkitPPC libogc ppc-freetype ppc-zlib
#   make
#
# Optional HarfBuzz + FriBidi mode:
#   dkp-pacman -S ppc-harfbuzz ppc-fribidi
#   make USE_SYSTEM_HARFBUZZ=1
#
# Run pure C99 host unit tests (no Wii toolchain required):
#   make host-test
#---------------------------------------------------------------------------------

.SUFFIXES:

HOST_CC      ?= gcc
HOST_CFLAGS  := -std=c99 -Wall -Wextra -Werror -O2 -Isource
TARGET       := wii_arabic_kit
BUILD        := build
SOURCES      := source
DATA         := data
INCLUDES     := source

USE_SYSTEM_HARFBUZZ ?= 0

.PHONY: all clean host-test install-sd

host-test:
	@mkdir -p $(BUILD)
	$(HOST_CC) $(HOST_CFLAGS) tests/test_arabic.c source/arabic_shaper.c source/arabic_bidi.c source/brfnt_inspect.c -o $(BUILD)/test_arabic
	./$(BUILD)/test_arabic

ifeq ($(strip $(DEVKITPPC)),)
all:
	@echo "DEVKITPPC is not set in your environment."
	@echo "Install devkitPro (dkp-pacman -S devkitPPC libogc ppc-freetype ppc-zlib) and export DEVKITPPC."
	@echo "You can still run 'make host-test' to verify the pure C99 shaping & BiDi engine."
	@exit 1
else

include $(DEVKITPPC)/wii_rules

CFILES      := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES    := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
export OFILES := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o)

ARCH        := -mrvl -mcpu=750 -meabi -mhard-float
CFLAGS      := -g -O2 -std=c99 -Wall -Wextra $(MACHDEP) $(INCLUDE) $(shell $(DEVKITPRO)/portlibs/ppc/bin/freetype-config --cflags 2>/dev/null || echo "-I$(DEVKITPRO)/portlibs/ppc/include/freetype2")
CFLAGS      += -DWII_USE_FREETYPE -I$(CURDIR)/source

ifeq ($(USE_SYSTEM_HARFBUZZ),1)
CFLAGS      += -DWII_USE_HARFBUZZ
EXTRA_LIBS  := -lharfbuzz -lfribidi
else
EXTRA_LIBS  :=
endif

LDFLAGS     := -g $(MACHDEP) -Wl,-Map,$(notdir $@).map
LIBPATHS    := $(PORTLIBS) -L$(DEVKITPRO)/portlibs/ppc/lib
LIBS        := $(EXTRA_LIBS) -lfreetype -lz -lfat -lwiiuse -lbte -logc -lm

export VPATH := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)

export OUTPUT := $(CURDIR)/$(TARGET)

all: $(BUILD)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile $(OUTPUT).dol

$(BUILD):
	@[ -d $@ ] || mkdir -p $@

$(OUTPUT).dol: $(OUTPUT).elf

$(OUTPUT).elf: $(OFILES)

clean:
	@rm -fr $(BUILD) $(TARGET).elf $(TARGET).dol

install-sd: all
	@if [ -z "$(SD_PATH)" ]; then echo "Usage: make install-sd SD_PATH=/media/wii"; exit 1; fi
	mkdir -p $(SD_PATH)/apps/$(TARGET)/fonts
	cp $(TARGET).dol $(SD_PATH)/apps/$(TARGET)/boot.dol
	cp meta.xml $(SD_PATH)/apps/$(TARGET)/meta.xml
	@echo "Installed to $(SD_PATH)/apps/$(TARGET)/ — copy NotoNaskhArabic-Regular.ttf & DejaVuSans.ttf into fonts/"

endif
