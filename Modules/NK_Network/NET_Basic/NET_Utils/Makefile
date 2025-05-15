#!/bin/sh
include 	../../../../config.local

LIB=libNET_Utils.a
LIBSO=libNET_Utils.so

NK_DIR_BASIC = ../../../../
NK_DIR_INC   = $(NK_DIR_BASIC)/Include
APIS_DIR_INC =

DIR_INC = -I./ -I./$(NK_DIR_INC)
	
SRC= NET_Utils.c

OBJS=$(SRC:.c=.o)
all:$(LIB) $(OBJS)
$(LIB) :$(OBJS)
	$(CC) $(CCFLAGS) -fPIC -shared -o ${LIBSO} ${OBJS}
#	$(CP) -rf $(LIBSO) $(NK_DIR_BASIC)/$(LIBDIR)
	$(RM) -rf $(LIBSO)
	
	$(AR) -rc $(LIB) $(OBJS) 
	$(CP) -rf $(OBJS) ../../obj
	$(CP) -rf $(LIB) ../../lib
	$(RM) -rf $(LIB) $(OBJS) 
.c.o:
	$(CC) $(CCFLAGS) ${DIR_INC} -fPIC -c $< -o $@

clean:
	rm -fr *.a *.o *.so 