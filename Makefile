ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>/devkitARM")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITARM)/3ds_rules

TARGET      := PixelCube3DS
BUILD       := build
SOURCES     := source
INCLUDES    := include

ARCH        := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS      := -g -Wall -O2 -mword-relocations -fomit-frame-pointer -ffunction-sections $(ARCH) $(INCLUDE) -D__3DS__
CXXFLAGS    := $(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++11
ASFLAGS     := -g $(ARCH)
LDFLAGS     := -specs=3dsx.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBS        := -lcitro2d -lcitro3d -lctru -lm
LIBDIRS     := $(CTRULIB)

export OUTPUT   := $(CURDIR)/$(TARGET)
export VPATH    := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR  := $(CURDIR)/$(BUILD)

CFILES      := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
export OFILES   := $(CFILES:.c=.o)
export INCLUDE  := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) $(foreach dir,$(LIBDIRS),-I$(dir)/include)
export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: all cia clean

all: $(OUTPUT).3dsx

cia: $(OUTPUT).elf
	@ffmpeg -y -f lavfi -i color=c=0x22965f:s=48x48 -frames:v 1 $(BUILD)/icon.png
	@ffmpeg -y -f lavfi -i color=c=0x22965f:s=256x128 -frames:v 1 $(BUILD)/banner.png
	@ffmpeg -y -f lavfi -i anullsrc=r=44100:cl=mono -t 1 $(BUILD)/audio.wav
	@bannertool makesmdh -s "PixelCube 3DS" -l "Platformer 2D sur 3DS" -p "DawGamingYT" -i $(BUILD)/icon.png -o $(BUILD)/icon.smdh
	@bannertool makebanner -i $(BUILD)/banner.png -a $(BUILD)/audio.wav -o $(BUILD)/banner.bnr
	@makerom -f cia -o $(OUTPUT).cia -elf $(OUTPUT).elf -rsf app.rsf -icon $(BUILD)/icon.smdh -banner $(BUILD)/banner.bnr

$(OUTPUT).3dsx: $(OUTPUT).elf
$(OUTPUT).elf: $(OFILES)

clean:
	@rm -fr $(BUILD) $(OUTPUT).3dsx $(OUTPUT).elf $(OUTPUT).cia

-include $(DEPSDIR)/*.d
