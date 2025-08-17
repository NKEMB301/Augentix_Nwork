##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk

MOD_NAME := NK_NetWork
##############################################


### Sub modules of this Makefile
SUB_MODULES :=

#SUB_MODULES += NET_XSDK/XSDK_Rtmp

### Sub directories of source
SRC_SUB_DIRS :=
SRC_SUB_DIRS += NET_Basic/NET_Dhcp/src/
SRC_SUB_DIRS += NET_Basic/NET_Utils/src/
SRC_SUB_DIRS += NET_Basic/NET_Wpa/src/
SRC_SUB_DIRS += NET_Basic/NET_Wpa/src/wpa/
SRC_SUB_DIRS += NET_Basic/NET_Arp/src/

ifeq ($(findstring SUPPORT_WIRED, $(DEF_EXT)), )
SRC_SUB_DIRS += NET_Wifi/wifi_dev/
SRC_SUB_DIRS += NET_Wifi/wifi_smalink/
SRC_SUB_DIRS += NET_Wifi/wifi_test/
SRC_SUB_DIRS += NET_Wifi/wifi_mang/
SRC_SUB_DIRS += NET_Wifi/wifi_selfCheck/
SRC_SUB_DIRS += NET_Wifi/wifi_modeCheck/
SRC_SUB_DIRS += NET_Wifi/wifi_wirelessMatch/
endif

ifneq ($(findstring SUPPORT_GSM, $(DEF_EXT)), )
SRC_SUB_DIRS += NET_Gsm/Gsm_manager/
SRC_SUB_DIRS += NET_Gsm/Gsm_serial/
SRC_SUB_DIRS += NET_Gsm/Gsm_icmp/
endif

ifneq ($(findstring SUPPORT_CONSUMER, $(DEF_EXT)), )
SRC_SUB_DIRS += NET_Match
SRC_SUB_DIRS += NET_Basic/NET_Curl/src/
endif

SRC_SUB_DIRS += NET_Callback/
SRC_SUB_DIRS += NET_Cgi/
SRC_SUB_DIRS += NET_Isp/
SRC_SUB_DIRS += NET_Network/
SRC_SUB_DIRS += NET_XApi/
#SRC_SUB_DIRS += NET_P2P/Goodle/

ifneq ($(findstring SUPPORT_N1_DEVICEV2, $(DEF_EXT)), )
### N1V2
SRC_SUB_DIRS += NET_XSDK/XSDK_N1V2
else ifneq ($(findstring SUPPORT_N1, $(DEF_EXT)), )
### N1
SRC_SUB_DIRS += NET_XSDK/XSDK_N1
endif

### ONVIF
ifneq ($(findstring SUPPORT_ONVIF, $(DEF_EXT)), )
SRC_SUB_DIRS += NET_XSDK/XSDK_Onvif
SRC_SUB_DIRS += NET_XSDK/XSDK_Rtsp
endif

### Rtsp
ifneq ($(findstring SUPPORT_RTSP, $(DEF_EXT)), )
SRC_SUB_DIRS += NET_XSDK/XSDK_Rtsp
endif

### Rtmp
SRC_SUB_DIRS += NET_XSDK/
SRC_SUB_DIRS += NET_XSDK/NET_XSDK/

### Ftp client
SRC_SUB_DIRS += NET_FtpClient/
SRC_SUB_DIRS += NET_FtpClient/Ftp_Client_curl

### NET_isSame: comparison helpers
SRC_SUB_DIRS += NET_isSame/

### NK libs be depended on
NK_LIBS :=
NK_LIBS += libNK_Apis.a

### External libs be depended on
MOD_EXT_LIBS :=

### Add local include path for comparison headers
CFLAGS += -I$(CURDIR)/NET_isSame

### Include template
include $(PROJ_ROOT_DIR)/Mf_module_template.mk
