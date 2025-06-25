
### Firmware tools
FW_TOOLS_DIR := $(CURDIR)/
FW_TOOLS_IMAGE_DIR := $(FW_TOOLS_DIR)fw_image/
FW_TOOLS_FLASHMAP_DIR := $(FW_TOOLS_DIR)fw_flashmap/
FW_TOOLS_ROOTFS_DIR := $(FW_TOOLS_DIR)fw_rootfs/
FW_TOOLS_EXE_DIR := $(FW_TOOLS_DIR)fw_tools/
FW_TOOLS_LOCAL_DIR := $(FW_TOOLS_DIR)make_rootfs/

FW_TOOLS_ROOTFS_NAME := $(MK_FILE_ROOTFS)
FW_TOOLS_FLASHMAP_NAME := $(MK_FILE_FLASHMAP)
FW_TOOLS_EXE_NAME := $(MK_FILE_TOOLS)

MK_TEMP_IMAGE_DIR := $(FW_TOOLS_DIR)image/

MK_TOOLS_SQUASHFS_EXE := $(FW_TOOLS_EXE_DIR)mksquashfs
MK_TOOLS_JFFS2FS_EXE := $(FW_TOOLS_EXE_DIR)mkfs.jffs2

DO_SIGN = openssl dgst -sha256 -sign $(FW_TOOLS_IMAGE_DIR)prvkey4.pem $$ROM_NAME >> $$ROM_NAME &&

ROOTFS_DIR := $(FW_TOOLS_ROOTFS_DIR)rootfs/
### Image output directory
IMAGE_OUT_DIR := $(RELEASE_DIR)$(PLATFORM_CORP)/$(PLATFORM_SOC)/

### Test Version
VERSION_FILE := $(CURDIR)/../../Include/Modules/NK_Apis/APIS_Version.h
TEST_VER := $(shell grep -w "//\#define NK_TEST_FLAG" $(VERSION_FILE) > /dev/null; echo $$?)
### current version
CUR_VER := 2
ifneq ($(findstring SUPPORT_TUTK_NOP, $(DEF_EXT)), )
CUR_VER := 1
endif
SWVER_MAJ := $(shell grep -w -m $(CUR_VER) "\#define SWVER_MAJ" $(VERSION_FILE) | tail -n 1 | tr -d -c 0-9)
SWVER_MIN := $(shell grep -w -m $(CUR_VER) "\#define SWVER_MIN" $(VERSION_FILE) | tail -n 1 | tr -d -c 0-9)
SWVER_REV := $(shell grep -w -m $(CUR_VER) "\#define SWVER_REV" $(VERSION_FILE) | tail -n 1 | tr -d -c 0-9)
SWVER_ALPHA := $(shell grep -w -m $(CUR_VER) "\#define SWVER_ALPHA" $(VERSION_FILE) | tail -n 1 | tr -d -c 0-9)
### Resource directory

SIGROM_NAME=$$(echo $$ROM_NAME | sed 's/\.rom/_sig/')

.PHONY: image make_rootfs copy_ipc_bins clean_rootfs

image: clean_dir copy_ipc_bins make_rootfs
	$(MKDIR) $(IMAGE_OUT_DIR)
	$(FW_TOOLS_EXE_DIR)$(FW_TOOLS_EXE_NAME) $(FW_TOOLS_FLASHMAP_DIR)$(FW_TOOLS_FLASHMAP_NAME) $(MK_TEMP_IMAGE_DIR) $(IMAGE_OUT_DIR)
ifneq ($(findstring SUPPORT_SIGNED_ROM, $(DEF_EXT)), )
	@find $(IMAGE_OUT_DIR) -maxdepth 1 -mmin -1 -name '*_$(PRODUCT_MODEL)*.rom' | grep -v "_sig.rom" | while read ROM_NAME; do \
		mv $$(echo $$ROM_NAME | sed 's/\.rom/.bin/') $(SIGROM_NAME).bin;\
		$(DO_SIGN) mv -f $$ROM_NAME $(SIGROM_NAME).rom; done
endif

clean_dir: $(FW_TOOLS_ROOTFS_DIR)
	-rm -rf $(FW_TOOLS_ROOTFS_DIR)rootfs
	mkdir $(FW_TOOLS_ROOTFS_DIR)rootfs
	tar -xzf $(FW_TOOLS_ROOTFS_DIR)$(MK_FILE_ROOTFS) -C $(FW_TOOLS_ROOTFS_DIR)rootfs
	rm -f $(FW_TOOLS_ROOTFS_DIR)rootfs/etc/init.d/S*
	@echo "clean_dir ok!------------------------------------------------------------------------"

copy_ipc_bins: $(FW_TOOLS_ROOTFS_DIR)
	rm -rf $(MK_TEMP_IMAGE_DIR)
	$(MKDIR) $(MK_TEMP_IMAGE_DIR)
	echo $(shell date "+V$(SWVER_MAJ).$(SWVER_MIN).$(SWVER_REV).$(SWVER_ALPHA) %Y-%m-%d-%H:%M:%S") > $(ROOTFS_DIR)/usr/firmware_build
	$(FW_TOOLS_EXE_DIR)envtool/mk_env.sh $(PRODUCT_ROM) $(PRODUCT_MODEL) $(FW_TOOLS_IMAGE_DIR)$(MK_FILE_UBOOT_ENV) $(TEST_VER)
	$(CP) -p $(FW_TOOLS_IMAGE_DIR)$(MK_FILE_UBOOT) $(MK_TEMP_IMAGE_DIR)u-boot.bin
	$(CP) -p $(FW_TOOLS_IMAGE_DIR)$(MK_FILE_UBOOT_ENV).img $(MK_TEMP_IMAGE_DIR)env.img
	$(CP) -p $(FW_TOOLS_IMAGE_DIR)$(MK_FILE_KERNEL) $(MK_TEMP_IMAGE_DIR)uImage
ifneq ($(findstring SUPPORT_ONVIF, $(DEF_EXT)), )
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_onvif/* $(ROOTFS_DIR)
endif

ifneq ($(ONVIF_DIR),)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/$(ONVIF_DIR)/* $(ROOTFS_DIR)
endif

ifneq ($(findstring SUPPORT_ZWVISION, $(DEF_EXT)), )
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_zwdat/* $(ROOTFS_DIR)
endif
ifneq ($(findstring SUPPORT_KP2P, $(DEF_EXT)), )
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_kp2p/* $(ROOTFS_DIR)
endif
ifneq ($(findstring SUPPORT_LINKVISUAL, $(DEF_EXT)), )
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_linkvisual/* $(ROOTFS_DIR)
	chmod 777 $(ROOTFS_DIR)/usr/bin/IOTDaemon
	chmod 777 $(ROOTFS_DIR)/usr/bin/IOTDaemon_start.sh
endif
ifneq ($(findstring SUPPORT_AWS, $(DEF_EXT)), )
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_aws/* $(ROOTFS_DIR)
	chmod 777 $(ROOTFS_DIR)/usr/bin/IOTDaemon
	chmod 777 $(ROOTFS_DIR)/usr/bin/IOTDaemon_start.sh
endif

ifeq ($(SUPPORT_WIFI), yes)
	chmod 777 $(FW_TOOLS_DIR)make_rootfs/rootfs_wifi/ -R
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_wifi/* $(ROOTFS_DIR)
endif
ifneq ($(WIFI_ATBM), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/atbm603x_wifi_usb.ko
	$(RM) -rf $(ROOTFS_DIR)/usr/bin/atbm_iw
	$(RM) -rf $(ROOTFS_DIR)/usr/bin/atbm_iwpriv
endif
#ifeq ($(WIFI_8188TTV), yes)
#	$(RM) -rf $(ROOTFS_DIR)/usr/bin/wpa_supplicant
#	mv $(ROOTFS_DIR)/usr/bin/wpa_supplicant_rtl $(ROOTFS_DIR)/usr/bin/wpa_supplicant
#endif
ifneq ($(WIFI_8188EUS), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/8188eu.ko
endif
ifneq ($(WIFI_8188TTV), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/8188fu.ko
endif
ifneq ($(WIFI_RDA5995), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/rdawfmac.ko
endif
ifneq ($(WIFI_HI3881), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/hi3881.ko
	$(RM) -rf $(ROOTFS_DIR)/usr/bin/hi3881_fw.bin
endif
ifneq ($(WIFI_SSV6X5X), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/ssv6x5x.ko
	$(RM) -rf $(ROOTFS_DIR)/usr/sbin/ssv6x5x-wifi.cfg
endif
ifneq ($(WIFI_TXW801),yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/hgics.ko
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/hgpriv
	$(RM) -rf $(ROOTFS_DIR)/usr/bin/hgics.bin
	#$(RM) -rf $(ROOTFS_DIR)/usr/modules/firmware_class.ko
endif
ifneq ($(WIFI_AIC8800D80),yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/bin/aic8800d80
endif
ifneq ($(WIFI_AIC8800DL),yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/bin/aic8800dc
endif
ifeq ($(WIFI_AIC8800D80)$(WIFI_AIC8800DL),nono)
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/aic_load_fw.ko
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/aic8800_fdrv.ko
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/aic_btusb.ko
endif
#ifeq ($(WIFI_8188EUS)$(WIFI_8188TTV), nono)
#	$(RM) -rf $(ROOTFS_DIR)/usr/bin/hostapd_rtl
#endif
#ifeq ($(WIFI_RDA5995)$(WIFI_ATBM)$(WIFI_HI3881)$(WIFI_SSV6X5X)$(WIFI_TXW801)$(WIFI_AIC8800D80)$(WIFI_AIC8800DL), nonononononono)
#	$(RM) -rf $(ROOTFS_DIR)/usr/bin/hostapd
#endif
ifneq ($(TOOL_IPERF3), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/bin/iperf3
	$(RM) -rf $(ROOTFS_DIR)/usr/bin/hi3881_mfg_fw.bin
endif

ifeq ($(NO_WIFI_BRIDGE), yes)
	 $(RM) -rf $(ROOTFS_DIR)/usr/modules/llc.ko
	 $(RM) -rf $(ROOTFS_DIR)/usr/modules/bridge.ko
	 $(RM) -rf $(ROOTFS_DIR)/usr/modules/stp.ko
endif

ifeq ($(SUPPORT_MP3), yes)
	chmod 777 $(FW_TOOLS_DIR)make_rootfs/rootfs_mp3/ -R
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_mp3/* $(ROOTFS_DIR)
endif

ifneq ($(findstring SUPPORT_VM, $(DEF_EXT)), )
	chmod 777 $(MK_RESOURCE_DIR)rootfs_mp3_vm/ -R
	$(CP) -ap $(MK_RESOURCE_DIR)rootfs_mp3_vm/* $(ROOTFS_DIR)
endif

ifneq ($(findstring SUPPORT_QRCODE, $(DEF_EXT)), )
	find $(ROOTFS_DIR)/usr/share/mp3/ -name Restore_factory_settings* | xargs -i cp $(FW_TOOLS_DIR)make_rootfs/rootfs_mp3/usr/share/mp3/bi.aac {}
else
	#$(RM) -rf $(ROOTFS_DIR)/usr/share/mp3/qrding.aac
	$(RM) -rf $(ROOTFS_DIR)/usr/share/mp3/Button.aac
endif

ifneq ($(MP3_CHINESE), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/share/mp3/chinese
endif
ifneq ($(MP3_ENGLISH), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/share/mp3/english
endif
ifneq ($(MP3_JAPANESE), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/share/mp3/japanese
endif
ifneq ($(MP3_THAI), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/share/mp3/thai
endif
ifneq ($(MP3_VIETNAM), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/share/mp3/vietnam
endif
ifneq ($(MP3_SPANISH), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/share/mp3/spanish
endif
ifneq ($(MP3_PORTUGUESE), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/share/mp3/portuguese
endif
ifeq ($(SUPPORT_WEB), yes)
ifeq ($(WEB_SRC),)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_web/* $(ROOTFS_DIR)
else
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/$(WEB_SRC)/* $(ROOTFS_DIR)
endif
endif
ifeq ($(NO_WEB_PLUG), yes)
	$(RM) -rf $(ROOTFS_DIR)/usr/share/www/IpcOcxWebPlug.exe
endif

ifeq ($(SUPPORT_WEB_OEM), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/$(WEB_OEM_RESOURCE)/* $(ROOTFS_DIR)
endif

ifeq ($(SUPPORT_GSM), yes)
	chmod 777 $(FW_TOOLS_DIR)make_rootfs/rootfs_gsm/ -R
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_gsm/* $(ROOTFS_DIR)
else
	find $(ROOTFS_DIR)/usr/share/mp3/ -name Gsm_* |xargs -i rm -rf {}
endif
	$(RM) -rf $(ROOTFS_DIR)/usr/bin/wpa_supplicant_rtl
	$(CP) -p $(PROJ_ROOT_DIR)Bin/$(PROGRAM_NAME) $(ROOTFS_DIR)usr/bin/
	chmod 777 $(FW_TOOLS_DIR)make_rootfs/rootfs_system/ -R
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_system/* $(ROOTFS_DIR)

ifeq ($(TEST_VER), 0)
	@echo -e "\033[42m ====== Release Version ====== \033[0m"
else
	@echo -e "\033[42m ====== TEST Version  ====== \033[0m"
	@echo "root:c9uBYI0IwZ/rg:0:0:root:/:/bin/sh" > $(ROOTFS_DIR)/usr/passwd
endif

#
ifeq ($(findstring SUPPORT_WATERMARK, $(DEF_EXT)), )
	rm -rf $(ROOTFS_DIR)/usr/local/WaterMark/
endif

ifneq ($(findstring TELNET_OPEN, $(DEF_EXT)), )
ifneq ($(PASSWD_FILE),)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/$(PASSWD_FILE) $(ROOTFS_DIR)/usr/passwd
endif
endif

ifneq ($(findstring SUPPORT_LINKVISUAL, $(DEF_EXT)), )
	#$(RM) -rf $(ROOTFS_DIR)/usr/share/mp3/english
	#$(RM) -rf $(ROOTFS_DIR)/usr/share/mp3/japanese
	$(RM) -rf $(ROOTFS_DIR)/usr/bin/wpa_passphrase
endif

ifeq ($(WIFI_SSV6X5X)$(WIFI_TXW801)$(WIFI_AIC8800D80), nonono)
#	$(RM) -rf $(ROOTFS_DIR)/usr/modules/mac80211.ko
endif

#ipv6 
ifeq ($(findstring SUPPORT_IPV6, $(DEF_EXT)), )
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/ipv6.ko
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/xfrm6_mode_beet.ko
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/xfrm6_mode_transport.ko
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/xfrm6_mode_tunnel.ko
endif

ifeq ($(SUPPORT_NFS), no)
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/nfs.ko
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/sunrpc.ko
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/grace.ko
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/lockd.ko
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/nfsv2.ko
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/nfsv3.ko
endif
ifeq ($(SUPPORT_CUSTOM), yes)
	$(CP) -ap $(CUSTOM_FILE) $(ROOTFS_DIR)/usr/local/custom.json
endif

ifneq ($(findstring SUPPORT_SOFTPROBE, $(DEF_EXT)), )
	$(CP) -ap $(SOFTPROBE_FILE) $(ROOTFS_DIR)/usr/local/softprobe.json
endif

ifeq ($(SUPPORT_HG), yes)
	 $(RM) -rf $(ROOTFS_DIR)/usr/share/mp3/ding
	 mv $(ROOTFS_DIR)/usr/share/mp3/HG_ding $(ROOTFS_DIR)/usr/share/mp3/ding
endif
	 $(RM) -rf $(ROOTFS_DIR)/usr/share/mp3/HG_ding

ifneq ($(findstring SUPPORT_AK_SVP2, $(DEF_EXT)), )
ifneq ($(findstring SUPPORT_640DET_MODULE, $(DEF_EXT)), )
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/model_0x0A00000B.bin
else
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/model_0x0A00000A.bin
endif
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/dt320_param.bin
else
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/model_0x0A00000A.bin
	$(RM) -rf $(ROOTFS_DIR)/usr/modules/model_0x0A00000B.bin
endif

ifneq ($(findstring SUPPORT_JFSDK, $(DEF_EXT)), )
	echo "Build - JFSDK"
else
	rm -rf $(ROOTFS_DIR)/usr/bin/partprobe
endif

ifeq ($(shell ls $(PROJ_ROOT_DIR)$(CONF_EXT_LIB_PATH) | grep ".so" > /dev/null; echo $$?), 0)
	$(CP) -dv $(PROJ_ROOT_DIR)$(CONF_EXT_LIB_PATH)/*.so* $(ROOTFS_DIR)/usr/lib
endif

ifeq ($(shell ls $(PROJ_ROOT_DIR)$(CONF_UNDER_PLAT_LIB_PATH)Lib | grep ".so" > /dev/null; echo $$?), 0)
	$(CP) -dv $(PROJ_ROOT_DIR)$(CONF_UNDER_PLAT_LIB_PATH)Lib/*.so $(ROOTFS_DIR)/usr/lib
endif

	#log
	$(RM) -rf $(ROOTFS_DIR)/usr/lib/libwolfssl.so.18
	$(RM) -rf $(ROOTFS_DIR)/usr/lib/libwolfssl.so
	$(RM) -rf $(ROOTFS_DIR)/usr/bin/hostapd_rtl
	$(RM) -rf $(ROOTFS_DIR)/usr/local/rsa_private_key.pem

ifeq ($(findstring SUPPORT_QRCODE, $(DEF_EXT)), )
	$(RM) -rf $(ROOTFS_DIR)/usr/lib/libiconv.so*
endif

	$(RM) -rf $(ROOTFS_DIR)/usr/modules/sensor*
	$(RM) -rf $(ROOTFS_DIR)/usr/local/0x*
ifeq ($(SENSOR_GC4653), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_gc4653.ko $(ROOTFS_DIR)/usr/modules/sensor_gc4653.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x4653.conf $(ROOTFS_DIR)/usr/local/0x4653.conf
endif
#ifeq ($(SENSOR_MIS2006), yes)
#	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_mis2006.ko $(ROOTFS_DIR)/usr/modules/sensor_mis2006.ko
#	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x2006.conf $(ROOTFS_DIR)/usr/local/0x2006.conf
#endif
#ifeq ($(SENSOR_SC223A), yes)
#	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_sc223a.ko $(ROOTFS_DIR)/usr/modules/sensor_sc223a.ko
#	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x223a.conf $(ROOTFS_DIR)/usr/local/0x223a.conf
#endif
ifeq ($(SENSOR_SC2331), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_sc2331.ko $(ROOTFS_DIR)/usr/modules/sensor_sc2331.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x2331.conf $(ROOTFS_DIR)/usr/local/0x2331.conf
endif
ifeq ($(SENSOR_SC2336), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_sc2336.ko $(ROOTFS_DIR)/usr/modules/sensor_sc2336.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x2336.conf $(ROOTFS_DIR)/usr/local/0x2336.conf
endif
ifeq ($(SENSOR_SC3336), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_sc3336.ko $(ROOTFS_DIR)/usr/modules/sensor_sc3336.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x3336.conf $(ROOTFS_DIR)/usr/local/0x3336.conf
endif
ifeq ($(SENSOR_SC401AI), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_sc401ai.ko $(ROOTFS_DIR)/usr/modules/sensor_sc401ai.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0xcd2e.conf $(ROOTFS_DIR)/usr/local/0xcd2e.conf
endif
#ifeq ($(SENSOR_SC501AI), yes)
#	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_sc501ai.ko $(ROOTFS_DIR)/usr/modules/sensor_sc501ai.ko
#endif

#
ifneq ($(findstring SUPPORT_DOUBLE_VICHN, $(DEF_EXT)), )
#
ifeq ($(SENSOR_GC3003), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_gc3003.ko $(ROOTFS_DIR)/usr/modules/sensor_gc3003.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x3003_dual.conf $(ROOTFS_DIR)/usr/local/0x3003.conf
endif
ifeq ($(SENSOR_MIS2008), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_mis2008.ko $(ROOTFS_DIR)/usr/modules/sensor_mis2008.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x2008_dual.conf $(ROOTFS_DIR)/usr/local/0x2008.conf
endif
#01N2009
ifeq ($(SENSOR_GC2063), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_gc2063.ko $(ROOTFS_DIR)/usr/modules/sensor_gc2063.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x2063_dual.conf $(ROOTFS_DIR)/usr/local/0x2063.conf
endif
ifeq ($(SENSOR_SC1346), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_sc1346.ko $(ROOTFS_DIR)/usr/modules/sensor_sc1346.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x1346_dual.conf $(ROOTFS_DIR)/usr/local/0x1346.conf
endif
ifeq ($(SENSOR_SC223AP), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_sc223ap.ko $(ROOTFS_DIR)/usr/modules/sensor_sc223ap.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0xf223_dual.conf $(ROOTFS_DIR)/usr/local/0xf223.conf
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0xf223_1_dual.conf $(ROOTFS_DIR)/usr/local/0xf223_1.conf
endif
ifeq ($(SENSOR_SC2336P), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_sc2336p.ko $(ROOTFS_DIR)/usr/modules/sensor_sc2336p.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x23360f_dual.conf $(ROOTFS_DIR)/usr/local/0x23360f.conf
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x23360f_1_dual.conf $(ROOTFS_DIR)/usr/local/0x23360f_1.conf
endif
ifeq ($(SENSOR_SC200AI), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_sc200ai.ko $(ROOTFS_DIR)/usr/modules/sensor_sc200ai.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x200a_dual.conf $(ROOTFS_DIR)/usr/local/0x200a.conf
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x200a_1_dual.conf $(ROOTFS_DIR)/usr/local/0x200a_1.conf
endif
#
else
ifeq ($(SENSOR_GC3003), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_gc3003.ko $(ROOTFS_DIR)/usr/modules/sensor_gc3003.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x3003.conf $(ROOTFS_DIR)/usr/local/0x3003.conf
endif
ifeq ($(SENSOR_MIS2008), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_mis2008.ko $(ROOTFS_DIR)/usr/modules/sensor_mis2008.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x2008.conf $(ROOTFS_DIR)/usr/local/0x2008.conf
ifeq ($(SUPPORT_15FPS), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x2008_15fps.conf $(ROOTFS_DIR)/usr/local/0x2008.conf
endif
endif
ifeq ($(SENSOR_MIS2009), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_mis2009.ko $(ROOTFS_DIR)/usr/modules/sensor_mis2009.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x2009.conf $(ROOTFS_DIR)/usr/local/0x2009.conf
endif
#ifeq ($(SENSOR_GC2063), yes)
#	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_gc2063.ko $(ROOTFS_DIR)/usr/modules/sensor_gc2063.ko
#	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x2063.conf $(ROOTFS_DIR)/usr/local/0x2063.conf
#endif
ifeq ($(SENSOR_SC1346), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_sc1346.ko $(ROOTFS_DIR)/usr/modules/sensor_sc1346.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x1346.conf $(ROOTFS_DIR)/usr/local/0x1346.conf
endif
ifeq ($(SENSOR_SC223AP), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_sc223ap.ko $(ROOTFS_DIR)/usr/modules/sensor_sc223ap.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0xf223.conf $(ROOTFS_DIR)/usr/local/0xf223.conf
endif
ifeq ($(SENSOR_SC2336P), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_sc2336p.ko $(ROOTFS_DIR)/usr/modules/sensor_sc2336p.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x23360f.conf $(ROOTFS_DIR)/usr/local/0x23360f.conf
endif

ifeq ($(SENSOR_SC200AI), yes)
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/modules/sensor_sc200ai.ko $(ROOTFS_DIR)/usr/modules/sensor_sc200ai.ko
	$(CP) -ap $(FW_TOOLS_DIR)make_rootfs/rootfs_sensor/usr/local/0x200a.conf $(ROOTFS_DIR)/usr/local/0x200a.conf
endif
endif
	rm -rf $(ROOTFS_DIR)/usr/local/metadata/
	mkdir $(ROOTFS_DIR)/usr/local/metadata/
	$(CP) -ap $(METADATA_TEMPLATE_PATH)/$(METADATA_TEMPLATE_FILE) $(ROOTFS_DIR)/usr/local/metadata/$(METADATA_TEMPLATE_DEFAULT)
	$(CP) -ap $(METADATA_TEMPLATE_PATH)/$(METADATA_PRODUCT_FILE) $(ROOTFS_DIR)/usr/local/metadata/$(METADATA_PRODUCT_DEFAULT)
	$(CP) -ap $(METADATA_TEMPLATE_PATH)/$(METADATA_PROPERTY_FILE) $(ROOTFS_DIR)/usr/local/metadata/$(METADATA_PROPERTY_DEFAULT)
	$(CP) -ap $(METADATA_TEMPLATE_PATH)/$(METADATA_ODM_FILE) $(ROOTFS_DIR)/usr/local/metadata/$(METADATA_ODM_DEFAULT)

	$(CP) -ap $(MK_RESOURCE_DIR)/rootfs_system/usr/* $(ROOTFS_DIR)/usr/
ifneq ($(ROOTFS_CUSTOM),)
	$(CP) -ap $(MK_RESOURCE_DIR)/$(ROOTFS_CUSTOM)/* $(ROOTFS_DIR)/
endif

	@echo "copy_ipc_bins ok!------------------------------------------------------------------------"
make_rootfs:
	$(MKDIR) tmpfs
	cp -af $(FW_TOOLS_ROOTFS_DIR)rootfs/* tmpfs
	rm -rf tmpfs/usr/* tmpfs/etc/jffs2/*

ifneq ($(findstring SUPPORT_UPGRADE_BACKUP, $(DEF_EXT)), )
	cp -av $(FW_TOOLS_IMAGE_DIR)rc.local_16m_backupFlash tmpfs/etc/init.d/rc.local
	chmod +x tmpfs/etc/init.d/rc.local
	mv $(FW_TOOLS_ROOTFS_DIR)rootfs/usr/bin/awk tmpfs/bin/awk
endif
ifneq ($(findstring SUPPORT_VM, $(DEF_EXT)), )
	$(MK_TOOLS_JFFS2FS_EXE) -d $(FW_TOOLS_LOCAL_DIR)rootfs_custom -s 256 -e 4096 -m none -o $(MK_TEMP_IMAGE_DIR)custom.jffs2
endif
	$(MK_TOOLS_JFFS2FS_EXE) -d $(FW_TOOLS_ROOTFS_DIR)rootfs/etc/jffs2 -s 0x100 -e 0x10000 -m none -o $(MK_TEMP_IMAGE_DIR)usr.jffs2
#	$(MK_TOOLS_SQUASHFS_EXE) tmpfs/ $(MK_TEMP_IMAGE_DIR)root.sqsh4 -noappend -comp xz

ifneq ($(findstring SUPPORT_VM, $(DEF_EXT)), )
	cp $(FW_TOOLS_IMAGE_DIR)vm_rootfs.cpio.uboot.bin $(MK_TEMP_IMAGE_DIR)root.sqsh4
else
	cp $(FW_TOOLS_IMAGE_DIR)rootfs.cpio.uboot.bin $(MK_TEMP_IMAGE_DIR)root.sqsh4
endif

ifneq ($(findstring SUPPORT_SQUASHFS_PARAM_LIMIT_MEM, $(DEF_EXT)), )
	$(MK_TOOLS_SQUASHFS_EXE) $(FW_TOOLS_ROOTFS_DIR)rootfs/usr $(MK_TEMP_IMAGE_DIR)usr.sqsh4 -noappend -comp xz
else
	$(MK_TOOLS_SQUASHFS_EXE) $(FW_TOOLS_ROOTFS_DIR)rootfs/usr $(MK_TEMP_IMAGE_DIR)usr.sqsh4 -noappend -b 512k -comp xz
endif
ifneq ($(findstring SUPPORT_SIGNED_ROM, $(DEF_EXT)), )
	openssl dgst -sha256 -sign $(FW_TOOLS_IMAGE_DIR)prvkey4.pem -out $(MK_TEMP_IMAGE_DIR)usr.sig $(MK_TEMP_IMAGE_DIR)usr.sqsh4
	wc $(MK_TEMP_IMAGE_DIR)usr.sqsh4 -c | awk '{print $$1}' >> $(MK_TEMP_IMAGE_DIR)usr.sig
endif
	cp -av $(MK_TEMP_IMAGE_DIR)*  $(MK_TOOLS_DIR)/
	-rm -rf tmpfs
	@echo "make_rootfs ok!------------------------------------------------------------------------"
clean_rootfs:
	-rm -rf $(FW_TOOLS_ROOTFS_DIR)rootfs
	-rm -rf $(FW_TOOLS_DIR)image/*
#	tar -xvzf $(FW_TOOLS_DIR)make_rootfs.tar -C $(FW_TOOLS_DIR)
	@echo "clean_rootfs ok!------------------------------------------------------------------------"
