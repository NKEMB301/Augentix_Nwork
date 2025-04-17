#!/bin/sh
LIB=libSYSTEM_Ak3918.a
LIBSO=libSYSTEM_Ak3918.so

NK_DIR_BASIC = ../../../
NK_DIR_INC   = $(NK_DIR_BASIC)/Include
DIR_INC = -I./ -I../ -I./$(NK_DIR_INC)

SRC = SYSTEM_Ak3918v330.c 

OBJS=$(SRC:.c=.o)
all:$(LIB) $(OBJS)
$(LIB) :$(OBJS)

	$(CC) $(CCFLAGS) -fPIC -shared -o ${LIBSO} ${OBJS}
	$(RM) -rf $(LIBSO)
	
	$(AR) -rc $(LIB) $(OBJS)
	$(CP) -rf $(OBJS) ../obj

	$(RM) -rf $(LIB) $(OBJS) 
.c.o:
	$(CC) $(CCFLAGS) ${DIR_INC} -fPIC -c $< -o $@

clean:
	rm -fr *.a *.o *.so 
