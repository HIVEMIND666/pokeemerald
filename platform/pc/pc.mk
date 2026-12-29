# Settings for the native PC builds. Included by the main Makefile when PC is
# "win32" (a Windows .exe) or "headless" (a Linux test program with no window).
# Both are 32-bit because the game stores pointers in 32-bit fields.

PC_DIR := platform/pc

ifeq ($(PC_TARGET),win32)
  PC_PREFIX  ?= i686-w64-mingw32-
  PC_CC      := $(PC_PREFIX)gcc
  PC_AS      := $(PC_PREFIX)as
  # C symbols get a leading underscore on 32-bit Windows
  PC_FIX_ASM  = $(PC_PREFIX)objcopy --prefix-symbols=_ $@
  PC_EXE     := $(FILE_NAME).exe
  PC_LDFLAGS := -static -mwindows
  PC_LIBS    := -lgdi32 -lwinmm -lm
  PC_HOST    := host_win32
else
  PC_CC      := $(CC) -m32
  PC_AS      := as --32 --divide
  PC_FIX_ASM := true
  PC_EXE     := $(BUILD_DIR)/$(FILE_NAME)-headless
  PC_LDFLAGS := -no-pie -rdynamic -z noexecstack
  PC_LIBS    := -lm
  PC_HOST    := host_headless
endif

# These drive GBA hardware directly. platform/pc has replacements.
PC_REPLACED_SRCS := $(addprefix src/, siirtc.c agb_flash.c agb_flash_1m.c \
  agb_flash_mx.c agb_flash_le.c librfu_sio32id.c libisagbprn.c)

PC_CPPFLAGS := -iquote include -iquote $(PC_DIR) -DMODERN=1 -DPC_PORT=1 -Wno-trigraphs

# -fwrapv, -fno-strict-aliasing, -fno-delete-null-pointer-checks: the game
#   relies on behavior that the C standard leaves undefined.
# -funsigned-char and -mno-ms-bitfields: match the GBA compiler's data layout.
PC_CFLAGS := -O2 -g -std=gnu17 -funsigned-char -mno-ms-bitfields -fwrapv \
  -fno-strict-aliasing -fno-delete-null-pointer-checks -fno-common -fno-pie -fno-toplevel-reorder -msse2 -mfpmath=sse \
  -w $(PC_EXTRA_CFLAGS)

OBJ_DIR := $(BUILD_DIR)/pc-$(PC_TARGET)
C_BUILDDIR = $(OBJ_DIR)/$(C_SUBDIR)
DATA_ASM_BUILDDIR = $(OBJ_DIR)/$(DATA_ASM_SUBDIR)
MID_BUILDDIR = $(OBJ_DIR)/$(MID_SUBDIR)
PC_BUILDDIR := $(OBJ_DIR)/$(PC_DIR)
$(shell mkdir -p $(PC_BUILDDIR))

# Everything that makes up "the GBA": its variables are reset by a soft reset.
PC_GAME_OBJS := $(addprefix $(PC_BUILDDIR)/, gba_memory.o gba_bios.o gba_ppu.o mouse.o field_view.o resolutions.o \
  gba_audio.o m4a_engine.o game_devices.o)
# The program around it, which keeps running through a soft reset.
PC_HOST_OBJS := $(addprefix $(PC_BUILDDIR)/, boot_state.o gba_faults.o $(PC_HOST).o)

PC_ASSEMBLE_DATA = $(PREPROC) $< charmap.txt | $(PC_CC) -E -x assembler-with-cpp -I include -DMODERN=1 -DPC_PORT=1 - \
  | $(PREPROC) -ie $< charmap.txt | python3 $(PC_DIR)/convert_asm.py | $(PC_AS) --defsym MODERN=1 -o $@ && $(PC_FIX_ASM)

PC_ALIGN := python3 $(PC_DIR)/align_structs.py
