##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk
MOD_NAME := NK_Apis
##############################################


### Sub modules of this Makefile
SUB_MODULES :=


### Sub directories of source
SRC_SUB_DIRS :=
SRC_SUB_DIRS += APIS_System/src/
SRC_SUB_DIRS += APIS_Aes/src/
SRC_SUB_DIRS += APIS_Avmux/src/
SRC_SUB_DIRS += APIS_Base64/src/
SRC_SUB_DIRS += APIS_Url/src/
SRC_SUB_DIRS += APIS_BufIO/src/
SRC_SUB_DIRS += APIS_Crc/src/
SRC_SUB_DIRS += APIS_Flash/src/
SRC_SUB_DIRS += APIS_H264Utils/src/
SRC_SUB_DIRS += APIS_IniFile/src/
SRC_SUB_DIRS += APIS_Json/src/
SRC_SUB_DIRS += APIS_Log/src/
SRC_SUB_DIRS += APIS_MediaBuffer/src/
SRC_SUB_DIRS += APIS_Msg/src/
SRC_SUB_DIRS += APIS_NetTool/src/
SRC_SUB_DIRS += APIS_RingBuffer/src/
SRC_SUB_DIRS += APIS_Socket/src/
SRC_SUB_DIRS += APIS_String/src/
SRC_SUB_DIRS += APIS_Textenc/src/
SRC_SUB_DIRS += APIS_Thread/src/
SRC_SUB_DIRS += APIS_SysTool/src/
SRC_SUB_DIRS += APIS_Timer/src/
SRC_SUB_DIRS += APIS_Ntp/src/
SRC_SUB_DIRS += APIS_Compress/src/
SRC_SUB_DIRS += APIS_StreamRw/src/
SRC_SUB_DIRS += APIS_QRCode/src/
SRC_SUB_DIRS += APIS_List/src/
SRC_SUB_DIRS += APIS_G711/src/
SRC_SUB_DIRS += APIS_Bmp/src/
SRC_SUB_DIRS += APIS_SoftProbe/src/
SRC_SUB_DIRS += APIS_THDManage/src/
SRC_SUB_DIRS += APIS_Overlay/src/
ifneq ($(findstring SUPPORT_NEW_WEB, $(DEF_EXT)), )
SRC_SUB_DIRS += APIS_BackupMP4/src/
endif

### NK libs be depended on
NK_LIBS :=


### External libs be depended on
MOD_EXT_LIBS :=


### Include template
include $(PROJ_ROOT_DIR)/Mf_module_template.mk
