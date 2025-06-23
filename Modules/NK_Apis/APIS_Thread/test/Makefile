##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../../../
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk
MOD_NAME := NK_Tfcard
##############################################

TEST = Thread_test 

OBJS = Thread_test.o

EXTLIBS  = ../lib/libAPIS_Thread.a \
		   ../../lib/libAPIS_Log.a

NK_APIS_INC = ../../../../Include

all:$(TEST)

$(TEST): $(OBJS)
	$(CC) $(CCFLAGS) -I../ -I$(NK_APIS_INC)  $(OBJS) $(EXTLIBS) -ldl -lpthread -o $@ 
	
%.o: %.c
	$(CC) $(CCFLAGS) -I../ -I$(NK_APIS_INC) -c $< 
clean:
	rm -f *.o  $(TEST)