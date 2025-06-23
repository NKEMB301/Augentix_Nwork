#!/bin/sh

include 	../../../../config.local

LIB=libAPIS_NetTool.a
LIBSO=libAPIS_NetTool.so

NK_APIS_INC = ../../../../Include/Modules/NK_Apis

INC=-I./ 
	
SRC= APIS_NetTool.c net_ifconf.c  net_ifconf.h mtu_check.c mtu_check.h

OBJS=$(SRC:.c=.o)
all:$(LIB) $(OBJS)
$(LIB) :$(OBJS)
	$(CC) $(CCFLAGS) -fPIC -shared -I$(NK_APIS_INC) -o ${LIBSO} ${OBJS}
	$(CP) -rf $(LIBSO) ../lib 
	$(CP) -rf $(LIBSO) ../../lib 
	$(RM) -rf $(LIBSO)
	
	$(AR) -rc $(LIB) $(OBJS) 
	$(CP) -rf $(LIB) ../lib
	$(CP) -rf $(LIB) ../../lib 	
	$(CP) -rf $(OBJS) ../../obj 	
	$(RM) -rf $(OBJS) $(LIB)
.c.o:
	$(CC) $(CCFLAGS) ${INC} -I${NK_APIS_INC} -c  $< -o $@

clean:
	rm -fr *.a *.o *.so ../lib/*.* ../../lib/$(LIBSO) ../../lib/$(LIB)
