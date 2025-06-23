##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../../../
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk
MOD_NAME := 
##############################################

TEST = Msg_test 

OBJS = Msg_test.o

EXTLIBS  = ../lib/libAPIS_Msg.a

NK_APIS_INC = $(TMP_ROOT_DIR)Include/Modules/NK_Apis

all:$(TEST)

$(TEST): $(OBJS)
	$(CC) $(CCFLAGS) -rdynamic -I../ -I$(NK_APIS_INC)  $(OBJS)  -ldl -lpthread -o $@  $(EXTLIBS)
	
%.o: %.c
	$(CC) $(CCFLAGS) -I../ -I$(NK_APIS_INC) -c $< 
clean:
	rm -f *.o  $(TEST)
