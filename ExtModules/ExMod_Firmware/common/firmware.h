
#ifndef __FIRMWARE_UPGARDE_H__
#define __FIRMWARE_UPGARDE_H__

#ifndef uint32_t
typedef unsigned int 	uint32_t;
#endif
#ifndef uint8_t
typedef unsigned char uint8_t;
#endif

typedef struct FwVersion
{
	int major, minor, revision;
	char extend[32];
}FwVersion_t;

typedef struct FwVersionLimit
{
	FwVersion_t low_version;
	FwVersion_t high_version;
}FwVersionLimit_t;

typedef struct FwTime
{
	int year, mon, mday;
	int hour, min, sec;
}FwTime_t;

typedef struct FwBlock
{
	char name[32];
	char flash[32];
	uint32_t flash_offset;
	// in firmware file
	uint32_t data_size;
	uint32_t data_offset;
}FwBlock_t;

#define FIRMWARE_HEADER_SIZE (256 * 1024)
typedef struct FwHeader
{
	union
	{
		uint8_t pad[FIRMWARE_HEADER_SIZE];
		struct
		{
			uint8_t pad1[64]; // 128 bytes forbidden zeros
			char magic[64]; // the magic string
			uint8_t pas2[60]; ///4fwsize
			uint32_t fwsize;  ///128K
			FwVersion_t version;
			FwVersionLimit_t version_limit;
			FwTime_t release_time;
			int block_cnt;
			FwBlock_t block[16]; // reseved 16 block, generally use 6 in dvr
			char soc[64];
			// sum check
			// make file -> md5 sum -> put md5 to file -> get md5 from file -> clear md5 sum -> md5 match
			char md5_sum[64]; // clear this bytes when sum check the file
			char oemNumber[32];
			char ModuleFwMd5Sum[32];
		};
	};
}FwHeader_t,stFWHEADER,*pstFWHEADER;

#define FIRMWARE_ENCRYPT_HEADER_SIZE (16 * 1024)
#define FIRMWARE_ENCRYPT_HEADER_VER	2
typedef struct FwHeader_encrypt // 
{
	union
	{
		uint8_t pad[FIRMWARE_ENCRYPT_HEADER_SIZE];
		struct
		{
			uint32_t fhver; // 
			uint8_t pad1[60]; // 60 bytes forbidden zeros
			char magic[64]; // the magic string
			uint8_t pas2[60]; ///4fwsize
			uint32_t fwsize;  ///128K
			FwVersion_t version;
			FwVersionLimit_t version_limit;
			FwTime_t release_time;
			int block_cnt;
			FwBlock_t block[16]; // reseved 16 block, generally use 6 in dvr
			char soc[64];
			// sum check
			// make file -> md5 sum -> put md5 to file -> get md5 from file -> clear md5 sum -> md5 match
			char md5_sum[64]; // clear this bytes when sum check the file
			char oemNumber[32];
			char ModuleFwMd5Sum[32];
		};
	};
}FwHeader_encrypt_t,stFWHEADER_encrypt,*pstFWHEADER_encrypt;


#endif
