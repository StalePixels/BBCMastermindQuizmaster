# banks.mk: written by sp.py. Do not edit it by hand; run sp.py to change it.

# The bank rules use the file list code of the Makefile that sp.py new writes.
ifndef sp_lst_srcs
$(error banks.mk needs the Makefile of framework 0.2.0 or later. Run tools/sp_upgrade.py of the framework in this folder)
endif

SP_TYPE := nex
SP_LIB := lib/gitinit2gameshit
SP_BANK_NAMES := editor quiz
SP_BANK_editor := 17
SP_BANK_quiz := 16
SP_PAGE_NAMES := boot disk setup
SP_PAGE_boot := 40
SP_PAGE_disk := 41
SP_PAGE_setup := 36

# Each page is linked at 0xC000, where sp_far8 runs it.
SP_PRAGMAS := -pragma-define:CRT_ORG_BANK_18_L=0xC000 -pragma-define:CRT_ORG_BANK_20_L=0xC000 -pragma-define:CRT_ORG_BANK_20_H=0xC000

# Output settings for the bank rules; the Makefile sets them (make V=1 prints full commands).
Q ?= @
SAY ?= @echo

# Data files placed by sp.py asset add: a change to one compiles its list again.
SP_ASSETS_main := 
SP_ASSETS_editor := 
SP_ASSETS_quiz := 
SP_ASSETS_boot := 
SP_ASSETS_disk := 
SP_ASSETS_setup := 

# A bank is compiled only when its list has a file that main memory does not.
# SP_SRCS_NAME is set in the Makefile, after it includes banks.mk.
SP_BANK_OBJS =

# Bank editor: 16K bank 17, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_editor)),$(TMP_DIR)/bank_editor.o)
$(TMP_DIR)/bank_editor.o: $(call sp_lst_files,src/editor/editor.lst) $(SP_ASSETS_editor) $(DEPS) | dirs
	$(SAY) "  CC    bank editor (src/editor/editor.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_17 --constsegBANK_17 \
		--datasegBANK_17 --bsssegBANK_17 \
		$(SP_SRCS_editor) -o$@

# Bank quiz: 16K bank 16, at 0xC000 when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_quiz)),$(TMP_DIR)/bank_quiz.o)
$(TMP_DIR)/bank_quiz.o: $(call sp_lst_files,src/quiz/quiz.lst) $(SP_ASSETS_quiz) $(DEPS) | dirs
	$(SAY) "  CC    bank quiz (src/quiz/quiz.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_16 --constsegBANK_16 \
		--datasegBANK_16 --bsssegBANK_16 \
		$(SP_SRCS_quiz) -o$@

# Page boot: 8K page 40 (first half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_boot)),$(TMP_DIR)/page_boot.o)
$(TMP_DIR)/page_boot.o: $(call sp_lst_files,src/boot/boot.lst) $(SP_ASSETS_boot) $(DEPS) | dirs
	$(SAY) "  CC    page boot (src/boot/boot.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_L --constsegBANK_20_L \
		--datasegBANK_20_L --bsssegBANK_20_L \
		$(SP_SRCS_boot) -o$@

# Page disk: 8K page 41 (second half of 16K bank 20), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_disk)),$(TMP_DIR)/page_disk.o)
$(TMP_DIR)/page_disk.o: $(call sp_lst_files,src/disk/disk.lst) $(SP_ASSETS_disk) $(DEPS) | dirs
	$(SAY) "  CC    page disk (src/disk/disk.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_20_H --constsegBANK_20_H \
		--datasegBANK_20_H --bsssegBANK_20_H \
		$(SP_SRCS_disk) -o$@

# Page setup: 8K page 36 (first half of 16K bank 18), at 0xC000 to 0xDFFF when mapped.
SP_BANK_OBJS += $(if $(strip $(SP_SRCS_setup)),$(TMP_DIR)/page_setup.o)
$(TMP_DIR)/page_setup.o: $(call sp_lst_files,src/setup/setup.lst) $(SP_ASSETS_setup) $(DEPS) | dirs
	$(SAY) "  CC    page setup (src/setup/setup.lst)"
	$(Q)$(CC) $(CFLAGS) -c \
		--codesegBANK_18_L --constsegBANK_18_L \
		--datasegBANK_18_L --bsssegBANK_18_L \
		$(SP_SRCS_setup) -o$@
