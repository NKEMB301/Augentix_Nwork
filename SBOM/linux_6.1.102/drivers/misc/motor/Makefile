obj-m := motor.o
motor-y := motor_drv.o motor_channel.o arch_periodic_timer.o mx2208a.o

SAMPLE_CROSS_COMPILE = arm-augentix-linux-uclibcgnueabihf-
SAMPLE := motor_ctrl
# ccflags-y := -DDEBUG
SAMPLE_CFLAGS := $(ccflags-y) -fmax-errors=3 -fPIC

all: $(SAMPLE) strip

$(SAMPLE): motor_ctrl.c FORCE
	@$(SAMPLE_CROSS_COMPILE)gcc -o $@ $< $(SAMPLE_CFLAGS)

strip: $(MODULES) $(SAMPLE)
	@$(SAMPLE_CROSS_COMPILE)strip --strip-unneeded $^

clean:
	rm -rf $(SAMPLE)

info:
	@echo "CROSS_COMPILE=$(SAMPLE_CROSS_COMPILE)"

.PHONY: clean info all strip FORCE
