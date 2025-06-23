
##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../../../
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk
include ../../../../config.mk

##############################################
TEST = Json_test 
OBJS = Json_test.o
EXTLIBS  = ../../out_lib/libNK_Apis.a 

NK_APIS_INC = ../../../../Include/Modules/NK_Apis
NK_ROOT_INC = ../../../../Include

all:$(TEST)
$(TEST): $(OBJS)
	$(CC) $(CCFLAGS) -I../ -I$(NK_ROOT_INC) -I$(NK_APIS_INC)  $(OBJS) $(EXTLIBS) -ldl -lpthread -o $@ 
	rm    $(OBJS)

%.o: %.c
	$(CC) $(CCFLAGS) -I../ -I$(NK_ROOT_INC) -I$(NK_APIS_INC) -c $< 
clean:
	rm -f *.o  $(TEST)