
##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../../
COMMON_DIR := $(CURDIR)/../common/
EXT_LIB_DIR := $(TMP_ROOT_DIR)/Lib/External
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk
include ../../../config.mk
##############################################
BUILD_TOOL = fast_cfg_tool
TEST = ${BUILD_TOOL}

SRC= $(wildcard *.c)
SRC+= $(TMP_ROOT_DIR)/Modules/NK_Config/NK_Config_Video.c

NK_APIS_INC = $(TMP_ROOT_DIR)/Include/Modules/NK_Apis
EXT_INC = $(EXT_LIB_DIR)/Include
NK_EXT_LIB = $(EXT_LIB_DIR)/x86
INC=-I./ -I$(NK_APIS_INC) -I$(EXT_INC)
EXTLIBS += -L$(NK_EXT_LIB) -lNkEmbedded -lNkUtils

CCFLAGS += -Wno-stringop-truncation -Wno-stringop-overflow

X86_CC = gcc -O2 -g
X86_STRIP = strip
X86_AR = ar

OBJS=$(SRC:.c=.o)
all:$(TEST)
$(TEST): $(OBJS)
	@$(X86_CC) $(CCFLAGS) $(INC) $(OBJS) $(EXTLIBS) -ldl -lpthread -lm -o $@ 
	$(CP) -p $(BUILD_TOOL) $(RELEASE_FIRMWARE_TOOL_DIR)
	$(RM) $(OBJS)

%.o: %.c
	@$(X86_CC) $(CCFLAGS) $(INC) -c  $< -o $@

clean:
	$(RM) -f *.o  $(TEST)
	$(RM) $(OBJS)
