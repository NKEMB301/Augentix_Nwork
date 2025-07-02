#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>
#include <errno.h>
#include "NK_KSecuredat.h"

#define NK_KSECUREDAT_TEST_FLAG

struct nk_info {
	unsigned int Sgn1;
	unsigned int Sgn2;
	char *RawData;
	int RawDataLen;
	char OtpData[64];
	int OtpDataLen;
};

#define NKDEV_IOCTL_MAGIC 'N'
#define NKDEV_IOCTL_INIT _IOW(NKDEV_IOCTL_MAGIC, 1, struct nk_info)
#define NKDEV_IOCTL_EXIT  _IO(NKDEV_IOCTL_MAGIC, 2)
#define NKDEV_IOCTL_GET  _IOR(NKDEV_IOCTL_MAGIC, 3, NK_UC_SNumberData_S)
#define NKDEV_IOCTL_CHK   _IO(NKDEV_IOCTL_MAGIC, 4)

#define NKDEV_NAME "/dev/nkdev"

static int nkdev_fd = -1;

static int _NkDevInit(void)
{
	int fd = nkdev_fd;
	if (fd < 0) {
		fd = open(NKDEV_NAME, O_RDWR);
		if (fd < 0) {
			printf("Failed to open device\n");
			return -1;
		}
		nkdev_fd = fd;
	}
	return fd;
}

static int _NkDevDeInit(void)
{
	int fd = nkdev_fd;
	if (fd > 0) {
		close(fd);
		nkdev_fd = -1;
	}
	return 0;
}

int NK_KSecuredatInit(unsigned int Sgn1, unsigned int Sgn2, char *RawData, int RawDataLen, char *OtpData, int OtpDataLen)
{
	struct nk_info nk_parm;
	int fd = _NkDevInit();
	if (fd < 0) {
		return -1;
	}

	memset(&nk_parm, 0, sizeof(struct nk_info));
	nk_parm.Sgn1 = Sgn1;
	nk_parm.Sgn2 = Sgn2;
	nk_parm.OtpDataLen = OtpDataLen;
	memcpy(nk_parm.OtpData, OtpData, OtpDataLen);

	nk_parm.RawDataLen = RawDataLen;
	nk_parm.RawData = calloc(1, RawDataLen);
	if(!nk_parm.RawData){
		return -1;
	}
	memcpy(nk_parm.RawData, RawData, RawDataLen);

	if (ioctl(fd, NKDEV_IOCTL_INIT, &nk_parm) < 0) {
		printf("ioctl NKDEV_IOCTL_INIT Failed\n");
		free(nk_parm.RawData);
		return -1;
	}
	
	free(nk_parm.RawData);
	
	printf("ioctl NKDEV_IOCTL_INIT passed\n");
	return 0;
}

int NK_KSecuredatExit(void)
{
	int fd = _NkDevInit();
	if (fd < 0) {
		return -1;
	}

	if (ioctl(fd, NKDEV_IOCTL_EXIT) < 0) {
		printf("ioctl NKDEV_IOCTL_EXIT Failed\n");
		return -1;
	}

	return 0;
}

int NK_KSecuredatGetData(NK_UC_SNumberData_S *data)
{
	NK_UC_SNumberData_S nk_data;
	int fd = _NkDevInit();
	if (fd < 0) {
		return -1;
	}

	memset(&nk_data, 0, sizeof(NK_UC_SNumberData_S));
	if (ioctl(fd, NKDEV_IOCTL_GET, &nk_data) < 0) {
		printf("ioctl NKDEV_IOCTL_GET Failed\n"); //-1:Operation not permitted
		return -1;
	}
	memcpy(data, &nk_data, sizeof(NK_UC_SNumberData_S));
	printf("SNumber(%s), UserKey(%s), UserUid(%s)\n", nk_data.SNumber, nk_data.UserKey, nk_data.UserUid);

	return 0;
}

int NK_KSecuredatChk(void)
{
	int ret = -1;
	int fd = _NkDevInit();
	if (fd < 0) {
		return -1;
	}

	if (ioctl(fd, NKDEV_IOCTL_CHK) < 0) {
		printf("ioctl NKDEV_IOCTL_CHK Failed\n");
		return -1;
	}

	return 0;
}

#ifdef SUPPORT_KSECUREDAT //

int UC_SNumberInitEx(unsigned int Sgn1, unsigned int Sgn2, char *RawData, int RawDataLen, char *OtpData, int OtpDataLen)
{
	return NK_KSecuredatInit(Sgn1, Sgn2, RawData, RawDataLen, OtpData, OtpDataLen);
}

int UC_SNumberInit(unsigned int Sgn1, unsigned int Sgn2)
{
	return -1;
}

int UC_SNumberSet(const char *sn, int len)
{
	return -1;
}

int UC_SNumberDataGen(NK_UC_SNumberData_S *data, char *RawData, int RawDataLen, char *OtpData, int OtpDataLen)
{
	return -1;
}

int UC_SNumberDataGenEX(NK_UC_SNumberData_S *data, char *RawData, int RawDataLen, char *OtpData, int OtpDataLen)
{
	return -1;
}

int UC_SNumberGet(char* sn, int len)
{
	NK_UC_SNumberData_S Data;
	memset(&Data, 0, sizeof(NK_UC_SNumberData_S));
	if(0 == NK_KSecuredatGetData(&Data) && sn && len > 0) {
		snprintf(sn, len, "%s", Data.SNumber);
		return 0;
	}
	return -1;
}

int UC_SNumberChk(void)
{
	return NK_KSecuredatChk();
}

int UC_SNumberChkOTP(void)
{
	return 0;
}

int UC_SNAuthenChk(void)
{
	return NK_KSecuredatChk();
}

int UC_SNumberExit(void)
{
	return NK_KSecuredatExit();
}

int UC_SNGetODMNumber(unsigned int *odm1, unsigned int *odm2)
{
	NK_UC_SNumberData_S Data;
	memset(&Data, 0, sizeof(NK_UC_SNumberData_S));
	if(0 == NK_KSecuredatGetData(&Data) && odm1 && odm2) {
		*odm1 = Data.ODMMark[0];
		*odm2 = Data.ODMMark[1];
		return 0;
	}
	return -1;
}

int UC_SNgetData(char *ret_data, int *len)
{
	return -1;
}

int UC_SNgetDecipherData(char *ret_data, int *len)
{
	return -1;
}

int UC_SNumberGetData(NK_UC_SNumberData_S *data)
{
	return NK_KSecuredatGetData(data);
}
#endif


