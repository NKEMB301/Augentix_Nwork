##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk 
MOD_NAME := NK_Platform
##############################################
FHV200CAP_PLATFORM := FH865X FH8852V201L
FHV300CAP_PLATFORM := FH8862 FH885XV310
AKV100CAP_PLATFORM := ak3918ev300l ak3918av100_fast

ifneq ($(findstring $(PLATFORM_SOC), $(FHV300CAP_PLATFORM)), )
PLATFORM_SOC = FH8862
endif

ifneq ($(findstring $(PLATFORM_SOC), $(FHV200CAP_PLATFORM)), )
PLATFORM_SOC = FH885XV200
endif

ifneq ($(findstring $(PLATFORM_SOC), $(AKV100CAP_PLATFORM)), )
PLATFORM_SOC = ak3918av100
endif

#ANYKA_OLD_PLATFORM := FH8856 ak3918v300 ak3918v200
ANYKA_OLD_PLATFORM := ak3918v300 ak3918v200

GENERIC_PTZ := FH885XV200 GK7205V200 FH8862 FH885XV310 hc1705 hc1705k
GENERIC_MT := FH885XV200 GK7205V200 ak3918av100 FH8862 FH885XV310 ak3918v200 hc1705 hc1705k

### Sub modules of this Makefile
SUB_MODULES :=


### Sub directories of source
SRC_SUB_DIRS :=
SRC_SUB_DIRS += APIS_Video/
SRC_SUB_DIRS += APIS_Video/VIDEO_$(PLATFORM_CORP)_$(PLATFORM_SOC)/
SRC_SUB_DIRS += APIS_Video/VIDEO_$(PLATFORM_CORP)_$(PLATFORM_SOC)/sensor/
SRC_SUB_DIRS += APIS_Video/VIDEO_$(PLATFORM_CORP)_$(PLATFORM_SOC)/sensor/sc2336/
SRC_SUB_DIRS += APIS_Rtc/
SRC_SUB_DIRS += APIS_Rtc/RTC_$(PLATFORM_CORP)
SRC_SUB_DIRS += APIS_Gpio/
ifneq ($(findstring $(PLATFORM_SOC), $(ANYKA_OLD_PLATFORM)), )
SRC_SUB_DIRS += APIS_Gpio/GPIO_$(PLATFORM_CORP)/
else
SRC_SUB_DIRS += APIS_Gpio/GPIO_$(PLATFORM_CORP)_$(PLATFORM_SOC)/
endif
SRC_SUB_DIRS += APIS_Watchdog/
SRC_SUB_DIRS += APIS_Watchdog/WTG_$(PLATFORM_CORP)_$(PLATFORM_SOC)/
SRC_SUB_DIRS += APIS_Audio/
ifneq ($(findstring $(PLATFORM_SOC), $(ANYKA_OLD_PLATFORM)), )
SRC_SUB_DIRS += APIS_Audio/AIAO_$(PLATFORM_CORP)/
else
SRC_SUB_DIRS += APIS_Audio/AIAO_$(PLATFORM_CORP)_$(PLATFORM_SOC)/
endif
SRC_SUB_DIRS += APIS_I2c/
SRC_SUB_DIRS += APIS_I2c/I2C_$(PLATFORM_CORP)

SRC_SUB_DIRS += APIS_Light/

SRC_SUB_DIRS += APIS_Auth/
SRC_SUB_DIRS += APIS_Auth/AUTH_$(PLATFORM_CORP)/

SRC_SUB_DIRS += APIS_Lens/

SRC_SUB_DIRS += APIS_Ptz/
SRC_SUB_DIRS += APIS_Ptz/PTZ_Uart/
ifneq ($(findstring $(PLATFORM_SOC), $(GENERIC_PTZ)), )
SRC_SUB_DIRS += APIS_Ptz/PTZ_Generic/
else
SRC_SUB_DIRS += APIS_Ptz/PTZ_$(PLATFORM_CORP)_$(PLATFORM_SOC)/
endif

ifneq ($(findstring $(PLATFORM_SOC), $(GENERIC_MT)), )
SRC_SUB_DIRS += APIS_Ptz/PTZ_MT/
endif

SRC_SUB_DIRS += APIS_Upgrade/
ifneq ($(findstring $(PLATFORM_SOC), $(ANYKA_OLD_PLATFORM)), )
SRC_SUB_DIRS += APIS_Upgrade/Upgrade_$(PLATFORM_CORP)/
else
SRC_SUB_DIRS += APIS_Upgrade/Upgrade_$(PLATFORM_CORP)_$(PLATFORM_SOC)/
endif

SRC_SUB_DIRS += APIS_PlatSystem/
ifneq ($(findstring $(PLATFORM_SOC), $(ANYKA_OLD_PLATFORM)), )
SRC_SUB_DIRS += APIS_PlatSystem/PlatSystem_$(PLATFORM_CORP)/
else
SRC_SUB_DIRS += APIS_PlatSystem/PlatSystem_$(PLATFORM_CORP)_$(PLATFORM_SOC)/
endif

SRC_SUB_DIRS += APIS_Player/

ifneq ($(wildcard APIS_LCD/LCD_$(PLATFORM_SOC)/*), )
SRC_SUB_DIRS += APIS_LCD/LCD_$(PLATFORM_SOC)/
else
SRC_SUB_DIRS += APIS_LCD/
endif

SRC_SUB_DIRS += APIS_Decode/
SRC_SUB_DIRS += APIS_Decode/Decode_Generic/

SRC_SUB_DIRS += APIS_AVOutput/


### NK libs be depended on
NK_LIBS :=
NK_LIBS += libNK_Apis.a


### External libs be depended on
MOD_EXT_LIBS :=


### Extra include path
CCFLAGS += -IAPIS_Decode/Decode_Generic/include


### Include template
include $(PROJ_ROOT_DIR)/Mf_module_template.mk
