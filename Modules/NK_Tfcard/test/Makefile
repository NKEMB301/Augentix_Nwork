
##############################################
TMP_ROOT_DIR := $(CURDIR)/../../../
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)

include ../../../config.mk

##############################################

TEST = tfcard_test 
OBJS = tfcard_test.o

EXTLIBS = ../out_lib/libNK_Tfcard.a ../../NK_Apis/out_lib/libNK_Apis.a 

NK_ROOT_INC = ../../../Include
NK_APIS_INC = ../include 

all:$(TEST)
$(TEST): $(OBJS)
	$(CC) $(CCFLAGS) -rdynamic  -I../ -I$(NK_APIS_INC) -I$(NK_ROOT_INC) $(OBJS) $(EXTLIBS) -ldl -lpthread -o $@ 

%.o: %.c
	$(CC) $(CCFLAGS) -I../ -I$(NK_APIS_INC) -I$(NK_ROOT_INC) -c $< 
clean:
	rm -f *.o  $(TEST)
	
