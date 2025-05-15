include 	../../../../config.local

TEST = H264utils_test 
OBJS = H264utils_test.o
EXTLIBS  =  ../lib/libAPIS_H264utils.a ../../lib/libAPIS_Log.a
			

NK_APIS_INC = ../../../../Include/Modules/NK_Apis

all:$(TEST)
$(TEST): $(OBJS)
	$(CC) $(WAR) $(CCFLAGS) -I./ -I./$(NK_APIS_INC)  $(OBJS) $(EXTLIBS) -lpthread -ldl  -o $@ 
	rm    $(OBJS)

%.o: %.c
	$(CC) $(CCFLAGS) -I./ -I./$(NK_APIS_INC)  -c -fpic $< 
clean:
	rm -f *.o  $(TEST)
	
