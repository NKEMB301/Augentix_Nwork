#!/bin/sh

include 	../../../../config.local

LIB=libAPIS_RingBuffer.a
LIBSO=libAPIS_RingBuffer.so

NK_APIS_INC = ../../../../Include/Modules/NK_Apis


SRC=ringbuf.c 

OBJS=$(SRC:.c=.o)
all:$(LIB) $(OBJS)
$(LIB) :$(OBJS)

	$(CC) -fPIC -shared -I./ -I$(NK_APIS_INC) -o ${LIBSO} ${OBJS}
	$(CP) -rf $(LIBSO) ../lib 
	$(CP) -rf $(LIBSO) ../../lib 
	$(RM) -rf $(LIBSO)
	
	$(AR) -rc $(LIB) $(OBJS) 
	$(CP) -rf $(LIB) ../lib
	$(CP) -rf $(LIB) ../../lib 	
	$(CP) -rf $(OBJS) ../../obj 	
	$(RM) -rf $(OBJS) $(LIB)

.c.o:
	$(CC) -I./ -I$(NK_APIS_INC) -I$(NK_APIS_INC)/APIS_Msg -fPIC -c $< -o $@

clean:
	rm -fr *.a *.o *.so ../lib/*.*
	
