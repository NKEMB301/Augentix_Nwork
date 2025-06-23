

#include <assert.h>
#include <sys/types.h>
#include <libgen.h>
#include <linux/limits.h>

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <string.h>
#include <strings.h>

#include <fcntl.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/ioctl.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include <time.h>
#include <errno.h>

#include <pthread.h>
#include <libgen.h>

#include "firmware_make.h"

static void usage(const char* cmd)
{
	fprintf(stderr, "%s conf.ini imgpath outpath\r\n", cmd);
}

int main(int argc,char *argv[])
{
	char fw_file[256];
	char bin_model[64] = {0}, bin_model_ext[64] = {0};
	if(argc < 4)
	{
		usage(argv[0]);
		exit(1);
	}
	if(firmware_make_init(argv[1], argv[2]) < 0)
	{
		fprintf(stderr, "%s not found!\r\n", argv[1]);
		exit(1);
	}
	//////////////////////////////////////////////////////////////////////////
#ifdef BUILD_BIN_MODEL
	snprintf(bin_model, sizeof(bin_model), "%s", BUILD_BIN_MODEL);
#endif

#ifdef BUILD_BIN_MODEL_EXT
	snprintf(bin_model_ext, sizeof(bin_model_ext), "%s", BUILD_BIN_MODEL_EXT);
#endif

	firmware_make_rom(argv[3], "rom", fw_file, sizeof(fw_file));

#ifdef BUILD_ENCRYPTED_ROM
	firmware_make_encrypted_rom(argv[3], "rom", fw_file, sizeof(fw_file));
#endif
	//FIRMWARE_dump_rom(fw_file);

#ifdef SUPPORT_WIRELESS_MATCH_CODE

	snprintf(bin_model, sizeof(bin_model), "W_%s", BUILD_BIN_MODEL);
	// BIN 
	firmware_make_bin_ex(argv[3], "bin", bin_model, fw_file, sizeof(fw_file));

#else

	// BIN 
	firmware_make_bin(argv[3], "bin", bin_model, fw_file, sizeof(fw_file));

	#ifdef BUILD_EXT_BIN
	// BIN 5232-3W
	firmware_make_bin_ex(argv[3], "bin", bin_model_ext, fw_file, sizeof(fw_file));
	#endif

#endif
	firmware_make_exit();

	return 0;
}


