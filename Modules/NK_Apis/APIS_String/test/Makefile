
include 	../../../../config.local

TEST_S = Socket_Server 
TEST_C = Socket_Client 

OBJS_C = Socket_Client.o
OBJS_S = Socket_Server.o

EXTLIBS  = ../lib/libAPIS_Socket.a \
		   ../../lib/libAPIS_Log.a

NK_APIS_INC = ../../../../Include/Modules/NK_Apis

all:$(TEST_C) $(TEST_S)

$(TEST_C): $(OBJS_C)
	$(CC)  -I../ -I$(NK_APIS_INC)  $(OBJS_C) $(EXTLIBS) -ldl -lpthread -o $@ 
	
$(TEST_S): $(OBJS_S)
	$(CC)  -I../ -I$(NK_APIS_INC)  $(OBJS_S) $(EXTLIBS) -ldl -lpthread -o $@ 

%.o: %.c
	$(CC) -I../ -I$(NK_APIS_INC) -c $< 
clean:
	rm -f *.o  $(TEST)