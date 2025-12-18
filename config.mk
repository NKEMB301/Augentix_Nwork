##############################################################################
# Automatically generated configuration file, please don't edit
##############################################################################
#platform are follow: X86, ,hi3518 , Ak3918V330

PLATFORM := AUGENTIX

############################################
CROSS_COMPILER = /home/vmukti/Toolchain/arm-augentix-linux-uclibcgnueabihf/bin/arm-augentix-linux-uclibcgnueabihf-
PLATFORM_COMPILER_NICK = arm_augentix
LSP_DIR =
PLATFORM_CORP := Augentix
##################hc1705#####################
PLATFORM_SOC := hc1705k

#######################
MK_FILE_FLASHMAP = hc1705_16m_sign_vm.ini
MK_FILE_TOOLS = mkfirmware_tool_x86
MK_FILE_ROOTFS = rootfs.tar.gz
MK_FILE_UBOOT := vm_boot_flash.bin
MK_FILE_UBOOT_ENV := uboot_env_hc1705_16m
MK_FILE_KERNEL := vm_fitImage.bin
############################################

####################################
DEF_EXT += -DSUPPORT_ONVIF
DEF_EXT += -DSUPPORT_N1
DEF_EXT += -DSUPPORT_RTMP
DEF_EXT += -DSUPPORT_QRCODE

############################################

####################################
SUPPORT_WIFI := yes
SUPPORT_MP3 := yes
SUPPORT_WEB := no
SUPPORT_GSM := yes
SUPPORT_NFS := no

WIFI_8188TTV := yes
WIFI_8188EUS := no
WIFI_ATBM := no
WIFI_RDA5995 := no
WIFI_HI3881 := no
WIFI_SSV6X5X := no
WIFI_AIC8800DL := no
WIFI_AIC8800D80 := no

TOOL_IPERF3 := no
MP3_CHINESE := no
MP3_ENGLISH := yes
MP3_JAPANESE := no
############################################

####################################################
###telnet,PASSWD_FILE
#PASSWD_FILE := oem_passwd/etc/passwd
#export PASSWD_FILE

###[yes:no]
SUPPORT_CUSTOM := no
CUSTOM_FILE :=
METADATA_ODM_FILE := odm_C3_Y_D_VM.json

###key
ifneq ($(findstring SUPPORT_SOFTPROBE, $(DEF_EXT)), )
SOFTPROBE_FILE := $(PROJ_ROOT_DIR)/Custom/SoftProbe.json
endif

###rom
BUILD_FIRMWARE_ROM := TRUE

PLATFORM_LIB :=
PLATFORM_INC :=
PLAT_CCFLAGS := -Wno-stringop-truncation -Wno-stringop-overflow -Wno-format-truncation -Wno-restrict -Wno-return-type \
		-Wno-nonnull -Wno-array-bounds -Wno-sizeof-pointer-memaccess -z noexecstack

################################
DEVICE_MODEL := HC1705K
MODULE_NAME := AD
MODULE_SUFFIX := D
PRODUCT_CLASS := HC1705K
PRODUCT_MODEL := 578021
ENABLE_E2PROM := TRUE
SOC_MODEL := HC1705K
PRODUCT_ROM := HC1705K
MK_FWMAGIC := "HC1705K_C3_VM"
MK_BASE64_FWMAGIC := "SEMxNzA1S19DM19WTQ0K"
BUILD_BIN_MODEL := AD-90ARWFBDP
BUILD_ROM_MODEL := AD-90ARWFBDP
# BUILD_BIN_MODEL_EXT := AD-90ARWFBDP_UN
DEF_EXT += "-DSUPPORT_CONSUMER"
DEF_EXT += "-DSUPPORT_AAC_DECODE"
DEF_EXT += "-DBUILD_EXT_BIN"
DEF_EXT += "-DSUPPORT_AAC_DECODE"
DEF_EXT += "-DSUPPORT_AES_ENCRYPT"
DEF_EXT += "-DTELNET_OPEN"
DEF_EXT += "-DSUPPORT_JFSDK"
DEF_EXT += "-DSUPPORT_RECORD_TZ"
DEF_EXT += "-DSUPPORT_KSECUREDAT"
DEF_EXT += "-DSUPPORT_VM"
DEF_EXT += "-DSUPPORT_SIGNED_ROM"
DEF_EXT += "-DSUPPORT_CUSTOM_RAND"
DEF_EXT += "-DSUPPORT_N1_HTTPS"
DEF_EXT += "-DSUPPORT_ENCRYPT_CHIP"
# DEF_EXT += "-DSUPPORT_SQ7131"
DEF_EXT += "-DSUPPORT_SQUASHFS_PARAM_LIMIT_MEM"
DEF_EXT += "-DSUPPORT_TD"
# DEF_EXT += "-DSHOW_CRYPTO_LOGS"
DEF_EXT += "-DSUPPORT_NEW_WEB"

DEF_EXT += "-DSUPPORT_JFSDK_RECORD_ENCRYPT"
DEF_EXT += "-DSUPPORT_RECORD_ENCRYPTION"
DEF_EXT += "-DTF_RECORD_PASSWORD=\"123456\""

############################################

PROGRAM_NAME := app.out
include $(PROJ_ROOT_DIR)/config_template.mk
