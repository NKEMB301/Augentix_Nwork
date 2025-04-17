#!/bin/sh

##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../../../
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk
MOD_NAME := NK_Tfcard
##############################################


LIB=libAPIS_Thread.a
LIBSO=libAPIS_Thread.so

NK_APIS_INC = ../../../../Include


SRC=APIS_Thread.c 


OBJS=$(SRC:.c=.o)
all:$(LIB) $(OBJS)
$(LIB) :$(OBJS)

	$(CC) $(CCFLAGS) -fPIC -shared -I./ -I$(NK_APIS_INC) -o ${LIBSO} ${OBJS}
	$(CP) -rf $(LIBSO) ../lib 
	$(CP) -rf $(LIBSO) ../../lib 
	$(RM) -rf $(LIBSO)
	
	$(AR) -rc $(LIB) $(OBJS) 
	$(CP) -rf $(LIB) ../lib
	$(CP) -rf $(LIB) ../../lib 	
	$(CP) -rf $(OBJS) ../../obj 	
	$(RM) -rf $(OBJS) $(LIB)

.c.o:
	$(CC) $(CCFLAGS) -I./ -I$(NK_APIS_INC) -I$(NK_APIS_INC)/APIS_Msg -fPIC -c $< -o $@

clean:
	rm -fr *.a *.o *.so ../lib/*.*
	