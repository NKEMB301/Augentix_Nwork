
#ifndef __SECUREDAT_H__
#define __SECUREDAT_H__
#ifdef __cplusplus
extern "C" {
#endif

#define UC_SN_MAX_LEN (32)
#define UC_SD_BLK_SIZ (8192)
#define UC_SD_BLK_SIZ_V4 (512)

#define UC_SD_BLK_SIZ_CAMPATION (256)

enum{
	UC_ENCRYP_CHIP_TYPE_NONE = 0,
	UC_ENCRYP_CHIP_TYPE_AT88,
	UC_ENCRYP_CHIP_TYPE_LIC2,
	UC_ENCRYP_CHIP_TYPE_24C02,
	UC_ENCRYP_CHIP_TYPE_OTP,
	UC_ENCRYP_CHIP_TYPE_CNT,
};

typedef struct {
	unsigned int  MdlMark[2];   //Model Value, Default: 0.
	unsigned int  ODMMark[2];   //ODM Value, Marked for ODM Model.
	unsigned char UserMac[8];   //Fill MAC Address Value, If ODM User Offer Theirs.
	unsigned char UserWMac[8];  //Fill Wireless MAC Address Value, If ODM User Offer Theirs.
	unsigned char SNumber[32];  //Serial Number.
	unsigned char UserKey[1024];
	unsigned char UserUid[1024];
	unsigned char UserDid[1024];
} NK_UC_SNumberData_S;

extern int UC_SNumberInitEx(unsigned int Sgn1, unsigned int Sgn2, char *RawData, int RawDataLen, char *OtpData, int OtpDataLen);
extern int UC_SNumberChkOTP(void);
extern int UC_SNumberExit(void);
extern int UC_SNumberGetData(NK_UC_SNumberData_S *data);
extern int UC_SNumberDataGenEX(NK_UC_SNumberData_S *data, char *RawData, int RawDataLen, char *OtpData, int OtpDataLen);

///  UC_SD_BLK_SIZ_V4 512UserKey,UserUid,UserDid 128
extern int UC_SNumberDataGenV4(NK_UC_SNumberData_S *data, char *RawData, int RawDataLen, char *OtpData, int OtpDataLen);

/// 
extern int UC_SNumberInit(unsigned int Sgn1, unsigned int Sgn2);
extern int UC_SNumberSet(const char *sn, int len);
//RawData len must biggger then 256
extern int UC_SNumberDataGen(NK_UC_SNumberData_S *data, char *RawData, int RawDataLen, char *OtpData, int OtpDataLen);
extern int UC_SNumberGet(char* sn, int len);
extern int UC_SNumberChk(void);
extern int UC_SNAuthenChk(void);
extern int UC_SNGetODMNumber(unsigned int *odm1, unsigned int *odm2);
extern int UC_SNgetData(char *ret_data, int *len);
extern int UC_SNgetDecipherData(char *ret_data, int *len);

#ifdef __cplusplus
};
#endif
#endif //__SECUREDAT_H__

