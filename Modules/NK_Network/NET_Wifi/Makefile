##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../../
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk
MOD_NAME := NET_Wifi
##############################################


### Sub modules of this Makefile
SUB_MODULES :=


### Sub directories of source
SRC_SUB_DIRS := 
SRC_SUB_DIRS += wifi_dev/
SRC_SUB_DIRS += wifi_smalink/
SRC_SUB_DIRS += wifi_test/
SRC_SUB_DIRS +=  wifi_mang/
SRC_SUB_DIRS +=  wifi_selfCheck/
SRC_SUB_DIRS +=  wifi_modeCheck/
SRC_SUB_DIRS +=  wifi_wirelessMatch/
### NK libs be depended on
NK_LIBS := libNK_Apis.a


### External libs be depended on
MOD_EXT_LIBS :=


### Include template
include $(PROJ_ROOT_DIR)/Mf_module_template.mk
