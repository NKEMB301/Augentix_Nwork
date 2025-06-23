
include 	../../../../config.local

TEST = mediabuffer_test 
OBJS = mediabuffer_test.o
EXTLIBS  = ../lib/libAPIS_Mediabuffer.a

NK_APIS_INC = ../
#../../../../Include/Modules/NK_Apis

all:$(TEST)
$(TEST): $(OBJS)
	$(CC) $(CCFLAGS) -I$(NK_APIS_INC)  $(OBJS) $(EXTLIBS) -ldl -lpthread -o $@ 
	rm    $(OBJS)

%.o: %.c
	$(CC) $(CCFLAGS) -I$(NK_APIS_INC) -c $< 
clean:
	rm -f *.o  $(TEST)