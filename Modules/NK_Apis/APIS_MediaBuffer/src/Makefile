#!/bin/sh

include 	../../../../config.local

LIB=libAPIS_Mediabuffer.a
LIBSO=libAPIS_Mediabuffer.so
CFLAGS ?= -Wall -O0 -g3 

NK_APIS_INC = ../../../../Include/Modules/NK_Apis

SRCS += $(wildcard *.c)

OBJS := $(SRCS:.c=.o)
all:$(LIB) $(OBJS)
$(LIB) :$(OBJS)

	$(CC) $(CCFLAGS) -fPIC -shared -I./ -I$(NK_APIS_INC) -o $(LIBSO) $(OBJS)
	$(CP) -rf $(LIBSO) ../lib 
	$(CP) -rf $(LIBSO) ../../lib 
	$(RM) -rf $(LIBSO)
	
	$(AR) -rc $(LIB) $(OBJS) 
	$(CP) -rf $(LIB) ../lib
	$(CP) -rf $(LIB) ../../lib 	
	$(CP) -rf $(OBJS) ../../obj 	
	$(RM) -rf $(OBJS) $(LIB)

.c.o:
	$(CC) $(CCFLAGS) -I./ -I$(NK_APIS_INC) -fPIC -c $< -o $@

clean:
	rm -fr *.a *.o *.so ../lib/*.*
	