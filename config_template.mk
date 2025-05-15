WIFI_RDA5995     ?= no
WIFI_ATBM        ?= no
WIFI_ATBM6012BX  ?= no
WIFI_ATBM6031X   ?= no
WIFI_HI3881      ?= no
WIFI_SSV6X5X     ?= no
WIFI_TXW801      ?= no
WIFI_AIC8800DL   ?= no
WIFI_AIC8800D80  ?= no

DEF_EXT += -DSUPPORT_NK_CONFIG_UPGRADE

export DEF_EXT
export SUPPORT_WIFI SUPPORT_MP3 SUPPORT_WEB SUPPORT_GSM SUPPORT_FBTFT SUPPORT_AOV_2OS
export SUPPORT_NFS SUPPORT_ENCRYPT_CHIP
export WIFI_8188TTV WIFI_8188EUS WIFI_ATBM WIFI_RDA5995 WIFI_HI3881 TOOL_IPERF3 WIFI_TXW801 WIFI_SSV6X5X WIFI_AIC8800D80 WIFI_AIC8800DL WIFI_ATBM6031X WIFI_ATBM6012BX WIFI_AIC8800M40B WIFI_ATBM6441
export MP3_CHINESE MP3_ENGLISH MP3_JAPANESE MP3_SPANISH MP3_CUSTOM
export SENSOR_GC2063 SENSOR_GC3003 SENSOR_GC4653 SENSOR_MIS2006 SENSOR_MIS2008 SENSOR_SC1346 SENSOR_SC223A SENSOR_SC223AP SENSOR_SC2331 SENSOR_SC2336 SENSOR_SC3336 SENSOR_SC401AI SENSOR_SC501AI
export SENSOR_SC200AI SENSOR_SC2336P SENSOR_MIS2009 SENSOR_H63 SENSOR_SC1135 SENSOR_SC1145 SENSOR_SC1235 SENSOR_SC1245 SENSOR_SC1345 SUPPORT_FISHEYE

###key
ifneq ($(findstring SUPPORT_SOFTPROBE, $(DEF_EXT)), )
SOFTPROBE_FILE := $(PROJ_ROOT_DIR)/Custom/SoftProbe.json
endif

### METADATA_TEMPLATE_FILEMETADATA_PRODUCT_FILEMETADATA_PROPERTY_FILEconfig.mk
METADATA_TEMPLATE_FILE ?= template.json
METADATA_PRODUCT_FILE  ?= product.json
METADATA_PROPERTY_FILE ?= template_property.json
METADATA_ODM_FILE ?= odm.json
METADATA_TEMPLATE_DEFAULT := template.json
METADATA_PRODUCT_DEFAULT  := product.json
METADATA_PROPERTY_DEFAULT := template_property.json
METADATA_ODM_DEFAULT := odm.json
METADATA_TEMPLATE_PATH := $(CURDIR)/Platform/Resource/Metadata
export METADATA_TEMPLATE_FILE METADATA_PRODUCT_FILE METADATA_PROPERTY_FILE METADATA_ODM_FILE METADATA_TEMPLATE_PATH
export METADATA_TEMPLATE_DEFAULT METADATA_PRODUCT_DEFAULT METADATA_PROPERTY_DEFAULT METADATA_ODM_DEFAULT

### Lib prefix path
CONF_EXT_LIB_PRE_PATH := Lib/External/
CONF_MID_LIB_PRE_PATH := Lib/Middle/
CONF_UNDER_PLAT_LIB_PRE_PATH := Lib/UnderPlatform/

LSP_INCLUDE_DIR = $(LSP_DIR)/include

AS = $(CROSS_COMPILER)as

LD = $(CROSS_COMPILER)ld

CC = $(CROSS_COMPILER)gcc

CPP = $(CROSS_COMPILER)g++

AR=$(CROSS_COMPILER)ar

RANLIB=$(CROSS_COMPILER)ranlib

NM = $(CROSS_COMPILER)nm

STRIP = $(CROSS_COMPILER)strip

OBJDUMP = $(CROSS_COMPILER)objdump

CP =cp

MK_BASE64_FWMAGIC := "$(shell echo -n ${MK_FWMAGIC}|base64)"

CCFLAGS := -fgnu89-inline -D_GNU_SOURCE -DLINUX=2 -O2 -g3 -Wall -Werror -Wno-unused-but-set-variable -Wno-unused-variable -Wno-unused-function -Wno-unused-label\
	-D$(PLATFORM) -DPRODUCT_CLASS=\"$(PRODUCT_CLASS)\" -DPRODUCT_MODEL=\"$(PRODUCT_MODEL)\" -DSOC_MODEL=\"$(SOC_MODEL)\" -DPRODUCT_ROM=\"$(PRODUCT_ROM)\" -DENABLE_E2PROM=\"$(ENABLE_E2PROM)\" \
	-DBUILD_FIRMWARE_ROM=\"$(BUILD_FIRMWARE_ROM)\" -DBUILD_BIN_MODEL=\"$(BUILD_BIN_MODEL)\" -DBUILD_ROM_MODEL=\"$(BUILD_ROM_MODEL)\" -DMODULE_NAME=\"$(MODULE_NAME)\" \
	-DMK_FWMAGIC=\"$(MK_FWMAGIC)\" -DMK_BASE64_FWMAGIC=\"$(MK_BASE64_FWMAGIC)\" \
	$(SRC_FUNCTION_DEF) $(DEF_EXT) -DCUSTOM_EXT=\"$(CUSTOM_EXT)\" $(DEF_EXT) -D$(PLATFORM_CORP)

ifneq ($(BUILD_BIN_MODEL_EXT), )
CCFLAGS += -DBUILD_BIN_MODEL_EXT=\"$(BUILD_BIN_MODEL_EXT)\"
endif

ifneq ($(MODULE_NAME_EXT), )
CCFLAGS += -DMODULE_NAME_EXT=\"$(MODULE_NAME_EXT)\"
endif

ifneq ($(MODULE_SUFFIX), )
CCFLAGS += -DMODULE_SUFFIX=\"$(MODULE_SUFFIX)\"
endif

ifneq ($(MODULE_NAME_KIT), )
CCFLAGS += -DMODULE_NAME_KIT=\"$(MODULE_NAME_KIT)\"
endif

WAR =
DYNAMIC = -rdynamic -ldl -lm -lrt -fPIC
ARMDEP =

### Link System Lib
PLAT_LIB_DIR := $(PROJ_ROOT_DIR)$(CONF_UNDER_PLAT_LIB_PRE_PATH)$(PLATFORM_SOC)
PLAT_INC_DIR := $(PROJ_ROOT_DIR)$(CONF_UNDER_PLAT_LIB_PRE_PATH)$(PLATFORM_SOC)/Include

PLATFORM_INC :=
PLATFORM_INC += -I$(PLAT_INC_DIR)

PLATFORM_LIB := -L$(PLAT_LIB_DIR)/Lib
PLATFORM_LIB += -liconv
PLATFORM_LIB += -Xlinker "-("
PLATFORM_LIB += $(wildcard $(PLAT_LIB_DIR)/Lib/*.a)
PLATFORM_LIB += -Xlinker "-)"

ifeq ($(PLATFORM_SOC), ak3918v200)
PLATFORM_LIB +=  -lakmedia  -lakstreamenc -lakaudiofilter -lakispsdk -lakuio
endif

ifeq ($(PLATFORM), AUGENTIX)
PLATFORM_LIB += -linf -leaif -ltensorflow-lite-optim -lvftr -lsensor_0 -lmpp -lasound -losd -ll8w8jwt
SYS_LIBS := -lstdc++
endif

ifneq ($(findstring SUPPORT_ENCRYPT_CHIP, $(DEF_EXT)), )
PLATFORM_LIB += -lse
endif

### Lib path
CONF_EXT_LIB_PATH := $(CONF_EXT_LIB_PRE_PATH)$(PLATFORM_COMPILER_NICK)/
CONF_MID_LIB_PATH := $(CONF_MID_LIB_PRE_PATH)$(PLATFORM_SOC)/
CONF_UNDER_PLAT_LIB_PATH := $(CONF_UNDER_PLAT_LIB_PRE_PATH)$(PLATFORM_SOC)/

### Link Source Libs

### Onvif Rtsp
ifneq ($(findstring SUPPORT_ONVIF, $(DEF_EXT)), )
EXT_LIBS += -lonvif
EXT_LIBS += -lrtsp
endif

ifneq ($(findstring SUPPORT_NEW_WEB, $(DEF_EXT)), )
EXT_LIBS += -lflv_1
endif

ifneq ($(findstring SUPPORT_RTSP, $(DEF_EXT)), )
EXT_LIBS += -lrtsp
endif


ifneq ($(findstring SUPPORT_MP4BACKUP, $(DEF_EXT)), )
EXT_LIBS += -lhlsserver
endif

### rtmp
ifneq ($(findstring SUPPORT_RTMP, $(DEF_EXT)), )
EXT_LIBS += -lrtmpsender -lflv
endif

ifneq ($(findstring SUPPORT_N1_DEVICEV2, $(DEF_EXT)), )
EXT_LIBS += -lN1DeviceV2
else ifneq ($(findstring SUPPORT_N1, $(DEF_EXT)), )
EXT_LIBS += -lNkN1SDK
endif

ifneq ($(findstring SUPPORT_VM, $(DEF_EXT)), )
CONF_EXT_LIB_PATH_ADD := -L$(PROJ_ROOT_DIR)$(CONF_EXT_LIB_PATH)/dmp
EXT_LIBS_ADD += -lcurl -lcares -ljson-c -lmbedtls -lmbedx509 -lmbedcrypto -lwolfssl
endif

EXT_LIBS +=  -lNkCompress -lNkMetadata -lNkEmbedded -lNkCipher -lNkUtils -lmpeg

### qrcode
ifneq ($(findstring SUPPORT_QRCODE, $(DEF_EXT)), )
EXT_LIBS += -lzbar
endif

### softprobe
ifneq ($(findstring SUPPORT_SOFTPROBE, $(DEF_EXT)), )
EXT_LIBS += -lJaSoftProbe
EXT_LIBS += -llog_c_sdk_static
EXT_LIBS += -lmd5_static
endif

ifneq ($(findstring SUPPORT_LOS_WIFI, $(DEF_EXT)), )
EXT_LIBS += -lnk_app_los2uwlan
endif

ifneq ($(findstring SUPPORT_CUSTOM_RAND, $(DEF_EXT)), )
EXT_LIBS += -Wl,--wrap,rand -Wl,--wrap,srand
endif

EXT_LIBS += -lfdk-aac -Wl,--gc-sections

ifneq ($(findstring SUPPORT_WEB_LITE, $(DEF_EXT)), )
CCFLAGS += -DPROXY_WEBSITE=\"$(PROXY_WEBSITE)\"
endif

ifneq ($(findstring SUPPORT_FAST_BOOT, $(DEF_EXT)), )
EXT_LIBS += -Wl,--wrap,usleep -Wl,--wrap,sleep
endif

ifneq ($(findstring SUPPORT_FAST_BOOT, $(DEF_EXT)), )
SYS_LIBS := -static -lstdc++ -lpthread -ldl -lrt -lm
else
SYS_LIBS += -lpthread -ldl -lrt -lm
endif

ifneq ($(findstring SUPPORT_ATBM6012BX, $(DEF_EXT)), )
EXT_LIBS += -lnimble_linux
SYS_LIBS := -lstdc++
endif

ifneq ($(findstring SUPPORT_JPEG_DECODE, $(DEF_EXT)), )
EXT_LIBS += -ljpeg
endif

ifneq ($(findstring SUPPORT_H264_DECODE, $(DEF_EXT)), )
EXT_LIBS += -lavcodec -lavutil -lswscale
endif

### Variables defined in this file
MAKE := make
MKDIR := mkdir -p


### Target program to generate
PROGRAM_NAME := app.out
PROGRAM_DIR := $(PROJ_ROOT_DIR)Bin/
PROGRAM := $(PROGRAM_DIR)$(PROGRAM_NAME)


### Release directory
BUILD_IMAGE_DIR := $(PROJ_ROOT_DIR)Platform/
RELEASE_DIR := $(PROJ_ROOT_DIR)Release/

### Firmware tool directory

BUILD_FIRMWARE_TOOL_DIR := $(PROJ_ROOT_DIR)ExtModules/ExMod_MakeFwtool/
RELEASE_FIRMWARE_TOOL_DIR := $(PROJ_ROOT_DIR)Platform/$(PLATFORM_SOC)/fw_tools/
BUILD_FIRMWARE_TOOL_NAME := mkfirmware_tool_x86

MK_RESOURCE_DIR := $(PROJ_ROOT_DIR)Platform/Resource/
MK_TOOLS_DIR := $(PROJ_ROOT_DIR)Tools/$(PLATFORM_CORP)

### Export variables
export SUPPORT_CUSTOM CUSTOM_FILE MODULE_NAME_EXT SOFTPROBE_FILE ROOTFS_CUSTOM

## Compile
export PLATFORM_CORP PLATFORM_SOC PLATFORM_xSOC CROSS_COMPILER PLATFORM_COMPILER_NICK LSP_DIR
export PLATFORM_LIB PLATFORM_INC
export AS LD CC CPP AR RANLIB NM STRIP OBJDUMP
export CCFLAGS BASE_MODCFLAGS WAR DYNAMIC ARMDEP PLAT_CCFLAGS
export CONF_EXT_LIB_PATH_ADD EXT_LIBS_ADD
export CONF_EXT_LIB_PRE_PATH CONF_EXT_LIB_PATH CONF_MID_LIB_PATH CONF_UNDER_PLAT_LIB_PATH
export EXT_LIBS SYS_LIBS

########
export MK_FILE_TOOLS MK_FILE_ROOTFS MK_FILE_FLASHMAP MK_RESOURCE_DIR MK_TOOLS_DIR
export MK_FILE_FASTBOOT MK_FILE_UBOOT MK_FILE_UBOOT_ENV MK_FILE_KERNEL MK_FILE_DTB MK_FILE_LOAD_MODULES MK_FILE_MAC
export BUILD_FIRMWARE_ROM BUILD_BIN_MODEL BUILD_BIN_MODEL_EXT

## Make and operate files
export PROJ_ROOT_DIR
export MAKE MKDIR CP

## Target
export PROGRAM_NAME PROGRAM_DIR PROGRAM

## Product
export DEVICE_MODEL MODULE_NAME MODULE_NAME_EXT PRODUCT_CLASS PRODUCT_MODEL SOC_MODEL PRODUCT_ROM MK_FWMAGIC MK_BASE64_FWMAGIC PRODUCT_NAME CP_SERIES

## Release
export RELEASE_DIR BUILD_IMAGE_DIR
