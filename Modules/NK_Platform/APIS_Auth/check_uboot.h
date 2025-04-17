#ifndef _CHECK_UBOOT_H_
#define _CHECK_UBOOT_H_

#ifdef __cplusplus
extern "C" {
#endif

#define UBOOT_ODM_VERSION				(0x10000000)
#define UBOOT_ODM_MATCHCORE				(0x26997390)
#define UBOOT_ODM_TAG_0					('J')
#define UBOOT_ODM_TAG_1					('U')
#define UBOOT_ODM_TAG_2					('O')
#define UBOOT_ODM_TAG_3					('T')
#define UBOOT_PARTITION					("/dev/mtd0")
#define UBOOT_PARTITION_CUSTOM_SIZE		(4096)


/* 
1.md5
2.JUOT
3.md5
4.md55~8
*/

/* 
1.JUOTmd5
3.md5
4.md55~8md5
*/
typedef struct nk_uboot_odm_header
{
	int verison;		//0x10000000
	int dataSize;		//fillv1
	char md5[4];		//UOT( UBOOT ODM TAG)md5MD54Byte
	int reserved;
}NK_UBOOT_ODM_H_S;

typedef struct nk_uboot_odm_datav1
{
	unsigned int spMatchCode;
	char model[64];
}NK_UBOOT_ODM_DV1_S;

typedef struct nk_uboot_odm
{
	NK_UBOOT_ODM_H_S header;
	union
	{
		NK_UBOOT_ODM_DV1_S dataV1;
		char pad[4080];     //4096 - sizeof(header)
	};
}NK_UBOOT_ODM_D_S;
unsigned int NK_Check_UbootCustom();

#ifdef __cplusplus
}
#endif

#endif

