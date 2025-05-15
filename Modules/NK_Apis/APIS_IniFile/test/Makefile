
include 	../../../../config.local

TEST = IniFile_test 
OBJS = IniFile_test.o
EXTLIBS  = ../lib/libAPIS_IniFile.a

NK_APIS_INC = ../../../../Include/Modules/NK_Apis

all:$(TEST)
$(TEST): $(OBJS)
	$(CC) $(CCFLAGS) -I../src -I$(NK_APIS_INC)  $(OBJS) $(EXTLIBS) -ldl -lpthread -o $@ 
	rm    $(OBJS)

%.o: %.c
	$(CC) $(CCFLAGS) -I../src -I$(NK_APIS_INC) -c $< 
clean:
	rm -f *.o  $(TEST)