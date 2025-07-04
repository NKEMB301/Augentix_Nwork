### Export variables
export PROJ_ROOT_DIR := $(CURDIR)/


### Include config
include ./config.mk
BUILD_FIRMWARE_TOOL_DIR := $(PROJ_ROOT_DIR)ExtModules/ExMod_Firmware/
BUILD_SYSTEM_TOOL_DIR := $(PROJ_ROOT_DIR)Modules/NK_Apis/APIS_System/src/

### Sub modules of this Makefile
SUB_MODULES :=
SUB_MODULES += NK_Apis
SUB_MODULES += NK_Config
SUB_MODULES += NK_System
SUB_MODULES += NK_Dispatch
SUB_MODULES += NK_Platform
SUB_MODULES += NK_Users
SUB_MODULES += NK_Message
SUB_MODULES += NK_RegSdk
SUB_MODULES += NK_Tfcard
SUB_MODULES += NK_Network
SUB_MODULES += NK_Tftool
SUB_MODULES += NK_Alarm
SUB_MODULES += NK_Metadata
SUB_MODULES += NK_Video_Detection

### Targes

ifeq ($(SUPPORT_GSM), yes)
DEF_EXT += -DSUPPORT_GSM
endif

.PHONY: all clean

## Build project
all:
# Run the bash script to install SBOM
# @bash install.sh
	rm -rf $(PROGRAM) ${PROGRAM}_nostrip
	rm -rf $(PROJ_ROOT_DIR)Bin/*.so $(PROJ_ROOT_DIR)Bin/*.a
	rm -rf $(CONF_MID_LIB_PATH)
	$(foreach smod,$(SUB_MODULES),rm -rf Modules/$(smod)/out_lib/*;)
	$(foreach smod,$(SUB_MODULES),$(MAKE) -C Modules/$(smod) all MOD_NAME=$(notdir $(smod));)
	$(MAKE) -C Src all

modules:
	$(foreach smod,$(SUB_MODULES),rm -rf Modules/$(smod)/out_lib/*;)
	$(foreach smod,$(SUB_MODULES),$(MAKE) -C Modules/$(smod) all MOD_NAME=$(notdir $(smod));)

## Clean project
clean:
	$(foreach smod,$(SUB_MODULES),$(MAKE) -C Modules/$(smod) clean MOD_NAME=$(notdir $(smod));)
	$(MAKE) -C Src clean
	$(MAKE) -C Platform/$(PLATFORM_SOC) clean_rootfs
ifneq ($(findstring SUPPORT_FAST_BOOT, $(DEF_EXT)), )
	$(MAKE) -C $(BUILD_FIRMWARE_TOOL_DIR)/MakeFastCfg clean
endif
	$(MAKE) -C $(BUILD_FIRMWARE_TOOL_DIR)/MakeFwTool clean
	$(MAKE) -C $(BUILD_FIRMWARE_TOOL_DIR)/UpgradeTool clean
	$(MAKE) -C $(BUILD_SYSTEM_TOOL_DIR) clean
	-rm -rf $(PROJ_ROOT_DIR)Bin/*.so
	-rm -rf $(PROJ_ROOT_DIR)Bin/*.a
	-rm -rf $(CONF_MID_LIB_PATH)
	-rm -rf $(MK_TOOLS_DIR)/usr.jffs2
	-rm -rf $(MK_TOOLS_DIR)/usr.sig
	-rm -rf $(MK_TOOLS_DIR)/usr.sqsh4
	-rm -rf $(MK_TOOLS_DIR)/custom.jffs2

## Make image
image: all
	find $(PROJ_ROOT_DIR)Bin/ -name *.so|xargs -i $(CROSS_COMPILER)strip {}
ifneq ($(findstring SUPPORT_FAST_BOOT, $(DEF_EXT)), )
	$(MAKE) -C $(BUILD_FIRMWARE_TOOL_DIR)/MakeFastCfg clean
	$(MAKE) -C $(BUILD_FIRMWARE_TOOL_DIR)/MakeFastCfg
endif
	$(MAKE) -C $(BUILD_FIRMWARE_TOOL_DIR)/MakeFwTool clean
	$(MAKE) -C $(BUILD_FIRMWARE_TOOL_DIR)/MakeFwTool
	$(MAKE) -C $(BUILD_FIRMWARE_TOOL_DIR)/UpgradeTool clean
	$(MAKE) -C $(BUILD_FIRMWARE_TOOL_DIR)/UpgradeTool
	$(MAKE) -C $(BUILD_SYSTEM_TOOL_DIR) clean
	$(MAKE) -C $(BUILD_SYSTEM_TOOL_DIR)
	$(MAKE) -C $(BUILD_IMAGE_DIR)$(PLATFORM_SOC) image

## Clean rootfs
clean_fs:
	$(MAKE) -C $(BUILD_IMAGE_DIR)$(PLATFORM_SOC) clean_fs


## Generate the default Https key pair
key:
	@bash def_key_gen.sh
