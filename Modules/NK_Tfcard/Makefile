##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk
MOD_NAME := NK_Tfcard
##############################################


### Sub modules of this Makefile
###SUB_MODULES :=


### Sub directories of source
SRC_SUB_DIRS :=
SRC_SUB_DIRS += libmpeg/
SRC_SUB_DIRS += libMp4/
SRC_SUB_DIRS += libTfcard/
SRC_SUB_DIRS += libJfsdk/

### NK libs be depended on
NK_LIBS :=
NK_LIBS += libNK_Apis.a


### External libs be depended on
MOD_EXT_LIBS :=


### Include template
include $(PROJ_ROOT_DIR)/Mf_module_template.mk
