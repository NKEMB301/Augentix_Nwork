#!/bin/sh
##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../../
COMMON_DIR := $(CURDIR)/../common/
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk
##############################################

UPGRADE_TOOL = Firmware_upgarde
INSTALL_PATH = $(TMP_ROOT_DIR)Platform/$(PLATFORM_SOC)/make_rootfs/rootfs_system/usr/bin

NK_ROOT_INC = $(TMP_ROOT_DIR)/Include
NK_APIS_INC = $(TMP_ROOT_DIR)/Include/Modules/NK_Apis
NK_EXT_LIB_INC = $(TMP_ROOT_DIR)/$(CONF_EXT_LIB_PRE_PATH)/Include
INC=-I./ -I$(NK_ROOT_INC) -I$(NK_APIS_INC) -I$(NK_EXT_LIB_INC) -I$(COMMON_DIR)

CCFLAGS += $(PLAT_CCFLAGS)

SRC= $(wildcard *.c)
SRC+= $(COMMON_DIR)/md5sum.c
ifdef  SUPPORT_ENCRYPTED_ROM
SRC+= $(COMMON_DIR)/firmware_crypt.c
endif
SRC+= flash/lib_common/flash_common.c

NK_MID_LIB = $(TMP_ROOT_DIR)/$(CONF_MID_LIB_PATH)/Lib
NK_EXT_LIB = $(TMP_ROOT_DIR)/$(CONF_EXT_LIB_PATH)
EXTLIBS += -L$(NK_EXT_LIB) -lNkEmbedded -lNkCipher -lNkUtils $(NK_MID_LIB)/libNK_Apis.a $(NK_MID_LIB)/libNK_Platform.a
EXTLIBS += -Xlinker "-("
EXTLIBS += $(wildcard $(TMP_ROOT_DIR)/$(CONF_UNDER_PLAT_LIB_PRE_PATH)$(PLATFORM_SOC)/Lib/*.a)
EXTLIBS += -Xlinker "-)"

OBJS=$(SRC:.c=.o)
$(UPGRADE_TOOL):$(LIB) $(OBJS)
	@$(CC) $(CCFLAGS) $(INC) $(OBJS) $(EXTLIBS) -lm -lpthread -lrt -ldl -o $@
	$(STRIP) $(UPGRADE_TOOL)
	mkdir -p $(INSTALL_PATH)
	$(CP) $(UPGRADE_TOOL) $(INSTALL_PATH)/nk_upgarde
	$(RM) $(OBJS)

.c.o:
	@$(CC) $(INC) $(CCFLAGS) -c  $< -o $@

clean:
	rm -fr *.a *.o *.so
	$(RM) $(OBJS)
	$(RM) -r $(UPGRADE_TOOL)

