### Library and source to build target

## Sub module lib
SUB_MODULE_LIB := $(patsubst %,-l%,$(SUB_MODULES))
SUB_MODULE_LINK_PATH := $(patsubst %,-L./%/out_lib/,$(SUB_MODULES))
SUB_MODULE_LIB_A := $(patsubst %,./%/out_lib/*.a,$(SUB_MODULES))

## Module source
MOD_OBJ_BASE_DIR := ./out_obj/
MOD_OBJ_DIRS := $(MOD_OBJ_BASE_DIR)
MOD_OBJ_DIRS += $(patsubst %,$(MOD_OBJ_BASE_DIR)%,$(SRC_SUB_DIRS))

MOD_SRCS := $(wildcard *.c)
MOD_SRCS += $(foreach dir,$(SRC_SUB_DIRS),$(wildcard $(dir)/*.c))
MOD_OBJS := $(patsubst %.c,$(MOD_OBJ_BASE_DIR)%.o,$(MOD_SRCS))

## NK libs compiled from source
MID_LIB_PATH := $(PROJ_ROOT_DIR)$(CONF_MID_LIB_PATH)Lib/
MID_INC_PATH := $(PROJ_ROOT_DIR)$(CONF_MID_LIB_PATH)Include/
LINK_NK_LIBS := $(patsubst %,$(MID_LIB_PATH)%,$(NK_LIBS))

## External libs of project
EXT_LIB_PATH := $(PROJ_ROOT_DIR)$(CONF_EXT_LIB_PATH)
EXT_LIB_PATH_ADD := $(PROJ_ROOT_DIR)$(CONF_EXT_LIB_PATH_ADD)
EXT_INC_PATH := $(PROJ_ROOT_DIR)$(CONF_EXT_LIB_PRE_PATH)Include/
LINK_EXT_LIB_INC := -I$(EXT_INC_PATH)
LINK_EXT_LIBS := -L$(EXT_LIB_PATH) $(EXT_LIBS)
LINK_EXT_LIBS_ADD := -L$(EXT_LIB_PATH_ADD) $(EXT_LIBS_ADD)
LINK_SYS_LIBS := $(SYS_LIBS)

## Platform libs
UNDER_PLAT_LIB_PATH := $(PROJ_ROOT_DIR)$(CONF_UNDER_PLAT_LIB_PATH)Lib/
UNDER_PLAT_INC_PATH := $(PROJ_ROOT_DIR)$(CONF_UNDER_PLAT_LIB_PATH)Include/
LINK_UNDER_PLAT_LIB_INC := -I$(UNDER_PLAT_INC_PATH)
LINK_UNDER_PLAT_LIBS := -L$(UNDER_PLAT_LIB_PATH) $(PLATFORM_LIB)

## mode apis include 
MOD_APIS_INC_PATH := -I$(PROJ_ROOT_DIR)Include/Modules/NK_Apis

## External libs in module
MOD_EXT_LIB_PATH := $(EXT_LIB_PATH)
MOD_LINK_EXT_LIBS := $(patsubst %,$(MOD_EXT_LIB_PATH)%,$(MOD_EXT_LIBS))

## Header
PROJ_INC = $(PROJ_ROOT_DIR)Include
MOD_LINK_INC = -I./ -I./include -I./Include -I./Inc_$(PLATFORM_CORP)_$(PLATFORM_SOC) \
				-I$(PROJ_INC) $(LINK_EXT_LIB_INC) $(LINK_UNDER_PLAT_LIB_INC) \
				$(PLATFORM_INC) $(MOD_APIS_INC_PATH)


### Target library to generate
MOD_LIB_DIR := ./out_lib/
MOD_LIB_A := $(MOD_LIB_DIR)lib$(MOD_NAME).a

CCFLAGS += $(PLAT_CCFLAGS)

### Build rules
.PHONY: sub_module clean

all: mod_lib sub_module

mod_lib: $(MOD_LIB_DIR) $(MOD_OBJ_DIRS) $(MID_LIB_PATH) $(MOD_LIB_A) $(MOD_LIB_SO)

$(MOD_LIB_SO): $(MOD_OBJS) ${LINK_NK_LIBS} ${MOD_LINK_EXT_LIBS}
	# dynamic lib
	rm -rf $(MOD_LIB_SO) $(MID_LIB_PATH)/lib$(MOD_NAME).so
	@echo -n .;$(CC) $(CCFLAGS) -fPIC -shared -rdynamic -o ${MOD_LIB_SO} \
		${MOD_OBJS} ${LINK_NK_LIBS} ${MOD_LINK_EXT_LIBS} ${LINK_EXT_LIBS_ADD}\
		${LINK_EXT_LIBS} $(LINK_UNDER_PLAT_LIBS) ${LINK_SYS_LIBS}
	$(CP) -rf $(MOD_LIB_SO) $(MID_LIB_PATH)

$(MOD_LIB_A): $(MOD_OBJS)
	# static lib
	rm -rf $(MOD_LIB_A) $(MID_LIB_PATH)/lib$(MOD_NAME).a
	$(AR) -crus ${MOD_LIB_A} ${MOD_OBJS}
	$(CP) -rf ${MOD_LIB_A} $(MID_LIB_PATH)

sub_module:
	$(foreach smod,$(SUB_MODULES),$(MAKE) -C ./$(smod) all MOD_NAME=$(notdir $(smod)); \
		$(CP) -rf ./$(smod)/$(MOD_LIB_DIR)lib$(notdir $(smod)).so $(PROJ_ROOT_DIR)/Bin;)

$(MOD_OBJ_BASE_DIR)%.o: %.c
	@echo -n .;$(CC) $(CCFLAGS) -fPIC $(MOD_LINK_INC) -rdynamic -c $< -o $@

$(MID_LIB_PATH):
	$(MKDIR) $(MID_LIB_PATH)

$(MOD_LIB_DIR):
	$(MKDIR) $(MOD_LIB_DIR)

$(MOD_OBJ_DIRS):
	$(MKDIR) $(MOD_OBJ_DIRS)

clean:
	$(foreach smod,$(SUB_MODULES),$(MAKE) -C ./$(smod) clean MOD_NAME=$(notdir $(smod));)
	-rm -rf ${MOD_LIB_DIR} $(MOD_OBJ_BASE_DIR)
