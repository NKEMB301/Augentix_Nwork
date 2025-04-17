include 	../../../../config.local

TEST = bufio_test 
OBJS = bufio_test.o
EXTLIBS  = ../lib/libAPIS_Bufio.a
EXTLIBS += ../../lib/libAPIS_Utils.a

NK_APIS_INC = ../../../../Include/Modules/NK_Apis

all:$(TEST)
$(TEST): $(OBJS)
	$(CC) $(WAR) -I./ -I./$(NK_APIS_INC)  $(OBJS) -lpthread  -o $@ $(EXTLIBS)
	rm    $(OBJS)

%.o: %.c
	$(CC) -I./ -I./$(NK_APIS_INC)  -c -fpic $< 
clean:
	rm -f *.o  $(TEST)
	
