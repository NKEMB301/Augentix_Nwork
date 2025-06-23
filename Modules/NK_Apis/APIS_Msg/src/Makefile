#!/bin/sh
##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../../../
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk

##############################################

LIB=libAPIS_Msg.a
LIBSO=libAPIS_Msg.so

NK_APIS_INC = $(TMP_ROOT_DIR)Include/Modules/NK_Apis

INC=-I./ 
	
SRC= APIS_Msg.c APIS_Timer.c Thread_Msg.c 

OBJS=$(SRC:.c=.o)
all:$(LIB) $(OBJS)
$(LIB) :$(OBJS)
	$(CC) $(CCFLAGS) -fPIC -shared -o ${LIBSO} ${OBJS}
	$(CP) -rf $(LIBSO) ../lib 
	$(RM) -rf $(LIBSO)
	
	$(AR) -rc $(LIB) $(OBJS) 
	$(CP) -rf $(LIB) ../lib
	$(RM) -rf $(OBJS) $(LIB)
.c.o:
	$(CC) $(CCFLAGS) $(INC) -I$(NK_APIS_INC) -c  $< -o $@

clean:
	rm -fr *.a *.o *.so ../lib/*.* ../../lib/$(LIBSO) ../../lib/$(LIB)
