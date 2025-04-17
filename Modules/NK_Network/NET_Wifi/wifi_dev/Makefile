#!/bin/sh
##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../../../
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk

##############################################

LIB=libwifi.a
LIBSO=libwifi.so

NK_APIS_INC = $(TMP_ROOT_DIR)Include/Modules/NK_Apis

INC=-I./ -I../include 
	
SRC = wifi_ap.c wifi_sta.c 

OBJS=$(SRC:.c=.o)

all:$(LIB) $(OBJS)

$(LIB) :$(OBJS)
	$(CC) $(CCFLAGS) -fPIC -shared -o ${LIBSO} ${OBJS}
#	$(CP) -rf $(LIBSO) ../lib 
#	$(RM) -rf $(LIBSO)
	
	$(AR) -rc $(LIB) $(OBJS) 
#	$(CP) -rf $(LIB) ../lib
	$(RM) -rf $(OBJS) 
.c.o:
	$(CC) $(CCFLAGS) ${INC} -I$(NK_APIS_INC) -c  $< -o $@

clean:
	rm -fr *.a *.o *.so
