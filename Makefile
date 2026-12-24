TARGET := pixel-fixer
APP_TITLE := PixelFixer
APP_AUTHOR := homebrew

SOURCES := source
INCLUDES := -Iinclude

LIBS := -lnx

ARCH := -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE
CFLAGS := -g -Wall -O2 -ffunction-sections $(ARCH) -I$(DEVKITPRO)/libnx/include $(INCLUDES)
LDFLAGS := -specs=$(DEVKITPRO)/libnx/switch.specs -g $(ARCH) -Wl,--gc-sections -L$(DEVKITPRO)/libnx/lib

include $(DEVKITPRO)/libnx/switch_rules

all: $(TARGET).nro

$(TARGET).nacp: $(TARGET).elf
	nacptool --create "PixelFixer" "homebrew" "1.0" $(TARGET).nacp

$(TARGET).nro: $(TARGET).elf $(TARGET).nacp icon.jpg
	elf2nro $< $@ --nacp=$(TARGET).nacp --icon=icon.jpg

$(TARGET).elf: $(SOURCES)/main.c
	$(CC) $(CFLAGS) -c $< -o $@.o
	$(CC) $(LDFLAGS) $@.o $(LIBS) -o $@

clean:
	rm -f $(TARGET).elf $(TARGET).nro $(TARGET).nacp *.o