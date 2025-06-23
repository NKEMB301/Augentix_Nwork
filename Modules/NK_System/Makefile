##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk
MOD_NAME := NK_System
##############################################

SRC_SUB_DIRS += Sys_Info/

### NK libs be depended on
NK_LIBS :=
NK_LIBS += libNK_Apis.a


### External libs be depended on
MOD_EXT_LIBS :=


### Include template
include $(PROJ_ROOT_DIR)/Mf_module_template.mk
