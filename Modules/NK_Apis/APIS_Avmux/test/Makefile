
include 	../../../../config.local

TEST = avi_test 
OBJS = avi_test.o
EXTLIBS  = ../lib/libAPIS_Avmux.a \
		   ../../lib/libAPIS_Log.a

NK_APIS_INC = ../../../../Include/Modules/NK_Apis

all:$(TEST)
$(TEST): $(OBJS)
	$(CC) $(CCFLAGS) -I../ -I$(NK_APIS_INC)  $(OBJS) $(EXTLIBS) -ldl -lpthread -o $@ 
	rm    $(OBJS)

%.o: %.c
	$(CC) $(CCFLAGS) -I../ -I$(NK_APIS_INC) -c $< 
clean:
	rm -f *.o  $(TEST)