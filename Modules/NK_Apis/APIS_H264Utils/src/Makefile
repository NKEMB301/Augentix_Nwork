#!/bin/sh

include 	../../../../config.local

LIB=libAPIS_H264utils.a
LIBSO=libAPIS_H264utils.so

NK_APIS_INC = ../../../../Include/Modules/NK_Apis

INC=-I./ -I./$(NK_APIS_INC)
	
SRC= APIS_H264utils.c

OBJS=$(SRC:.c=.o)
all:$(LIB) $(OBJS)
$(LIB) :$(OBJS)
	$(CC) $(CCFLAGS) -fPIC -shared -o ${LIBSO} ${OBJS}
	$(CP) -rf $(LIBSO) ../lib 
	$(CP) -rf $(LIBSO) ../../lib 
	$(RM) -rf $(LIBSO)
	
	$(AR) -rc $(LIB) $(OBJS) 
	$(CP) -rf $(LIB) ../lib
	$(CP) -rf $(LIB) ../../lib 		
	$(CP) -rf $(OBJS) ../../obj 		
	$(RM) -rf $(LIB) $(OBJS) 
.c.o:
	$(CC) $(CCFLAGS) ${INC} -fPIC -c $< -o $@

clean:
	rm -fr *.a *.o *.so ../lib/*.* ../../lib/$(LIBSO) ../../lib/$(LIB)
