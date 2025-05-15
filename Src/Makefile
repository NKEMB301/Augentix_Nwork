### Sub modules of this Makefile
SUB_MODULES :=


### Sub directories of source
SRC_SUB_DIRS :=


### NK libs be depended on
NK_LIBS :=
NK_LIBS += NK_Config
NK_LIBS += NK_System
NK_LIBS += NK_Dispatch
NK_LIBS += NK_Platform
NK_LIBS += NK_Users
NK_LIBS += NK_Message
NK_LIBS += NK_RegSdk
NK_LIBS += NK_Network
NK_LIBS += NK_Tfcard
NK_LIBS += NK_Tftool
NK_LIBS += NK_Alarm
NK_LIBS += NK_Apis
NK_LIBS += NK_Metadata
NK_LIBS += NK_Video_Detection

NK_LIBS := $(patsubst %,lib%.a,$(NK_LIBS))


### External libs be depended on
MOD_EXT_LIBS :=


### Library and source to build target

## Sub module lib
SUB_MODULE_LIB := $(patsubst %,-l%,$(SUB_MODULES))
SUB_MODULE_LINK_PATH := $(patsubst %,-L./%/out_lib/,$(SUB_MODULES))
SUB_MODULE_LIB_A := $(patsubst %,./%/out_lib/*.a,$(SUB_MODULES))

## Module source
MOD_OBJ_BASE_DIR := ./out_obj/
MOD_OBJ_DIRS := $(MOD_OBJ_BASE_DIR)
MOD_OBJ_DIRS += $(patsubst %,$(MOD_OBJ_BASE_DIR)%/,$(SRC_SUB_DIRS))

MOD_SRCS := $(wildcard *.c)
MOD_SRCS += $(foreach dir,$(SRC_SUB_DIRS),$(wildcard $(dir)*.c))
MOD_OBJS := $(patsubst %.c,$(MOD_OBJ_BASE_DIR)%.o,$(MOD_SRCS))

## NK libs compiled from source
MID_LIB_PATH := $(PROJ_ROOT_DIR)$(CONF_MID_LIB_PATH)Lib/
MID_INC_PATH := $(PROJ_ROOT_DIR)$(CONF_MID_LIB_PATH)Include/
LINK_NK_LIBS := $(patsubst %,$(MID_LIB_PATH)%,$(NK_LIBS))

## External libs of project
EXT_LIB_PATH := $(PROJ_ROOT_DIR)$(CONF_EXT_LIB_PATH)
EXT_INC_PATH := $(PROJ_ROOT_DIR)$(CONF_EXT_LIB_PRE_PATH)Include/
LINK_EXT_LIB_INC := -I$(EXT_INC_PATH)
LINK_EXT_LIBS := -L$(EXT_LIB_PATH) $(EXT_LIBS)
LINK_EXT_LIBS_ADD := $(CONF_EXT_LIB_PATH_ADD) $(EXT_LIBS_ADD)
LINK_SYS_LIBS := $(SYS_LIBS)

## Platform libs
UNDER_PLAT_LIB_PATH := $(PROJ_ROOT_DIR)$(CONF_UNDER_PLAT_LIB_PATH)Lib/
UNDER_PLAT_INC_PATH := $(PROJ_ROOT_DIR)$(CONF_UNDER_PLAT_LIB_PATH)Include/
LINK_UNDER_PLAT_LIB_INC := -I$(UNDER_PLAT_INC_PATH)
LINK_UNDER_PLAT_LIBS := -L$(UNDER_PLAT_LIB_PATH) $(PLATFORM_LIB)

## Header
PROJ_INC = $(PROJ_ROOT_DIR)Include
MOD_LINK_INC = -I./ -I./include -I$(PROJ_INC) $(LINK_EXT_LIB_INC) $(LINK_UNDER_PLAT_LIB_INC) $(PLATFORM_INC)

CCFLAGS += $(PLAT_CCFLAGS)

### Build rules
.PHONY: target_program clean

all: target_program

target_program: $(PROGRAM) ${PROGRAM}_nostrip

$(PROGRAM) ${PROGRAM}_nostrip: $(MOD_OBJ_DIRS) $(MOD_OBJS) ${LINK_NK_LIBS}
	$(CC) $(CCFLAGS) -o ${PROGRAM}_nostrip \
		-Xlinker "-(" ${MOD_OBJS} ${LINK_NK_LIBS} ${LINK_EXT_LIBS} ${LINK_EXT_LIBS_ADD} -Xlinker "-)"\
		$(LINK_UNDER_PLAT_LIBS) ${LINK_SYS_LIBS}
	$(CP) ${PROGRAM}_nostrip $(PROGRAM)
	$(STRIP) $(PROGRAM)

$(MOD_OBJ_BASE_DIR)%.o: %.c
	$(CC) $(CCFLAGS) -fPIC $(MOD_LINK_INC) -rdynamic -c $< -o $@

$(MOD_OBJ_DIRS):
	$(MKDIR) $(MOD_OBJ_DIRS)

clean:
	-rm -rf $(MOD_OBJ_BASE_DIR)
	-rm -rf $(PROGRAM)
	-rm -rf ${PROGRAM}_nostrip
