include 	../../../../config.local

TEST = Aes_test 
OBJS = Aes_test.o
EXTLIBS = ../lib/libAPIS_Aes.a

NK_APIS_INC = ../../../../Include/Modules/NK_Apis

all:$(TEST)
$(TEST): $(OBJS)
	$(CC) $(WAR) -I./ -I./$(NK_APIS_INC)  $(OBJS) -lpthread  -o $@ $(EXTLIBS)
	rm    $(OBJS)

%.o: %.c
	$(CC) -I./ -I./$(NK_APIS_INC)  -c -fpic $< 
clean:
	rm -f *.o  $(TEST)
	
