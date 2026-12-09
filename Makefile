ifeq ($(strip $(PVSNESLIB_HOME)),)
$(error "PVSNESLIB_HOME is not set")
endif
export ROMNAME := fourteen_states
export ROMTITLE := FOURTEEN STATES
export ROMBANKS := 32
export ROMSIZE := 0A
include ${PVSNESLIB_HOME}/devkitsnes/snes_rules
.PHONY: all
all: buildWithSummary
buildActual: $(OBJS) $(ROMNAME).sfc
clean: cleanBuildRes cleanRom cleanGfx
