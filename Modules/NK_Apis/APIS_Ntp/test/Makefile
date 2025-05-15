
##############################################
TMP_ROOT_DIR := $(CURDIR)/../../../../
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk

##############################################

TEST = ntp_test 
OBJS = ntp_test.o

EXTLIBS = ../out_lib/libAPIS_Ntp.a ../../APIS_Thread/out_lib/libAPIS_Thread.a 

NK_ROOT_INC = $(PROJ_ROOT_DIR)Include/Modules/NK_Apis

all:$(TEST)
$(TEST): $(OBJS)
	$(CC) $(CCFLAGS) -rdynamic  -I./ -I$(NK_ROOT_INC) $(OBJS) $(EXTLIBS) -ldl -lpthread -o $@ 

%.o: %.c
	$(CC) $(CCFLAGS) -I./ -I$(NK_ROOT_INC) -c $< 
clean:
	rm -f *.o  $(TEST)
	
