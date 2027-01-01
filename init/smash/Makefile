# The module of bin/boot-smash (make -C BUILD M=DIR modules). unit.c by gcc with the kernel's own options, or with SMASH_OFF=1 without the two hardenings; or, when there is a unit.o_shipped, that object, which c2r and rustc
# made of it. (Kbuild's own rule for NAME_shipped isn't tried for a name in .o: make holds that its rules for .o are the ones.)
obj-m := smash.o
smash-y := main.o look.o unit.o
CFLAGS_unit.o := $(if $(SMASH_OFF),-fno-stack-protector -fzero-call-used-regs=skip)
ifneq ($(wildcard $(src)/unit.o_shipped),)
quiet_cmd_unit = COPY    $@
      cmd_unit = cp $< $@
$(obj)/unit.o: $(src)/unit.o_shipped FORCE
	$(call if_changed,unit)
targets += unit.o
endif
