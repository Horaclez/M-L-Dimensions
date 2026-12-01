#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------

ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

include $(DEVKITARM)/gba_rules

LD          := $(CC)

TARGET      := MarioLuigiDimensional
BUILD       := build
SOURCES     := src
INCLUDES    := include

ARCH        := -mthumb -mthumb-interwork
CFLAGS      := -g -Wall -O2 -mcpu=arm7tdmi -mtune=arm7tdmi -fomit-frame-pointer -ffast-math $(ARCH)
CFLAGS      += $(INCLUDE)
LDFLAGS     := -specs=gba.specs -g $(ARCH) -Wl,-Map,$(TARGET).map

LIBS        := -lgba
LIBDIRS     := $(DEVKITPRO)/libgba

ifndef IN_BUILD_DIR

export TOPDIR   := $(CURDIR)
export OUTPUT   := $(TOPDIR)/$(TARGET)
export VPATH    := $(foreach dir,$(SOURCES),$(TOPDIR)/$(dir))
export DEPSDIR  := $(TOPDIR)/$(BUILD)

CFILES          := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(TOPDIR)/$(dir)/*.c)))
export OFILES   := $(CFILES:.c=.o)

export INCLUDE  := $(foreach dir,$(INCLUDES),-I$(TOPDIR)/$(dir)) \
                   $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
                   -I$(TOPDIR)/$(BUILD)

export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: $(BUILD) clean all

all: $(BUILD)

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@IN_BUILD_DIR=1 $(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).gba $(TARGET).elf $(TARGET).map

else

.DEFAULT_GOAL := $(OUTPUT).gba
DEPENDS := $(OFILES:.o=.d)

$(OUTPUT).gba: $(OUTPUT).elf
	$(OBJCOPY) -v -O binary $< $@
	-@gbafix $@ -t"MLDIMENSIONAL" -c"MLDE" -m"01" -r0

$(OUTPUT).elf: $(OFILES)
	$(LD) $(LDFLAGS) $(OFILES) $(LIBPATHS) $(LIBS) -o $@

-include $(DEPENDS)

endif
