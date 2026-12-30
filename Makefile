# Builds the game for Windows. "make headless" builds a Linux program without a
# window instead, for tests. See README.md and platform/pc/README.md.
#
# Both are 32-bit because the game stores pointers in 32-bit fields.

FILE_NAME := pokeemerald
BUILD_DIR := build
PC_DIR := platform/pc

all: game
headless: game

EXE :=
ifeq ($(OS),Windows_NT)
  EXE := .exe
endif

ifeq (headless,$(filter headless,$(MAKECMDGOALS)))
  OBJ_DIR := $(BUILD_DIR)/headless
  TARGET_CC := $(CC) -m32
  TARGET_AS := as --32 --divide
  FIX_ASM := true
  GAME := $(BUILD_DIR)/$(FILE_NAME)-headless
  LDFLAGS := -no-pie -rdynamic -z noexecstack
  LIBS := -lm
  HOST := host_headless
else
  PREFIX ?= i686-w64-mingw32-
  OBJ_DIR := $(BUILD_DIR)/windows
  TARGET_CC := $(PREFIX)gcc
  TARGET_AS := $(PREFIX)as
  # C symbols get a leading underscore on 32-bit Windows
  FIX_ASM = $(PREFIX)objcopy --prefix-symbols=_ $@
  GAME := $(FILE_NAME).exe
  LDFLAGS := -static -mwindows
  LIBS := -lgdi32 -lwinmm -lm
  HOST := host_win32
endif

ASSETS_DIR_NAME := $(BUILD_DIR)/assets

# Commonly used directories
C_SUBDIR = src
DATA_SRC_SUBDIR = src/data
DATA_ASM_SUBDIR = data
MID_SUBDIR = sound/songs/midi

C_BUILDDIR = $(OBJ_DIR)/$(C_SUBDIR)
PC_BUILDDIR = $(OBJ_DIR)/$(PC_DIR)
DATA_ASM_BUILDDIR = $(OBJ_DIR)/$(DATA_ASM_SUBDIR)
MID_BUILDDIR = $(OBJ_DIR)/$(MID_SUBDIR)

SHELL := bash -o pipefail

# -fwrapv, -fno-strict-aliasing, -fno-delete-null-pointer-checks: the game
#   relies on behavior that the C standard leaves undefined.
# -funsigned-char and -mno-ms-bitfields: match the data layout the game expects,
#   which is the GBA's.
CPPFLAGS := -iquote include -iquote $(PC_DIR) -Wno-trigraphs
CFLAGS := -O2 -g -std=gnu17 -funsigned-char -mno-ms-bitfields -fwrapv \
  -fno-strict-aliasing -fno-delete-null-pointer-checks -fno-common -fno-pie -fno-toplevel-reorder -msse2 -mfpmath=sse \
  -w $(EXTRA_CFLAGS)

# Variable filled out in other make files
AUTO_GEN_TARGETS :=
include make_tools.mk
# Tool executables
GFX       := $(TOOLS_DIR)/gbagfx/gbagfx$(EXE)
WAV2AGB   := $(TOOLS_DIR)/wav2agb/wav2agb$(EXE)
MID       := $(TOOLS_DIR)/mid2agb/mid2agb$(EXE)
SCANINC   := $(TOOLS_DIR)/scaninc/scaninc$(EXE)
PREPROC   := $(TOOLS_DIR)/preproc/preproc$(EXE)
MAPJSON   := $(TOOLS_DIR)/mapjson/mapjson$(EXE)
JSONPROC  := $(TOOLS_DIR)/jsonproc/jsonproc$(EXE)
ALIGN     := python3 $(PC_DIR)/align_structs.py
CONVERT_ASM := python3 $(PC_DIR)/convert_asm.py

ASSEMBLE_DATA = $(PREPROC) $< charmap.txt | $(TARGET_CC) -E -x assembler-with-cpp -I include - \
  | $(PREPROC) -ie $< charmap.txt | $(CONVERT_ASM) | $(TARGET_AS) -o $@ && $(FIX_ASM)

MAKEFLAGS += --no-print-directory

# Clear the default suffixes
.SUFFIXES:
# Don't delete intermediate files
.SECONDARY:
# Delete files that weren't built properly
.DELETE_ON_ERROR:

RULES_NO_SCAN += clean clean-assets tidy generated clean-generated
.PHONY: all game headless
.PHONY: $(RULES_NO_SCAN)

infoshell = $(foreach line, $(shell $1 | sed "s/ /__SPACE__/g"), $(info $(subst __SPACE__, ,$(line))))

# Check if we need to scan dependencies based on the chosen rule OR user preference
NODEP ?= 0
# Check if we need to pre-build tools and generate assets based on the chosen rule.
SETUP_PREREQS ?= 1
# Disable dependency scanning for rules that don't need it.
ifneq (,$(MAKECMDGOALS))
  ifeq (,$(filter-out $(RULES_NO_SCAN),$(MAKECMDGOALS)))
    NODEP := 1
    SETUP_PREREQS := 0
  endif
endif

.SHELLSTATUS ?= 0

ifeq ($(SETUP_PREREQS),1)
  # If set on: Default target or a rule requiring a scan
  # Forcibly execute `make tools` since we need them for what we are doing.
  $(foreach line, $(shell $(MAKE) -f make_tools.mk | sed "s/ /__SPACE__/g"), $(info $(subst __SPACE__, ,$(line))))
  ifneq ($(.SHELLSTATUS),0)
    $(error Errors occurred while building tools. See error messages above for more details)
  endif
  # Oh and also generate mapjson sources before we use `SCANINC`.
  $(foreach line, $(shell $(MAKE) generated | sed "s/ /__SPACE__/g"), $(info $(subst __SPACE__, ,$(line))))
  ifneq ($(.SHELLSTATUS),0)
    $(error Errors occurred while generating map-related sources. See error messages above for more details)
  endif
endif

# Collect sources
C_SRCS := $(wildcard $(C_SUBDIR)/*.c $(C_SUBDIR)/*/*.c $(C_SUBDIR)/*/*/*.c)
C_OBJS := $(patsubst $(C_SUBDIR)/%.c,$(C_BUILDDIR)/%.o,$(C_SRCS))

DATA_ASM_SRCS := $(wildcard $(DATA_ASM_SUBDIR)/*.s)
DATA_ASM_OBJS := $(patsubst $(DATA_ASM_SUBDIR)/%.s,$(DATA_ASM_BUILDDIR)/%.o,$(DATA_ASM_SRCS))

MID_SRCS := $(wildcard $(MID_SUBDIR)/*.mid)
MID_OBJS := $(patsubst $(MID_SUBDIR)/%.mid,$(MID_BUILDDIR)/%.o,$(MID_SRCS))

# The rest of "the GBA": its variables are reset by a soft reset, like the game's.
PC_GAME_OBJS := $(addprefix $(PC_BUILDDIR)/, gba_memory.o gba_bios.o gba_ppu.o mouse.o typing.o field_view.o resolutions.o \
  gba_audio.o m4a_engine.o game_devices.o)
# The program around it, which keeps running through a soft reset.
PC_HOST_OBJS := $(addprefix $(PC_BUILDDIR)/, boot_state.o gba_faults.o settings.o bindings.o $(HOST).o)

# The order matters: see PcGameMain in gba_bios.c.
OBJS := $(PC_BUILDDIR)/data_start.o $(C_OBJS) $(DATA_ASM_OBJS) $(MID_OBJS) $(PC_GAME_OBJS) \
  $(PC_BUILDDIR)/data_end.o $(PC_HOST_OBJS)

$(shell mkdir -p $(sort $(dir $(OBJS))))

game: $(GAME)

$(GAME): $(OBJS)
	@echo "$(TARGET_CC) $(LDFLAGS) -o $@ <objs>"
	$(file >$(OBJ_DIR)/objs.txt,$(OBJS))
	@$(TARGET_CC) $(LDFLAGS) -o $@ @$(OBJ_DIR)/objs.txt $(LIBS)

clean: tidy clean-tools clean-generated clean-assets

clean-assets:
	rm -rf $(ASSETS_DIR_NAME)
	rm -f $(MID_SUBDIR)/*.s
	rm -f $(DATA_ASM_SUBDIR)/layouts/layouts.inc $(DATA_ASM_SUBDIR)/layouts/layouts_table.inc
	rm -f $(DATA_ASM_SUBDIR)/maps/connections.inc $(DATA_ASM_SUBDIR)/maps/events.inc $(DATA_ASM_SUBDIR)/maps/groups.inc $(DATA_ASM_SUBDIR)/maps/headers.inc
	find sound -iname '*.bin' -exec rm {} +
	find . \( -iname '*.1bpp' -o -iname '*.4bpp' -o -iname '*.8bpp' -o -iname '*.gbapal' -o -iname '*.lz' -o -iname '*.rl' -o -iname '*.latfont' -o -iname '*.hwjpnfont' -o -iname '*.fwjpnfont' \) -exec rm {} +
	find $(DATA_ASM_SUBDIR)/maps \( -iname 'connections.inc' -o -iname 'events.inc' -o -iname 'header.inc' \) -exec rm {} +

tidy:
	rm -f $(FILE_NAME).exe $(BUILD_DIR)/$(FILE_NAME)-headless
	rm -rf $(BUILD_DIR)/windows $(BUILD_DIR)/headless

# Other rules
include graphics_file_rules.mk
include map_data_rules.mk
include json_data_rules.mk
include audio_rules.mk

# NOTE: Tools must have been built prior (FIXME)
# so you can't really call this rule directly
generated: $(AUTO_GEN_TARGETS)
	@: # Silence the "Nothing to be done for `generated'" message, which some people were confusing for an error.


%.s:   ;
%.png: ;
%.pal: ;
%.wav: ;

%.1bpp:   %.png  ; $(GFX) $< $@
%.4bpp:   %.png  ; $(GFX) $< $@
%.8bpp:   %.png  ; $(GFX) $< $@
%.gbapal: %.pal  ; $(GFX) $< $@
%.gbapal: %.png  ; $(GFX) $< $@
%.lz:     %      ; $(GFX) $< $@
%.rl:     %      ; $(GFX) $< $@

clean-generated:
	@rm -f $(AUTO_GEN_TARGETS)
	@echo "rm -f <AUTO_GEN_TARGETS>"

# Compile the game
$(C_BUILDDIR)/%.o: $(C_SUBDIR)/%.c
	@echo "$(TARGET_CC) <flags> -o $@ $<"
	@$(TARGET_CC) -E $(CPPFLAGS) $(CFLAGS) $< | $(PREPROC) -i -g $(ASSETS_DIR_NAME) $< charmap.txt | $(ALIGN) | $(TARGET_CC) $(CFLAGS) -x cpp-output -c -o $@ -

# Compile the code that stands in for the GBA's hardware
$(PC_BUILDDIR)/%.o: $(PC_DIR)/%.c $(wildcard $(PC_DIR)/*.h include/*.h include/gba/*.h)
	@echo "$(TARGET_CC) <flags> -o $@ $<"
	@$(TARGET_CC) -E $(CPPFLAGS) $(CFLAGS) $< | $(ALIGN) | $(TARGET_CC) $(filter-out -w,$(CFLAGS)) -Wall -x cpp-output -c -o $@ -

$(C_OBJS) $(PC_GAME_OBJS): $(PC_DIR)/align_structs.py

# Assemble scripts, maps and other data
$(DATA_ASM_BUILDDIR)/%.o: $(DATA_ASM_SUBDIR)/%.s
	@echo "$(TARGET_AS) <flags> -o $@ $<"
	@$(ASSEMBLE_DATA)

$(DATA_ASM_OBJS) $(MID_OBJS): $(PC_DIR)/convert_asm.py

# Dependencies on headers, graphics and other generated files (for the *.c & *.s sources to .o files)
$(C_BUILDDIR)/%.d: $(C_SUBDIR)/%.c
	$(SCANINC) -M $@ -g $(ASSETS_DIR_NAME) -I include -I $(PC_DIR) $<

$(DATA_ASM_BUILDDIR)/%.d: $(DATA_ASM_SUBDIR)/%.s
	$(SCANINC) -M $@ -g $(ASSETS_DIR_NAME) -I include -I "" $<

ifneq ($(NODEP),1)
-include $(C_OBJS:.o=.d)
-include $(DATA_ASM_OBJS:.o=.d)
endif
