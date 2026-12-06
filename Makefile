#---------------------------------------------------------------------------------
.SUFFIXES:
#---------------------------------------------------------------------------------

ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITARM)/3ds_rules

#---------------------------------------------------------------------------------
# TARGET is the name of the output
# BUILD is the directory where object files & intermediate files will be placed
# SOURCES is a list of directories containing source code
# DATA is a list of directories containing data files
# INCLUDES is a list of directories containing header files
# GRAPHICS is a list of directories containing graphics files
# GFXBUILD is the directory where converted graphics files will be placed
#   If set to $(BUILD), it will statically link in the converted
#   files as if they were data files.
#
# NO_SMDH: if set to anything, no SMDH file is generated.
# ROMFS is the directory which contains the RomFS, relative to the Makefile (Optional)
# APP_TITLE is the name of the app stored in the SMDH file (Optional)
# APP_DESCRIPTION is the description of the app stored in the SMDH file (Optional)
# APP_AUTHOR is the author of the app stored in the SMDH file (Optional)
# ICON is the filename of the icon (.png), relative to the project folder.
#   If not set, it attempts to use one of the following (in this order):
#     - <Project name>.png
#     - icon.png
#     - <libctru folder>/default_icon.png
#---------------------------------------------------------------------------------
TARGET		:=	Aetherium3DS
BUILD		:=	build
SOURCES		:=	source source/third_party/qrcodegen source/third_party/quirc
DATA		:=	embed
INCLUDES	:=	include
GRAPHICS	:=	gfx
APP_TITLE	:=	Aetherium
APP_DESCRIPTION	:=	Combine elements, discover the world
APP_AUTHOR	:=	Aetherium3DS
APP_VERSION	:=	1.0.0
# CIA only: homebrew product code and a unique id in the homebrew range (0xF8000-0xFFFFF
# is common; this one is fixed so updates install over the old version)
APP_PRODUCT_CODE :=	CTR-H-ATHR
APP_UNIQUE_ID	:=	0xFA3E7
#GFXBUILD	:=	$(BUILD)
ROMFS		:=	romfs
GFXBUILD	:=	$(ROMFS)/gfx

#---------------------------------------------------------------------------------
# options for code generation
#---------------------------------------------------------------------------------
ARCH	:=	-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft

CFLAGS	:=	-g -Wall -Wextra -std=gnu11 -O2 -mword-relocations \
			-ffunction-sections \
			$(ARCH)

CFLAGS	+=	$(INCLUDE) -D__3DS__ -DAPP_VERSION=\"$(APP_VERSION)\"
# quirc (the QR reader): single precision is much faster on the 3DS
CFLAGS	+=	-DQUIRC_FLOAT_TYPE=float -DQUIRC_USE_TGMATH

CXXFLAGS	:= $(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++11

ASFLAGS	:=	-g $(ARCH)
LDFLAGS	=	-specs=3dsx.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBS	:= -lcitro2d -lcitro3d -lctru -lm

# Test build for a real console through ctr-hwtest (make HWTEST=1 HWLINK=<ctr-hwtest checkout>;
# its `build` command does this, from hwtest.json). It has its own name and build folder, so it
# never mixes with a release. Scripted input reaches the game through the wrapped hid calls.
ifeq ($(HWTEST),1)
TARGET		:=	Aetherium3DS-hwtest
BUILD		:=	build-hwtest
CFLAGS		+=	-DHWTEST
include $(HWLINK)/console/target.mk
LDFLAGS		+=	-Wl,--wrap=hidScanInput,--wrap=hidKeysHeld,--wrap=hidKeysDown,--wrap=hidKeysUp,--wrap=hidTouchRead
endif

#---------------------------------------------------------------------------------
# list of directories containing libraries, this must be the top level containing
# include and lib
#---------------------------------------------------------------------------------
LIBDIRS	:= $(CTRULIB)


#---------------------------------------------------------------------------------
# no real need to edit anything past this point unless you need to add additional
# rules for different file extensions
#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------

export OUTPUT	:=	$(CURDIR)/$(TARGET)
export TOPDIR	:=	$(CURDIR)

export VPATH	:=	$(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) \
			$(foreach dir,$(GRAPHICS),$(CURDIR)/$(dir)) \
			$(foreach dir,$(DATA),$(CURDIR)/$(dir))

export DEPSDIR	:=	$(CURDIR)/$(BUILD)

CFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES		:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
PICAFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.v.pica)))
SHLISTFILES	:=	$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.shlist)))
GFXFILES	:=	$(foreach dir,$(GRAPHICS),$(notdir $(wildcard $(dir)/*.t3s)))
BINFILES	:=	$(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))

#---------------------------------------------------------------------------------
# use CXX for linking C++ projects, CC for standard C
#---------------------------------------------------------------------------------
ifeq ($(strip $(CPPFILES)),)
#---------------------------------------------------------------------------------
	export LD	:=	$(CC)
#---------------------------------------------------------------------------------
else
#---------------------------------------------------------------------------------
	export LD	:=	$(CXX)
#---------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------

#---------------------------------------------------------------------------------
ifeq ($(GFXBUILD),$(BUILD))
#---------------------------------------------------------------------------------
export T3XFILES :=  $(GFXFILES:.t3s=.t3x)
#---------------------------------------------------------------------------------
else
#---------------------------------------------------------------------------------
export ROMFS_T3XFILES	:=	$(patsubst %.t3s, $(GFXBUILD)/%.t3x, $(GFXFILES))
export T3XHFILES		:=	$(patsubst %.t3s, $(BUILD)/%.h, $(GFXFILES))
#---------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------

export OFILES_SOURCES 	:=	$(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)

export OFILES_BIN	:=	$(addsuffix .o,$(BINFILES)) \
			$(PICAFILES:.v.pica=.shbin.o) $(SHLISTFILES:.shlist=.shbin.o) \
			$(addsuffix .o,$(T3XFILES))

export OFILES := $(OFILES_BIN) $(OFILES_SOURCES)

export HFILES	:=	$(PICAFILES:.v.pica=_shbin.h) $(SHLISTFILES:.shlist=_shbin.h) \
			$(addsuffix .h,$(subst .,_,$(BINFILES))) \
			$(GFXFILES:.t3s=.h)

export INCLUDE	:=	$(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
			$(foreach dir,$(LIBDIRS),-I$(dir)/include) \
			-I$(CURDIR)/$(BUILD)

export LIBPATHS	:=	$(foreach dir,$(LIBDIRS),-L$(dir)/lib)

export _3DSXDEPS	:=	$(if $(NO_SMDH),,$(OUTPUT).smdh)

ifeq ($(strip $(ICON)),)
	icons := $(wildcard *.png)
	ifneq (,$(findstring $(TARGET).png,$(icons)))
		export APP_ICON := $(TOPDIR)/$(TARGET).png
	else
		ifneq (,$(findstring icon.png,$(icons)))
			export APP_ICON := $(TOPDIR)/icon.png
		endif
	endif
else
	export APP_ICON := $(TOPDIR)/$(ICON)
endif

ifeq ($(strip $(NO_SMDH)),)
	export _3DSXFLAGS += --smdh=$(CURDIR)/$(TARGET).smdh
endif

ifneq ($(ROMFS),)
	export _3DSXFLAGS += --romfs=$(CURDIR)/$(ROMFS)
endif

.PHONY: all clean test check-data cia
.DEFAULT_GOAL := all

#---------------------------------------------------------------------------------
# Element data pipeline: data/*.csv -> generated C tables + icon sheet list.
# (Placeholder icons are made separately with Windows python: tools/gen_icons.py)
#---------------------------------------------------------------------------------
PYTHON		?=	python3
HOSTCC		?=	/mingw64/bin/gcc
GENERATED	:=	source/elements_ids.h source/elements_data.c source/visitors_data.c gfx/element_icons.t3s

$(GENERATED) &: $(wildcard data/*.csv) $(wildcard gfx/icons/*.png) tools/gen_elements.py
	@$(PYTHON) tools/gen_elements.py

# The visitors' pixel art (one sprite, a hat per visitor; the scarf colour is in visitors.csv)
VISITOR_ART	:=	source/visitor_art.c source/visitor_art.h

$(VISITOR_ART) &: data/visitors.csv tools/gen_visitor.py
	@$(PYTHON) tools/gen_visitor.py

check-data:
	@$(PYTHON) tools/gen_elements.py --check

# Host-side unit tests for the plain-C logic modules (no 3DS hardware needed).
TESTS		:=	elements game save progress wav palette sprite share visitors text
TEST_SRCS	:=	source/elements.c source/elements_data.c source/game.c source/workspace.c source/save.c source/market.c \
				source/hints.c source/codex.c source/wav.c source/palette.c source/sprite.c \
				source/share.c source/share_qr.c source/visit.c source/visitors_data.c \
				source/info_text.c source/tutorial.c source/playcoin.c source/places.c source/battle.c
# Vendored libraries: compiled once for the host, without -Werror (their code, unchanged)
TEST_LIBS	:=	source/third_party/qrcodegen/qrcodegen.c $(wildcard source/third_party/quirc/*.c)

test: $(GENERATED) | $(BUILD)
	@for f in $(TEST_LIBS); do \
		PATH="$(dir $(HOSTCC)):$$PATH" $(HOSTCC) -std=c11 -O1 -w -c $$f -o $(BUILD)/host_$$(basename $$f .c).o || exit 1; \
	done
	@for t in $(TESTS); do \
		PATH="$(dir $(HOSTCC)):$$PATH" $(HOSTCC) -std=c11 -Wall -Wextra -Werror -O1 -static -Isource \
			-o $(BUILD)/test_$$t.exe tests/test_$$t.c $(TEST_SRCS) $(BUILD)/host_*.o -lm || exit 1; \
		$(BUILD)/test_$$t.exe || exit 1; \
	done

#---------------------------------------------------------------------------------
# CIA (installable with FBI and similar; shows on the HOME menu with a banner).
# Uses makerom + bannertool from devkitPro's tools. The banner is static: bannertool's flat
# picture (cia/banner.png) and jingle (cia/banner.wav), both made by tools/make_app_art.py.
# (Animated 3D banners froze the HOME Menu on a real 3DS, so there is none.)
#---------------------------------------------------------------------------------
VERSION_PARTS	:=	$(subst ., ,$(APP_VERSION))

cia: all
	@bannertool makebanner -i cia/banner.png -a cia/banner.wav -o $(BUILD)/banner.bnr > /dev/null
	@bannertool makesmdh -s "$(APP_TITLE)" -l "$(APP_DESCRIPTION)" -p "$(APP_AUTHOR)" -i icon.png 		-o $(BUILD)/icon.icn > /dev/null
	@makerom -f cia -o $(TARGET).cia -elf $(TARGET).elf -rsf cia/app.rsf -target t -exefslogo 		-icon $(BUILD)/icon.icn -banner $(BUILD)/banner.bnr 		-major $(word 1,$(VERSION_PARTS)) -minor $(word 2,$(VERSION_PARTS)) -micro $(word 3,$(VERSION_PARTS)) 		-DAPP_TITLE="$(APP_TITLE)" -DAPP_PRODUCT_CODE="$(APP_PRODUCT_CODE)" 		-DAPP_UNIQUE_ID="$(APP_UNIQUE_ID)" -DAPP_ROMFS="$(ROMFS)"
	@echo built ... $(TARGET).cia

#---------------------------------------------------------------------------------
all: $(GENERATED) $(VISITOR_ART) $(BUILD) $(GFXBUILD) $(DEPSDIR) $(ROMFS_T3XFILES) $(T3XHFILES)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

$(BUILD):
	@mkdir -p $@

ifneq ($(GFXBUILD),$(BUILD))
$(GFXBUILD):
	@mkdir -p $@
endif

ifneq ($(DEPSDIR),$(BUILD))
$(DEPSDIR):
	@mkdir -p $@
endif

#---------------------------------------------------------------------------------
clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).3dsx $(TARGET).cia $(OUTPUT).smdh $(TARGET).elf $(GFXBUILD)

#---------------------------------------------------------------------------------
$(GFXBUILD)/%.t3x	$(BUILD)/%.h	:	%.t3s
#---------------------------------------------------------------------------------
	@echo $(notdir $<)
	@tex3ds -i $< -H $(BUILD)/$*.h -d $(DEPSDIR)/$*.d -o $(GFXBUILD)/$*.t3x

#---------------------------------------------------------------------------------
else

#---------------------------------------------------------------------------------
# main targets
#---------------------------------------------------------------------------------
$(OUTPUT).3dsx	:	$(OUTPUT).elf $(_3DSXDEPS)

$(OFILES_SOURCES) : $(HFILES)

$(OUTPUT).elf	:	$(OFILES)

# Vendored libraries (source/third_party): their own code, unchanged, so no warnings
qrcodegen.o decode.o identify.o quirc.o version_db.o : CFLAGS += -w

#---------------------------------------------------------------------------------
# you need a rule like this for each extension you use as binary data
#---------------------------------------------------------------------------------
%.bin.o	%_bin.h :	%.bin
#---------------------------------------------------------------------------------
	@echo $(notdir $<)
	@$(bin2o)

#---------------------------------------------------------------------------------
.PRECIOUS	:	%.t3x %.shbin
#---------------------------------------------------------------------------------
%.t3x.o	%_t3x.h :	%.t3x
#---------------------------------------------------------------------------------
	$(SILENTMSG) $(notdir $<)
	$(bin2o)

#---------------------------------------------------------------------------------
%.shbin.o %_shbin.h : %.shbin
#---------------------------------------------------------------------------------
	$(SILENTMSG) $(notdir $<)
	$(bin2o)

-include $(DEPSDIR)/*.d

#---------------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------------
