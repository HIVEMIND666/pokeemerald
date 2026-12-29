# Build rules for the native PC builds. The object rules have the same patterns
# as the GBA ones, so including this file after them replaces them. Dependencies
# on graphics and other generated files come from the .d files both builds use.

$(C_BUILDDIR)/%.o: $(C_SUBDIR)/%.c
	@echo "$(PC_CC) <flags> -o $@ $<"
	@$(PC_CC) -E $(PC_CPPFLAGS) $(PC_CFLAGS) $< | $(PREPROC) -i -g $(ASSETS_DIR_NAME) $< charmap.txt | $(PC_ALIGN) | $(PC_CC) $(PC_CFLAGS) -x cpp-output -c -o $@ -

$(PC_BUILDDIR)/%.o: $(PC_DIR)/%.c $(wildcard $(PC_DIR)/*.h include/*.h include/gba/*.h)
	@echo "$(PC_CC) <flags> -o $@ $<"
	@$(PC_CC) -E $(PC_CPPFLAGS) $(PC_CFLAGS) $< | $(PC_ALIGN) | $(PC_CC) $(filter-out -w,$(PC_CFLAGS)) -Wall -x cpp-output -c -o $@ -

$(C_OBJS) $(PC_GAME_OBJS): $(PC_DIR)/align_structs.py

$(DATA_ASM_BUILDDIR)/%.o: $(DATA_ASM_SUBDIR)/%.s
	@echo "$(PC_AS) <flags> -o $@ $<"
	@$(PC_ASSEMBLE_DATA)

$(MID_BUILDDIR)/%.o: $(MID_SUBDIR)/%.s
	@echo "$(PC_AS) <flags> -o $@ $<"
	@python3 $(PC_DIR)/convert_asm.py -I sound $< | $(PC_AS) -o $@ && $(PC_FIX_ASM)

$(DATA_ASM_OBJS) $(MID_OBJS): $(PC_DIR)/convert_asm.py

# The order matters: see PcGameMain in gba_bios.c.
PC_LINK_OBJS = $(PC_BUILDDIR)/data_start.o $(OBJS) $(PC_GAME_OBJS) $(PC_BUILDDIR)/data_end.o $(PC_HOST_OBJS)

$(PC_EXE): $(PC_LINK_OBJS)
	@echo "$(PC_CC) $(PC_LDFLAGS) -o $@ <objs>"
	$(file >$(OBJ_DIR)/objs.txt,$(PC_LINK_OBJS))
	@$(PC_CC) $(PC_LDFLAGS) -o $@ @$(OBJ_DIR)/objs.txt $(PC_LIBS)
