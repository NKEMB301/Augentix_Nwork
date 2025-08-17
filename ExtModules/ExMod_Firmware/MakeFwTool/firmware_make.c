
//#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>

#include <assert.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <errno.h>
#include <libgen.h>
#include <linux/limits.h>
#include <time.h>
#include <limits.h>



#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <string.h>

#include "../../.././Include/Modules/NK_Apis/APIS_Version.h"
#include "inifile.h"
#include "firmware.h"
#include "md5sum.h"
#include "firmware_crypt.h"

#ifndef uint32_t
typedef unsigned int 	uint32_t;
#endif

#define MCU_BOLCK_NAME   "mcu"

#define MAX_PATH_LEN 256

///////////////////////////////////
typedef struct FwBlockCfg
{
	char* name;
	char* file;
	char* model;     //mcu:mcurom,mcu
	uint32_t flash_offset;
	uint32_t mk_rom; // making for the rom file, which is for upgrading
	uint32_t mk_bin; // making for the bin file, which is for programmer
}FwBlockCfg_t;

typedef struct FwFlashCfg
{
	char* name;
	uint32_t size;
	int block_cnt;
	FwBlockCfg_t* block_cfg;
}FwFlashCfg_t;

typedef struct FwMakeCfg
{
	char* file_magic;
	char* file_prefix;
	char* dev_model;
	char* bin_model;
	ssize_t flash_size;
	int flash_cnt;
	FwFlashCfg_t* flash_cfg;
	char* uboot_env;
	//int32_t encrypt;
}FwMakeCfg_t;



#define FIRMWARE_GET_FILE_SIZE(str_name, s32_size) \
	do{\
		struct stat file_stat;\
		if(stat((str_name), &file_stat) < 0){ \
			(s32_size) = -1; \
		}else{ \
			(s32_size) = (ssize_t)(file_stat.st_size); \
		} \
	}while(0)


static FwMakeCfg_t* g_fw_make_cfg = NULL;

// such as convert 1K -> 1024
static int firmware_cfg_read_size(const char* val)
{
    if (!val) return 0;

    char *endpoint;
    long size = strtol(val, &endpoint, 10);  // parse number

    if (val == endpoint) {
        // No digits found
        return 0;
    }

    if (*endpoint == 'K' || *endpoint == 'k') {
        size *= 1024;
    } else if (*endpoint == 'M' || *endpoint == 'm') {
        size *= 1024 * 1024;
    } else if (*endpoint == '\0') {
        // No suffix; use as-is
        // optional: allow bare numbers
    } else {
        // Invalid suffix
        return 0;
    }

    if (size < 0 || size > INT_MAX) return 0;  // Prevent overflow when returning as int

    return (int)size;
}

static int firmware_generate_file(const char* file_name, const void* file_data, uint32_t file_sz)
{
	printf("%s-%u\n", file_name, file_sz);
	int ret = 0;
	FILE* fid = fopen(file_name, "wb");
	if(NULL == fid)
	{
		return -1;
	}
	ret = fwrite(file_data, 1, file_sz, fid);
	fclose(fid);
	if(ret == file_sz)
	{
		return 0;
	}
	return -1;
}

static const char* firmware_mk_base_header(const char* magic, const char* file_prefix, const char* dev_model,
	const char* ext, FwVersion_t version, FwVersionLimit_t version_limit, FwHeader_t* ret_hdr, char* ret_bname, uint32_t ret_bname_buf_len)
{
	time_t cur_time;
	struct tm cur_tm;

	if(ret_hdr)
	{
		// mk header
		strncpy(ret_hdr->magic, magic, sizeof(ret_hdr->magic) - 1);
		// mk version
		ret_hdr->version = version;
		ret_hdr->version_limit = version_limit;
		// mk time
		cur_time = time(NULL);
		localtime_r(&cur_time, &cur_tm);
		ret_hdr->release_time.year = cur_tm.tm_year + 1900;
		ret_hdr->release_time.mon = cur_tm.tm_mon + 1;
		ret_hdr->release_time.mday = cur_tm.tm_mday;
		ret_hdr->release_time.hour = cur_tm.tm_hour;
		ret_hdr->release_time.min = cur_tm.tm_min;
		ret_hdr->release_time.sec = cur_tm.tm_sec;
		// others
		ret_hdr->block_cnt = 0;
		memset(ret_hdr->block, 0, sizeof(ret_hdr->block));
		memset(ret_hdr->md5_sum, 0, sizeof(ret_hdr->md5_sum));
		memset(ret_hdr->soc, 0, sizeof(ret_hdr->soc));
		strncpy(ret_hdr->soc, dev_model, sizeof(ret_hdr->soc)-1);

		if(ext && strnlen(ext, MAX_PATH_LEN) > 0)
		{
			snprintf(ret_bname, ret_bname_buf_len, "%s" "_" "%04d%02d%02d" "_" "%s" "_" "%d_%d_%d_%d_%s" ,
				ext,
				ret_hdr->release_time.year,
				ret_hdr->release_time.mon,
				ret_hdr->release_time.mday,
				dev_model,
				ret_hdr->version.major,
				ret_hdr->version.minor,
				ret_hdr->version.revision,
				SWVER_ALPHA,
				ret_hdr->version.extend);
		}
		else
		{
			snprintf(ret_bname, ret_bname_buf_len, "%s" "_" "%04d%02d%02d" "_" "%s" "_" "%d_%d_%d_%d_%s" ,
				file_prefix,
				ret_hdr->release_time.year,
				ret_hdr->release_time.mon,
				ret_hdr->release_time.mday,
				dev_model,
				ret_hdr->version.major,
				ret_hdr->version.minor,
				ret_hdr->version.revision,
				SWVER_ALPHA,
				ret_hdr->version.extend);
		}
		return ret_bname;
	}
	return NULL;
}

static const char* firmware_mk_encrypted_base_header(const char* magic, const char* file_prefix, const char* dev_model,
	const char* ext, FwVersion_t version, FwVersionLimit_t version_limit, FwHeader_encrypt_t* ret_hdr, char* ret_bname, size_t ret_bname_buf_len)
{
	time_t cur_time;
	struct tm cur_tm;

	if(ret_hdr)
	{
		ret_hdr->fhver = FIRMWARE_ENCRYPT_HEADER_VER;
		// mk header
		strncpy(ret_hdr->magic, magic, sizeof(ret_hdr->magic) - 1);
		// mk version
		ret_hdr->version = version;
		ret_hdr->version_limit = version_limit;
		// mk time
		cur_time = time(NULL);
		localtime_r(&cur_time, &cur_tm);
		ret_hdr->release_time.year = cur_tm.tm_year + 1900;
		ret_hdr->release_time.mon = cur_tm.tm_mon + 1;
		ret_hdr->release_time.mday = cur_tm.tm_mday;
		ret_hdr->release_time.hour = cur_tm.tm_hour;
		ret_hdr->release_time.min = cur_tm.tm_min;
		ret_hdr->release_time.sec = cur_tm.tm_sec;
		// others
		ret_hdr->block_cnt = 0;
		memset(ret_hdr->block, 0, sizeof(ret_hdr->block));
		memset(ret_hdr->md5_sum, 0, sizeof(ret_hdr->md5_sum));
		memset(ret_hdr->soc, 0, sizeof(ret_hdr->soc));
		strncpy(ret_hdr->soc, dev_model, sizeof(ret_hdr->soc)-1);
		if(ext && strnlen(ext, MAX_PATH_LEN) > 0)
		{
			snprintf(ret_bname, ret_bname_buf_len, "E_%s" "_" "%04d%02d%02d" "_" "%d_%d_%d_%s" ,
				ext,
				ret_hdr->release_time.year,
				ret_hdr->release_time.mon,
				ret_hdr->release_time.mday,
				ret_hdr->version.major,
				ret_hdr->version.minor,
				ret_hdr->version.revision,
				ret_hdr->version.extend);
		}
		else
		{
			snprintf(ret_bname, ret_bname_buf_len, "E_%s" "_" "%04d%02d%02d" "_" "%s" "_" "%d_%d_%d_%s" ,
				file_prefix,
				ret_hdr->release_time.year,
				ret_hdr->release_time.mon,
				ret_hdr->release_time.mday,
				dev_model,
				ret_hdr->version.major,
				ret_hdr->version.minor,
				ret_hdr->version.revision,
				ret_hdr->version.extend);
		}
		return ret_bname;
	}
	return NULL;
}

int firmware_make_init(char* info, char* img_path)
{
	int i = 0;
	int ii = 0;
	char ini_buf[1024] = {0};

	lpINI_PARSER pstIni = NULL;

	if(NULL == g_fw_make_cfg)
	{
		g_fw_make_cfg = calloc(sizeof(FwMakeCfg_t), 1);
		if(NULL == g_fw_make_cfg)
		{
			goto ERROR;
		}
	}
	if(NULL == (pstIni = OpenIniFile(info)))
	{
		goto ERROR;
	}

#ifdef BUILD_ROM_MODEL
	g_fw_make_cfg->file_magic = strdup(MK_FWMAGIC);
	g_fw_make_cfg->file_prefix = strdup(BUILD_ROM_MODEL);
	g_fw_make_cfg->dev_model = strdup(PRODUCT_ROM);
	g_fw_make_cfg->bin_model = strdup(BUILD_BIN_MODEL);
#else
	g_fw_make_cfg->file_magic = strdup(pstIni->read_text(pstIni, "FIRMWARE", "magic", "", ini_buf, sizeof(ini_buf)));
	g_fw_make_cfg->file_prefix = strdup(pstIni->read_text(pstIni, "FIRMWARE", "prefix", "FW", ini_buf, sizeof(ini_buf)));
	g_fw_make_cfg->dev_model = strdup(pstIni->read_text(pstIni, "FIRMWARE", "model", "MODEL", ini_buf, sizeof(ini_buf)));
	g_fw_make_cfg->bin_model = strdup(pstIni->read_text(pstIni, "FIRMWARE", "bin_model", "", ini_buf, sizeof(ini_buf)));
#endif
	//g_fw_make_cfg->dev_model = SOC_MODEL;
	g_fw_make_cfg->flash_size = firmware_cfg_read_size(pstIni->read_text(pstIni, "FIRMWARE", "flash_size", "", ini_buf, sizeof(ini_buf)));
	//g_fw_make_cfg->encrypt = pstIni->read_bool(pstIni, "FIRMWARE", "encrypt", FALSE) == TRUE ? FIRMWARE_ENCRYPT_AES : FIRMWARE_ENCRYPT_NONE; //
	g_fw_make_cfg->flash_cnt = pstIni->read_int(pstIni, "FIRMWARE", "flash", 0);

	g_fw_make_cfg->flash_cfg = calloc(sizeof(FwFlashCfg_t), g_fw_make_cfg->flash_cnt);
	if(NULL == g_fw_make_cfg->flash_cfg)
	{
		goto ERROR;
	}
	for(i = 0; i < g_fw_make_cfg->flash_cnt; i++)
	{
		FwFlashCfg_t* flash_cfg = g_fw_make_cfg->flash_cfg + i;
		char str_section[64] = {0};
		snprintf(str_section, sizeof(str_section), "FLASH%d", i);

		// the mtdblock
		flash_cfg->name = strdup(pstIni->read_text(pstIni, str_section, "name", "", ini_buf, sizeof(ini_buf)));
		flash_cfg->size = firmware_cfg_read_size(pstIni->read_text(pstIni, str_section, "size", "0", ini_buf, sizeof(ini_buf)));
		// flash block
		flash_cfg->block_cnt = pstIni->read_int(pstIni, str_section, "block", 0);
		if(flash_cfg->block_cnt > 0) //
		{
			flash_cfg->block_cfg = calloc(sizeof(FwBlockCfg_t), flash_cfg->block_cnt);
			// block section
			for(ii =0; ii < flash_cfg->block_cnt; ++ii)
			{
				FwBlockCfg_t* block_cfg = flash_cfg->block_cfg + ii;
				snprintf(str_section, sizeof(str_section), "FLASH%d_BLOCK%d", i, ii);
				block_cfg->name = strdup(pstIni->read_text(pstIni, str_section, "name", "", ini_buf, sizeof(ini_buf)));
				if(!img_path)
				{
					block_cfg->file = strdup(pstIni->read_text(pstIni, str_section, "file", "", ini_buf, sizeof(ini_buf)));
				}
				else
				{
					char path_file[128] = {0};
					snprintf(path_file, sizeof(path_file), "%s", img_path);
					if('/' != path_file[strnlen(path_file, sizeof(path_file)) - 1])
					{
						path_file[strnlen(path_file, sizeof(path_file))] = '/';
					}
					snprintf(path_file + strnlen(path_file, sizeof(path_file)), sizeof(path_file) - strnlen(path_file, sizeof(path_file)), "%s",
						basename(strdupa(pstIni->read_text(pstIni, str_section, "file", "", ini_buf, sizeof(ini_buf)))));
					////
					block_cfg->file = strdup(path_file);
				}
				block_cfg->flash_offset = firmware_cfg_read_size(pstIni->read_text(pstIni, str_section, "offset", "0", ini_buf, sizeof(ini_buf)));
				block_cfg->model = strdup(pstIni->read_text(pstIni, str_section, "model", "", ini_buf, sizeof(ini_buf)));
				block_cfg->mk_rom = pstIni->read_bool(pstIni, str_section, "rom", TRUE);
				block_cfg->mk_bin = pstIni->read_bool(pstIni, str_section, "bin", TRUE);
				printf("\tblock=%s file=%s offset=%u  model=%s rom=%s bin=%s\r\n", block_cfg->name, block_cfg->file, block_cfg->flash_offset, block_cfg->model, block_cfg->mk_rom ? "yes" : "no", block_cfg->mk_bin ? "yes" : "no");
			}
		}
		else
		{
			g_fw_make_cfg->flash_cfg[i].block_cfg = NULL;
		}
	}

	g_fw_make_cfg->uboot_env = strdup(pstIni->read_text(pstIni, "FIRMWARE", "uboot_env", "", ini_buf, sizeof(ini_buf)));

	if(NULL != pstIni)
	{
		CloseIniFile(pstIni);
	}

	return 0;

ERROR:

	if(NULL != pstIni)
	{
		CloseIniFile(pstIni);
	}
        
	if (g_fw_make_cfg) {
    if (g_fw_make_cfg->flash_cfg) {
        free(g_fw_make_cfg->flash_cfg);
    }
    free(g_fw_make_cfg);
    g_fw_make_cfg = NULL;
}

	return -1;
}

int firmware_make_exit()
{
	int i = 0;
	int ii = 0;
	if(NULL == g_fw_make_cfg)
	{
		return -1;
	}
	free(g_fw_make_cfg->uboot_env);
	for(i = 0; i < g_fw_make_cfg->flash_cnt; ++i)
	{
		FwFlashCfg_t* flash_cfg = g_fw_make_cfg->flash_cfg + i;
		if(flash_cfg->block_cnt > 0)
		{
			// block section
			for(ii =0; ii < flash_cfg->block_cnt; ++ii)
			{
				FwBlockCfg_t* block_cfg = flash_cfg->block_cfg + ii;
				free(block_cfg->name);
				free(block_cfg->file);
			}
			free(flash_cfg->block_cfg);
		}
		free(flash_cfg->name);
	}

	free(g_fw_make_cfg->flash_cfg);
	free(g_fw_make_cfg->file_magic);
	free(g_fw_make_cfg->file_prefix);
	free(g_fw_make_cfg->dev_model);
	free(g_fw_make_cfg);
	g_fw_make_cfg = NULL;

	return 0;
}

int firmware_make_rom(const char* path, const char* ext_name, char* ret_file, size_t ret_file_buf_len)
{
	int i = 0;
	int ii = 0;
	int ret = 0;

	void* fw_file = NULL;
	unsigned int fw_file_offset = 0;

	unsigned int fw_buf_offset = 0;
	FwHeader_t* fw_header = NULL;
	char fw_file_name[256];
	char fw_base_name[128];
	FwVersion_t fw_ver;
	FwVersionLimit_t fw_ver_limit;
	char* fw_md5 = NULL;
	char version[256];
	char cmd[512];
	char* moduleFw_md5 = NULL;

	memset(&fw_ver, 0, sizeof(fw_ver));
	memset(&fw_ver_limit, 0, sizeof(fw_ver_limit));
	fw_ver.major = SWVER_MAJ;
	fw_ver.minor = SWVER_MIN;
	fw_ver.revision = SWVER_REV;
	snprintf(fw_ver.extend, sizeof(fw_ver.extend), "%s", SWVER_EXT);

	fw_ver_limit.low_version.major = SWVER_LIMIT_LMAJ;
	fw_ver_limit.low_version.minor = SWVER_LIMIT_LMIN;
	fw_ver_limit.low_version.revision = SWVER_LIMIT_LREV;
	snprintf(fw_ver_limit.low_version.extend, sizeof(fw_ver_limit.low_version.extend), SWVER_LIMIT_LEXT);
	fw_ver_limit.high_version.major = SWVER_LIMIT_HMAJ;
	fw_ver_limit.high_version.minor = SWVER_LIMIT_HMIN;
	fw_ver_limit.high_version.revision = SWVER_LIMIT_HREV;
	snprintf(fw_ver_limit.high_version.extend, sizeof(fw_ver_limit.high_version.extend), SWVER_LIMIT_HEXT);

	FILE* fid = NULL;

	if(g_fw_make_cfg)
	{
		fw_file = calloc(sizeof(FwHeader_t) + g_fw_make_cfg->flash_size, 1);
		memset(fw_file,0,sizeof(FwHeader_t) + g_fw_make_cfg->flash_size);
		//firmware_fill_rand(fw_file, fw_sz);
		fw_header = (FwHeader_t*)fw_file; // header at the beginning of the data
		// make the header
		snprintf(fw_file_name, sizeof(fw_file_name),
			"%s/%s.%s",
			path,
			firmware_mk_base_header(
				g_fw_make_cfg->file_magic,
				g_fw_make_cfg->file_prefix,
				g_fw_make_cfg->dev_model,
				NULL,
				fw_ver,
				fw_ver_limit,
				fw_header,
				fw_base_name, sizeof(fw_base_name)),
			ext_name);

		char cmd_ssh[512];
		snprintf(cmd_ssh,sizeof(cmd_ssh),"sshpass -p 'Darshan@1998' scp vmukti@192.168.5.145:/home/vmukti/AD-90ARWFBDP_20250531_HC1705K_6_0_13_0_578021_sig.rom /home/vmukti/Augentix/gitCode/augentix-sdk/Release/Augentix/hc1705k/"); 
		ret = system(cmd_ssh);


		// offset to payload area
		fw_file_offset = sizeof(FwHeader_t);
		fw_buf_offset = sizeof(FwHeader_t);
		snprintf(version, sizeof(version), "%d.%d.%d.%d%s", SWVER_MAJ, SWVER_MIN, SWVER_REV, SWVER_ALPHA, SWVER_TEST_EXT);
		snprintf(cmd, sizeof(cmd), "echo \"%s\" > %s/Version\n", version, path);
		printf("%s \n", cmd);

		ret = system(cmd);

		// foreach all the blocks
		for(i = 0; i < g_fw_make_cfg->flash_cnt; ++i)
		{
			FwFlashCfg_t* const flash_cfg = g_fw_make_cfg->flash_cfg + i;
			//printf("flash_cfg->block_cnt = %d\r\n", flash_cfg->block_cnt);
			for(ii = 0; ii < flash_cfg->block_cnt; ++ii)
			{
				FwBlockCfg_t* const block_cfg = flash_cfg->block_cfg + ii;
				//printf("block_cfg->mk_rom = %d\r\n", flash_cfg->block_cnt);
				if(block_cfg->mk_rom)
				{
					FwBlock_t* const block = fw_header->block + fw_header->block_cnt;
					int block_size = 0;

					// need to make rom
					snprintf(block->name, sizeof(block->name), "%s",block_cfg->name);
					snprintf(block->flash, sizeof(block->flash), "%s", flash_cfg->name);

					if (0 == strcmp(block->name , MCU_BOLCK_NAME))
					{
						if(block_cfg->model && strnlen(block_cfg->model, MAX_PATH_LEN) > 0)
						{
							memcpy(block->flash , block_cfg->model, sizeof(block->flash));
						}
						moduleFw_md5 = md5sum_file(block_cfg->file);
						printf("moduel:%s , file:%s , md5:%s\n", block->flash , block_cfg->file , moduleFw_md5);
					}

					block->flash_offset = block_cfg->flash_offset;
					block->data_offset = fw_file_offset;
					block->data_size = 0;

	//					printf("block=%d name=%s size=%d/%d\r\n", fw_header->block_cnt, block->name, block->data_size, flash_cfg->size);
	//					if(0 == strcmp(block_cfg->name, "ubootenv")){
	//						// make the u-boot env
	//						ret = FIRMWARE_env_make(_fw_make_cfg->uboot_env, flash_cfg->size, block_cfg->file);
	//						assert(0 == ret);
	//					}

					FIRMWARE_GET_FILE_SIZE(block_cfg->file, block_size);
					if(block_size > flash_cfg->size)
					{
						printf("\033[31;1mError!!! %s %d exceed max size [%u] \033[0m\n", block_cfg->file, block_size, flash_cfg->size);
						assert(0);
					}

					fid = fopen(block_cfg->file, "rb");
					if(fid)
					{
						ret =  fread((char *)fw_file + block->data_offset, 1, flash_cfg->size, fid);
						fclose(fid);
						block->data_size = ret;

						// offset to next block
						ret += 64 * 1024 - 1;
						ret /= 64 * 1024;
						ret *= 64 * 1024; // align to 128k
						fw_file_offset += ret;
						fw_buf_offset += block->data_size;
						fw_header->block_cnt++;
					}
				}
			}
		}
		fw_header->fwsize = fw_file_offset;
		// put md5
		//memset(fw_header->md5_sum, 0, sizeof(fw_header->md5_sum));
		//fw_md5 = md5sum_buffer(fw_file, fw_buf_offset);
		//printf("bom:buf offset=%u \n", fw_buf_offset);
		//printf("bom:md51 buffer\t%s\r\n", fw_md5);

		if (NULL != moduleFw_md5)
		{
			memset(fw_header->ModuleFwMd5Sum, 0, sizeof(fw_header->ModuleFwMd5Sum));
			memcpy(fw_header->ModuleFwMd5Sum, moduleFw_md5, 32);
		}

#if 1
		memset(fw_header->md5_sum, 0, sizeof(fw_header->md5_sum));
		fw_md5 = md5sum_buffer(fw_file, fw_file_offset);
		printf("bom:file offset=%u \n", fw_file_offset);
		printf("bom:md51 buffer\t%s\r\n", fw_md5);
#endif

		memcpy(&(fw_header->md5_sum[32]), fw_md5, 32);
		printf("bom:md5_sum=%s \n", &(fw_header->md5_sum[32]));
		ret = firmware_generate_file(fw_file_name, fw_file, fw_file_offset);
		assert(0 == ret);
		fw_md5 = md5sum_file(fw_file_name);
		printf("bom:md5 file\t%s\r\n", fw_md5);

		free(fw_file);
		fw_file = NULL;

		if(ret_file)
		{
            snprintf(ret_file, ret_file_buf_len, "%s", fw_file_name);
		}
		return 0;
	}
	return 0;
}

int firmware_make_encrypted_rom(const char* path, const char* ext_name, char* ret_file, size_t ret_file_buf_len)
{
	int i = 0;
	int ii = 0;
	int ret = 0;

	void* fw_file = NULL;
	unsigned int fw_file_offset = 0;

	unsigned int fw_buf_offset = 0;
	FwHeader_encrypt_t* fw_header = NULL;
	char fw_file_name[256];
	char fw_base_name[128];
	FwVersion_t fw_ver;
	FwVersionLimit_t fw_ver_limit;
	char* fw_md5 = NULL;
	char version[256];
	char cmd[512];
	void *encrypt_buf;

	memset(&fw_ver, 0, sizeof(fw_ver));
	memset(&fw_ver_limit, 0, sizeof(fw_ver_limit));
	fw_ver.major = SWVER_MAJ;
	fw_ver.minor = SWVER_MIN;
	fw_ver.revision = SWVER_REV;
	snprintf(fw_ver.extend, sizeof(fw_ver.extend), "%s", SWVER_EXT);

	fw_ver_limit.low_version.major = SWVER_LIMIT_LMAJ;
	fw_ver_limit.low_version.minor = SWVER_LIMIT_LMIN;
	fw_ver_limit.low_version.revision = SWVER_LIMIT_LREV;
	snprintf(fw_ver_limit.low_version.extend, sizeof(fw_ver_limit.low_version.extend), SWVER_LIMIT_LEXT);
	fw_ver_limit.high_version.major = SWVER_LIMIT_HMAJ;
	fw_ver_limit.high_version.minor = SWVER_LIMIT_HMIN;
	fw_ver_limit.high_version.revision = SWVER_LIMIT_HREV;
	snprintf(fw_ver_limit.high_version.extend, sizeof(fw_ver_limit.high_version.extend), SWVER_LIMIT_HEXT);

	FILE* fid = NULL;

	if(g_fw_make_cfg)
	{
		fw_file = calloc(sizeof(FwHeader_encrypt_t) + g_fw_make_cfg->flash_size, 1);
		memset(fw_file,0,sizeof(FwHeader_encrypt_t) + g_fw_make_cfg->flash_size);
		//firmware_fill_rand(fw_file, fw_sz);
		fw_header = (FwHeader_encrypt_t*)fw_file; // header at the beginning of the data
		// make the header
		snprintf(fw_file_name, sizeof(fw_file_name),
			"%s/%s.%s",
			path,
			firmware_mk_encrypted_base_header(
				g_fw_make_cfg->file_magic,
				g_fw_make_cfg->file_prefix,
				g_fw_make_cfg->dev_model,
				NULL,
				fw_ver,
				fw_ver_limit,
				fw_header,
				fw_base_name, sizeof(fw_base_name)),
			ext_name);


		// offset to payload area
		fw_file_offset = sizeof(FwHeader_encrypt_t);
		fw_buf_offset = sizeof(FwHeader_encrypt_t);
		snprintf(version, sizeof(version), "%d.%d.%d%s", SWVER_MAJ, SWVER_MIN, SWVER_REV, SWVER_TEST_EXT);
		snprintf(cmd, sizeof(cmd), "echo \"%s\" > %s/Version\n", version, path);
		printf("%s \n", cmd);

		ret = system(cmd);

		// foreach all the blocks
		for(i = 0; i < g_fw_make_cfg->flash_cnt; ++i)
		{
			FwFlashCfg_t* const flash_cfg = g_fw_make_cfg->flash_cfg + i;
			//printf("flash_cfg->block_cnt = %d\r\n", flash_cfg->block_cnt);
			for(ii = 0; ii < flash_cfg->block_cnt; ++ii)
			{
				FwBlockCfg_t* const block_cfg = flash_cfg->block_cfg + ii;
				//printf("block_cfg->mk_rom = %d\r\n", flash_cfg->block_cnt);
				if(block_cfg->mk_rom)
				{
					FwBlock_t* const block = fw_header->block + fw_header->block_cnt;
					int block_size = 0;

					// need to make rom
					snprintf(block->name, sizeof(block->name), "%s", block_cfg->name);
					snprintf(block->flash, sizeof(block->flash), "%s", flash_cfg->name);
					block->flash_offset = block_cfg->flash_offset;
					block->data_offset = fw_file_offset;
					block->data_size = 0;

	//					printf("block=%d name=%s size=%d/%d\r\n", fw_header->block_cnt, block->name, block->data_size, flash_cfg->size);
	//					if(0 == strcmp(block_cfg->name, "ubootenv")){
	//						// make the u-boot env
	//						ret = FIRMWARE_env_make(_fw_make_cfg->uboot_env, flash_cfg->size, block_cfg->file);
	//						assert(0 == ret);
	//					}

					FIRMWARE_GET_FILE_SIZE(block_cfg->file, block_size);
					block_size = FIRMWARE_ALIGN(block_size);
					if(block_size > flash_cfg->size)
					{
						printf("\033[31;1mError!!! %s %d exceed max size [%u] \033[0m\n", block_cfg->file, block_size, flash_cfg->size);
						assert(0);
					}

					fid = fopen(block_cfg->file, "rb");
					if(fid)
					{

						encrypt_buf = calloc(flash_cfg->size, 1);
						if (encrypt_buf == NULL) {
							printf("\033[31;1mError!!! out of memory \033[0m\n");
							exit(-1);
						}
						ret =  fread(encrypt_buf, 1, flash_cfg->size, fid);
						if (ret <= 0) {
							printf("\033[31;1m read file Error!!!\033[0m\n");
							exit(-1);
						}

						firmware_encrypt((char *)fw_file + block->data_offset, encrypt_buf, block_size);

						free(encrypt_buf);

						fclose(fid);

						block->data_size = block_size;
						// offset to next block
						block_size += 64 * 1024 - 1;
						block_size /= 64 * 1024;
						block_size *= 64 * 1024; // align to 128k
						fw_file_offset += block_size;
						fw_buf_offset += block->data_size;
						fw_header->block_cnt++;
					}
				}
			}
		}

		fw_header->fwsize = fw_file_offset;
		// put md5
		//memset(fw_header->md5_sum, 0, sizeof(fw_header->md5_sum));
		//fw_md5 = md5sum_buffer(fw_file, fw_buf_offset);
		//printf("bom:buf offset=%u \n", fw_buf_offset);
		//printf("bom:md51 buffer\t%s\r\n", fw_md5);
#if 1
		memset(fw_header->md5_sum, 0, sizeof(fw_header->md5_sum));
		fw_md5 = md5sum_buffer(fw_file, fw_file_offset);
		printf("bom:file offset=%u \n", fw_file_offset);
		printf("bom:md51 buffer\t%s\r\n", fw_md5);
#endif

		// MD5
		firmware_encrypt(&(fw_header->md5_sum[32]), fw_md5, 32);

		printf("bom:md5_sum=%s \n", fw_header->md5_sum);
		ret = firmware_generate_file(fw_file_name, fw_file, fw_file_offset);
		assert(0 == ret);
		fw_md5 = md5sum_file(fw_file_name);
		printf("bom:md5 file\t%s\r\n", fw_md5);

		free(fw_file);
		fw_file = NULL;

		if(ret_file)
		{
            snprintf(ret_file, ret_file_buf_len, "%s", fw_file_name);
		}
		return 0;
	}
	return 0;
}
int firmware_make_bin(const char* path, const char* ext_name, const char* ext_flag, char* ret_file, size_t ret_file_buf_len)
{
	int i = 0, ii = 0;
	int ret = 0, total_size = 0;
	void* fw_file = NULL;
	int fw_file_offset = 0;

	char fw_file_name[256];
	char fw_file_bname[128];
	FwHeader_t fw_header;
	FwVersion_t fw_ver;
	FwVersionLimit_t fw_ver_limit;
	memset(&fw_ver, 0, sizeof(fw_ver));
	memset(&fw_ver_limit, 0, sizeof(fw_ver_limit));
	fw_ver.major = SWVER_MAJ;
	fw_ver.minor = SWVER_MIN;
	fw_ver.revision = SWVER_REV;
	snprintf(fw_ver.extend, sizeof(fw_ver.extend), "%s", SWVER_EXT);
	char ext[32] = {0};
	if(ext_flag && strnlen(ext_flag, MAX_PATH_LEN) > 0)
	{
		snprintf(ext, sizeof(ext), "%s", ext_flag);
	}
	char* fw_md5 = NULL;
	char* fw_str = NULL;
	FILE* fid = NULL;
	if(g_fw_make_cfg)
	{
		fw_file = calloc(g_fw_make_cfg->flash_size, 1);

		memset(fw_file, 0xFF, g_fw_make_cfg->flash_size);
		fw_file_offset = 0;

		snprintf(fw_file_name, sizeof(fw_file_name),
			"%s/%s.%s",
			path,
			firmware_mk_base_header(
				g_fw_make_cfg->file_magic,
				g_fw_make_cfg->file_prefix,
				g_fw_make_cfg->dev_model,
				ext,
				fw_ver, fw_ver_limit,
				&fw_header,
				fw_file_bname, sizeof(fw_file_bname)),
				ext_name);

		// foreach all the blocks
		printf("flash_cnt:%d\r\n", g_fw_make_cfg->flash_cnt);
		for(i = 0; i < g_fw_make_cfg->flash_cnt; ++i)
		{
			FwFlashCfg_t* const flash_cfg = g_fw_make_cfg->flash_cfg + i;
			for(ii = 0; ii < flash_cfg->block_cnt; ++ii)
			{
				FwBlockCfg_t* const block_cfg = flash_cfg->block_cfg + ii;
				int block_size = 0;
				if(block_cfg->mk_bin)
				{
					//printf("block_cfg->file:%s-%d\r\n", block_cfg->file, flash_cfg->size);
					FIRMWARE_GET_FILE_SIZE(block_cfg->file, block_size);
					total_size = flash_cfg->size;
					if (strcmp(block_cfg->name, "kernel") == 0 || strcmp(block_cfg->name, "kernel2") == 0)
					{
						total_size -= 4;
					}
					if(block_size > total_size)
					{
						//8M flashkernel24KB
						if (strcmp(block_cfg->name, "kernel2") != 0 && flash_cfg->size != 0x1000)
						{
							printf("%s %d exceed max size [%d-4]\n", block_cfg->file, block_size, total_size);
							assert(0);
						}
					}
					fid = fopen(block_cfg->file, "rb+");
					if(fid)
					{
						// ful-fill the firmware file
						printf("offset:%d+%u=%u---%u\r\n",fw_file_offset, block_cfg->flash_offset, fw_file_offset + block_cfg->flash_offset, flash_cfg->size);
						ret =  fread((char *)fw_file + fw_file_offset + block_cfg->flash_offset, 1, flash_cfg->size, fid);
						if(ret <= 0){
							printf("%s\r\n", strerror(errno));
						}
						assert(ret > 0);
						printf("bin %s size = %d\r\n", block_cfg->name, ret);
						fclose(fid);
						if (strcmp(block_cfg->name, "kernel") == 0 || strcmp(block_cfg->name, "kernel2") == 0)
						{
							//8M flashkernel24KB WORK
							if (flash_cfg->size != 0x1000)
							{
								fw_str = (char *)fw_file;
								fw_str[fw_file_offset + block_cfg->flash_offset + flash_cfg->size - 4] = 'W';
								fw_str[fw_file_offset + block_cfg->flash_offset + flash_cfg->size - 3] = 'O';
								fw_str[fw_file_offset + block_cfg->flash_offset + flash_cfg->size - 2] = 'R';
								fw_str[fw_file_offset + block_cfg->flash_offset + flash_cfg->size - 1] = 'K';
							}
						}
#if (defined(SUPPORT_FAST_BOOT) && defined(ENV_CHECK_ADDR))
#if defined(Anyka)
						if (strcmp(block_cfg->name, "FLAG") == 0)
#else
						if (strcmp(block_cfg->name, "ubootenv") == 0)
#endif
						{
							printf("set WORK in env(%x) @ ENV_CHECK_ADDR(%x)\n", ENV_CHECK_ADDR, flash_cfg->size);
							//8M flashkernel24KB WORK
							if (flash_cfg->size >= ENV_CHECK_ADDR + 4)
							{
								fw_str = (char *)fw_file;
								fw_str[fw_file_offset + block_cfg->flash_offset + ENV_CHECK_ADDR + 0] = 'A';
								fw_str[fw_file_offset + block_cfg->flash_offset + ENV_CHECK_ADDR + 1] = '1';
								fw_str[fw_file_offset + block_cfg->flash_offset + ENV_CHECK_ADDR + 2] = 'O';
								fw_str[fw_file_offset + block_cfg->flash_offset + ENV_CHECK_ADDR + 3] = 'K';
							}
							else
							{
								printf("ERROR ENV_CHECK_ADDR(%x) > env(%x)\n", ENV_CHECK_ADDR, flash_cfg->size);
								assert(0);
							}
						}
#endif
					}
				}
			}
			fw_file_offset += flash_cfg->size;
		}

		ret = firmware_generate_file(fw_file_name, fw_file, g_fw_make_cfg->flash_size);
		assert(0 == ret);

		fw_md5 = md5sum_buffer(fw_file, g_fw_make_cfg->flash_size);
		printf("md5 buffer\t%s\r\n", fw_md5);
		fw_md5 = md5sum_file(fw_file_name);
		printf("md5 file\t%s\r\n", fw_md5);

		free(fw_file);
		fw_file = NULL;

		if(ret_file){
            snprintf(ret_file, ret_file_buf_len, "%s", fw_file_name);
        }
		return 0;
	}
	return -1;
}

int firmware_make_bin_ex(const char* path, const char* ext_name, const char* ext_flag, char* ret_file, size_t ret_file_buf_len)
{
	int i = 0, ii = 0;
	int ret = 0, total_size = 0;
	void* fw_file = NULL;
	int fw_file_offset = 0;

	char fw_file_name[256];
	char fw_file_bname[128];
	FwHeader_t fw_header;
	FwVersion_t fw_ver;
	FwVersionLimit_t fw_ver_limit;
	memset(&fw_ver, 0, sizeof(fw_ver));
	memset(&fw_ver_limit, 0, sizeof(fw_ver_limit));
	fw_ver.major = SWVER_MAJ;
	fw_ver.minor = SWVER_MIN;
	fw_ver.revision = SWVER_REV;
	snprintf(fw_ver.extend, sizeof(fw_ver.extend), "%s", SWVER_EXT);
	char ext[32] = {0};
	if(ext_flag && strnlen(ext_flag, MAX_PATH_LEN) > 0)
	{
		snprintf(ext, sizeof(ext), "%s", ext_flag);
	}
	char* fw_md5 = NULL;
	char* fw_str = NULL;
	FILE* fid = NULL;
	if(g_fw_make_cfg)
	{
		fw_file = calloc(g_fw_make_cfg->flash_size, 1);

		memset(fw_file, 0xFF, g_fw_make_cfg->flash_size);
		fw_file_offset = 0;

		snprintf(fw_file_name, sizeof(fw_file_name),
			"%s/%s.%s",
			path,
			firmware_mk_base_header(
				g_fw_make_cfg->file_magic,
				g_fw_make_cfg->file_prefix,
				g_fw_make_cfg->dev_model,
				ext,
				fw_ver, fw_ver_limit,
				&fw_header,
				fw_file_bname, sizeof(fw_file_bname)),
				ext_name);

		// foreach all the blocks
		printf("flash_cnt:%d\r\n", g_fw_make_cfg->flash_cnt);
		for(i = 0; i < g_fw_make_cfg->flash_cnt; ++i)
		{
			FwFlashCfg_t* const flash_cfg = g_fw_make_cfg->flash_cfg + i;
			for(ii = 0; ii < flash_cfg->block_cnt; ++ii)
			{
				FwBlockCfg_t* const block_cfg = flash_cfg->block_cfg + ii;
				int block_size = 0;
				if(block_cfg->mk_bin)
				{
					//printf("block_cfg->file:%s-%d\r\n", block_cfg->file, flash_cfg->size);
					FIRMWARE_GET_FILE_SIZE(block_cfg->file, block_size);
					total_size = flash_cfg->size;
					if (strcmp(block_cfg->name, "kernel") == 0 || strcmp(block_cfg->name, "kernel2") == 0)
					{
						total_size -= 4;
					}
					if(block_size > total_size)
					{
						printf("%s %d exceed max size [%d-4]\n", block_cfg->file, block_size, total_size);
						assert(0);
					}
					fid = fopen(block_cfg->file, "rb+");
					if(fid)
					{
						// ful-fill the firmware file
						//printf("offset:%d+%d=%d---%d\r\n",fw_file_offset, block_cfg->flash_offset, fw_file_offset + block_cfg->flash_offset, flash_cfg->size);
						ret =  fread((char *)fw_file + fw_file_offset + block_cfg->flash_offset, 1, flash_cfg->size, fid);
						if(ret <= 0){
							printf("%s\r\n", strerror(errno));
						}
						assert(ret > 0);
						printf("bin %s size = %d\r\n", block_cfg->name, ret);
						fclose(fid);
						if(strcmp(block_cfg->name, "kernel") == 0 || strcmp(block_cfg->name, "kernel2") == 0)
						{
							fw_str = (char *)fw_file;
							fw_str[fw_file_offset + block_cfg->flash_offset + flash_cfg->size - 4] = 'W';
							fw_str[fw_file_offset + block_cfg->flash_offset + flash_cfg->size - 3] = 'O';
							fw_str[fw_file_offset + block_cfg->flash_offset + flash_cfg->size - 2] = 'R';
							fw_str[fw_file_offset + block_cfg->flash_offset + flash_cfg->size - 1] = 'K';
						}
#if (defined(SUPPORT_FAST_BOOT) && defined(ENV_CHECK_ADDR))
						if (strcmp(block_cfg->name, "ubootenv") == 0)
						{
							printf("set WORK in env(%x) @ ENV_CHECK_ADDR(%x)\n", ENV_CHECK_ADDR, flash_cfg->size);
							//8M flashkernel24KB WORK
							if (flash_cfg->size > ENV_CHECK_ADDR + 4)
							{
								fw_str = (char *)fw_file;
								fw_str[fw_file_offset + block_cfg->flash_offset + ENV_CHECK_ADDR + 0] = 'A';
								fw_str[fw_file_offset + block_cfg->flash_offset + ENV_CHECK_ADDR + 1] = 'W';
								fw_str[fw_file_offset + block_cfg->flash_offset + ENV_CHECK_ADDR + 2] = 'O';
								fw_str[fw_file_offset + block_cfg->flash_offset + ENV_CHECK_ADDR + 3] = 'K';
							}
							else
							{
								printf("ERROR ENV_CHECK_ADDR(%x) > env(%x)\n", ENV_CHECK_ADDR, flash_cfg->size);
								assert(0);
							}
						}
#endif
					}
				}
			}
			fw_file_offset += flash_cfg->size;
		}

		ret = firmware_generate_file(fw_file_name, fw_file, g_fw_make_cfg->flash_size);
		assert(0 == ret);

		fw_md5 = md5sum_buffer(fw_file, g_fw_make_cfg->flash_size);
		printf("md5 buffer\t%s\r\n", fw_md5);
		fw_md5 = md5sum_file(fw_file_name);
		printf("md5 file\t%s\r\n", fw_md5);

		free(fw_file);
		fw_file = NULL;

		if(ret_file){
            snprintf(ret_file, ret_file_buf_len, "%s", fw_file_name);
        }
		return 0;
	}
	return -1;
}
