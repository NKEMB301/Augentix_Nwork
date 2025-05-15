##############################################
### For Debug. Commit these lines if not debug
TMP_ROOT_DIR := $(CURDIR)/../../../../
COMMON_DIR := $(CURDIR)/../common/
export PROJ_ROOT_DIR := $(TMP_ROOT_DIR)
include $(TMP_ROOT_DIR)config.mk
##############################################

LDFLAGS+= -lpthread
BIN:=daemon_server
INSTALL_PATH = $(TMP_ROOT_DIR)Platform/$(PLATFORM_SOC)/make_rootfs/rootfs_system/usr/bin
SRC:=daemon_server.c 
TARGET_DIR?=../../../image/resource/common/$(CROSS)/bin/

$(BIN):
	@$(CC) -DDAEMON_SERVER_MAIN $(CCFLAGS) $(SRC) $(LDFLAGS) -o $(BIN)
	$(STRIP) $(BIN)
	mkdir -p $(INSTALL_PATH)
	$(CP) $(BIN) $(INSTALL_PATH)/daemon_server
	$(CP) daemon_start.sh $(INSTALL_PATH)/daemon_start.sh
	chmod +x $(INSTALL_PATH)/daemon_start.sh

clean:
	rm $(BIN) -rf

