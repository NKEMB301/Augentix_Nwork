#!/bin/sh

include 	../../../../config.local

LIB=libAPIS_IniFile.a
LIBSO=libAPIS_IniFile.so

NK_APIS_INC = ../../../../Include/Modules/NK_Apis


SRC=APIS_IniFile.c inifile.c 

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
	$(CC) $(CCFLAGS) -I./ -I$(NK_APIS_INC) -fPIC -c $< -o $@

clean:
	rm -fr *.a *.o *.so ../lib/*.*
	