#!/bin/sh
##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../../
COMMON_DIR := $(CURDIR)/../../common/
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk
MOD_NAME := 
##############################################

LIB=libFirmware.a
LIBSO=libFirmware.so

X86_CC = gcc -m32
X86_STRIP = strip
X86_AR = ar

NK_APIS_INC = $(TMP_ROOT_DIR)/Include/Modules/NK_Apis

INC=-I./ -I$(NK_APIS_INC) -I$(COMMON_DIR)

SRC= firmware_make.c \
	inifile.c \
	$(COMMON_DIR)/md5sum.c
	
	
OBJS=$(SRC:.c=.o)
all:$(LIB) $(OBJS)
$(LIB) :$(OBJS)
	$(RM) -rf ../lib/
	$(MKDIR) ../lib/
	$(X86_CC) $(CCFLAGS) -fPIC -shared -o ${LIBSO} ${OBJS} $(EXTLIBS) -lm -lpthread -lrt
	$(X86_STRIP) $(LIBSO)
	$(CP) -rf $(LIBSO) ../lib/
	$(RM) -rf $(LIBSO)
	
	$(X86_AR) -rc $(LIB) ${OBJS} $(EXTLIBS)
	$(CP) -rf $(LIB) ../lib/
	$(RM) -rf $(OBJS) $(LIB)
.c.o:
	$(X86_CC) $(INC) $(CCFLAGS) -c  $< -o $@

clean:
	rm -fr *.a *.o *.so ../lib/*.* ../lib/
