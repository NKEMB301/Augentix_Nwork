#!/bin/sh

include 	../../../../config.local

LIB=libAPIS_Base64.a
LIBSO=libAPIS_Base64.so

NK_APIS_INC = ../../../../Include/Modules/NK_Apis

INC=-I./ -I./$(NK_APIS_INC)
	
SRC= APIS_Base64.c

OBJS=$(SRC:.c=.o)
all:$(LIB) $(OBJS)
$(LIB) :$(OBJS)
	$(CC) -fPIC -shared -o ${LIBSO} ${OBJS}	
	$(CP) -rf $(LIBSO) ../lib 
	$(CP) -rf $(LIBSO) ../../lib 		
	$(RM) -rf $(LIBSO) 
	
	$(AR) -rc $(LIB) $(OBJS) 
	$(CP) -rf $(LIB) ../lib
	$(CP) -rf $(LIB) ../../lib 		
	$(CP) -rf $(OBJS) ../../obj 		
	$(RM) -rf $(LIB) $(OBJS)
.c.o:
	$(CC) ${INC} -fPIC -c $< -o $@

clean:
	rm -fr *.a *.o *.so ../lib/*.* ../../lib/$(LIBSO) ../../lib/$(LIB)
