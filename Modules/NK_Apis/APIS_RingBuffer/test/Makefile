
include 	../../../../config.local

TEST = Ring_test 
OBJS = Ring_test.o
EXTLIBS  = ../lib/libAPIS_RingBuffer.a \
		   ../../lib/libAPIS_Log.a

NK_APIS_INC = ../../../../Include/Modules/NK_Apis

all:$(TEST)
$(TEST): $(OBJS)
	$(CC)  -I../ -I$(NK_APIS_INC)  $(OBJS) $(EXTLIBS) -ldl -lpthread -o $@ 
	rm    $(OBJS)

%.o: %.c
	$(CC) -I../ -I$(NK_APIS_INC) -c $< 
clean:
	rm -f *.o  $(TEST)