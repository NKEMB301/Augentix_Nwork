obj-$(CONFIG_MACH_HC17XX) += pm.o
obj-$(CONFIG_MACH_HC17XX) += mach_augentix.o
obj-$(CONFIG_MACH_HC17XX) += board_adapter.o
obj-$(CONFIG_SMP) += platsmp.o
obj-$(CONFIG_AUGENTIX_AMP) += augentix_amp.o
ifeq ($(CONFIG_AUGENTIX_AMP), y)
EXTRA_CFLAGS += -I$(SDKSRC_DIR)/include
endif
