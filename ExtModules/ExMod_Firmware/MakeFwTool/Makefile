
##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../../
COMMON_DIR := $(CURDIR)/../common/
EXT_LIB_DIR := $(TMP_ROOT_DIR)/Lib/External
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk
include ../../../config.mk
##############################################
TEST = $(BUILD_FIRMWARE_TOOL_NAME)

SRC= $(wildcard *.c)
SRC+= $(COMMON_DIR)/md5sum.c

NK_APIS_INC = $(TMP_ROOT_DIR)/Include/Modules/NK_Apis
EXT_INC = $(EXT_LIB_DIR)/Include
INC=-I./ -I$(NK_APIS_INC) -I$(COMMON_DIR) -I$(EXT_INC)

X86_CC = gcc -O2 -g3
X86_STRIP = strip
X86_AR = ar

OBJS=$(SRC:.c=.o)
all:$(TEST)
$(TEST): $(OBJS)
	@$(X86_CC) $(CCFLAGS) $(INC) $(OBJS) -Wno-error -ldl -lpthread -lm -o $@
	$(CP) -p $(BUILD_FIRMWARE_TOOL_NAME) $(RELEASE_FIRMWARE_TOOL_DIR)
	$(RM) $(OBJS)

%.o: %.c
	@$(X86_CC) $(CCFLAGS) $(INC) -Wno-error -c  $< -o $@

clean:
	$(RM) -f *.o  $(TEST)
	$(RM) $(OBJS)
