#ifndef NK_NET_XAPI_ERRNO_H_
#define NK_NET_XAPI_ERRNO_H_

/************************************************************************/
/* 
   41
*/
/************************************************************************/

#define 	XAPI_SUCCESS					0x00000000	  		  //
#define 	XAPI_FAILURE					-1					  //
#define 	XAPI_ERR_ENCRYPT_IC_NO_MATCH	0x10000001			  //
#define 	XAPI_ERR_ENCRYPT_IC_NO_FIND		0x10000002            //
#define 	XAPI_ERR_DEVICE_NOT_OPENED		0x10000003            //
#define 	XAPI_ERR_DEVICE_NOT_STARTED		0x10000004            //
#define 	XAPI_ERR_MEMORY_ALLOC			0x10000005            //
#define 	XAPI_ERR_INVALID_HANDLE			0x10000006            //
#define 	XAPI_ERR_INVALID_PARAM			0x10000007            //
#define 	XAPI_ERR_UNKNOW_COMMNAD			0x10000008            //
#define 	XAPI_ERR_TIMEOUT				0x10000009            //
#define 	XAPI_ERR_READDATA_FAILED		0x1000000a            //
#define 	XAPI_ERR_DATA_TOO_BIG			0x1000000b            //
#define     XAPI_ERR_INVALID_CHANNEL        0x1000000c            //
#define     XAPI_ERR_FILE_OPEN_FAILED       0x1000000d            //
#define     XAPI_ERR_FILE_READ_FAILED       0x1000000e            //
#define     XAPI_ERR_FILE_WRITE_FAILED      0x1000000f            //
#define 	XAPI_ERR_LOGIN_USRNAME			0x10000010            //
#define 	XAPI_ERR_LOGIN_PSW				0x10000011            //
#define 	XAPI_ERR_NOT_SUPPORT			0x10000012            //
#define 	XAPI_ERR_CHANNEL_ID				0x10000013            //
#define		XAPI_ERR_SYSTEM_BUSY			0x10000014			  //
#define		XAPI_ERR_NO_FILE				0x10000015			  //
#define		XAPI_ERR_ILLEGAL_PARAM			0x10000016           //
#define     XAPI_ERR_UNINIT                 0x10000017           //
#define		XAPI_ERR_LOGOUT					0x10000018			 //
#define		XAPI_ERR_LOGOFF					0x10000019           //
#define     XAPI_ERR_RESTART                0x1000001a           //
#define     XAPI_ERR_RESTORE                0x1000001b           //
#define     XAPI_ERR_UPGRADE                0x1000001c           //
#define     XAPI_ERR_INVALID_DATA        	0x1000001d
//
#define     XAPI_ERR_INVALID_VENC_NUM			0x11000001 //
#define     XAPI_ERR_VENC_NUM_EXCEED_SYS		0x11000002 //
#define     XAPI_ERR_VENC_INVALID_STREAM_MODE	0x11000003 //
#define     XAPI_ERR_VENC_NOT_OPENED			0x11000004  //
#define     XAPI_ERR_VENC_VB_SETCONF			0x11000005  //
#define     XAPI_ERR_VENC_VB_INIT				0x11000006  //
#define     XAPI_ERR_VENC_SYS_SETCONF			0x11000007  //
#define     XAPI_ERR_VENC_SYS_INIT				0x11000008  //
#define     XAPI_ERR_VENC_CREATE_GROUP          0x11000009  //
#define     XAPI_ERR_VENC_CREATE_BINDINPUT      0x1100000A  //
#define     XAPI_ERR_VENC_VI_ENABLECHN          0x1100000B  //
#define     XAPI_ERR_VENC_MD_DISABLED           0x1100000C  //
#define     XAPI_ERR_VENC_NODATA			 	0x1100000D  //
//
//
#define     XAPI_ERR_INVALID_AENC_NUM       	0x12000001 //
//
//
//IO
//
//
#define     XAPI_ERR_PTZ_COMMAND_NOT_SUPPORT     0x13000001            //
#define     XAPI_ERR_PTZ_PROTOCOL_NOT_SUPPORT    0x13000002            //
#define     XAPI_ERR_PTZ_PARSE_FAILED            0x13000003            //
//
#define     XAPI_ERR_USER_INVALID_USERID         0x14000001            //ID
#define     XAPI_ERR_USER_NO_USER				 0x14000002            //
#define     XAPI_ERR_USER_INVALID_PASSWORD       0x14000003            //
#define     XAPI_ERR_USER_NO_RIGHT               0x14000004            //
#define     XAPI_ERR_USER_IP_NOT_MATCH			 0x14000005          //
#define     XAPI_ERR_USER_MAC_NOT_MATCH			 0x14000006          //

//
#define     XAPI_ERR_SOCKET_TIMEOUT					0x15000001
#define     XAPI_ERR_SOCKET_ERR						0x15000002//7 creat socket error.
#define     XAPI_ERR_BIND_ERR						0x15000003//8 connect to server error.
#define     XAPI_ERR_CONNECT_ERR					0x15000004//9 connect to server error.
#define     XAPI_ERR_SEND_ERR						0x15000005//10 send data error.
#define     XAPI_ERR_RECV_ERR						0x15000006//10 recv data error.
#define     XAPI_ERR_SOCKET_INVALID					0x15000007


//
#define XAPI_ERR_NOFIND_DISK			0x19000001 //
#define XAPI_ERR_DISK_NOT_EXIST			0x19000002 //
#define XAPI_ERR_DISK_NO_USBDISK		0x19000003 //
#define XAPI_ERR_DISK_FULL      		0x19000004 //
#define XAPI_ERR_DISK_UNMOUNTED         0x19000005
#define XAPI_ERR_DISK_OPERATE           0x19000006
#define XAPI_ERR_DISK_READ_ONLY         0x19000007
#define XAPI_ERR_DISK_WRITE             0x19000008

//
#define XAPI_ERR_NO_RECORD			0x1A000001 //
#define XAPI_ERR_NOT_IFRAME         0x1A000002 //IFrame
#define XAPI_ERR_PACKET_DATA        0x1A000003
//
#define XAPI_ERR_UPGRADE_WAITING             0x1B000001 //
#define XAPI_ERR_UPGRADING                   0x1B000002 //
#define XAPI_ERR_UPGRADE_FINDING_FILE        0x1B000003 //
#define XAPI_ERR_UPGRADE_SERVERTYPE			 0x1B000004 //
#define XAPI_ERR_UPGRADE_CHANNELNUM          0x1B000005 //
#define XAPI_ERR_UPGRADE_UNSUPPORT		 	 0x1B000006 //
#define XAPI_ERR_UPGRADE_NO_FILE			 0x1B000007 //
#define XAPI_ERR_UPGRADE_CRC_FAILED          0x1B000008 //CRC
#define XAPI_ERR_UPGRADE_FILE_READ           0x1B000009 //
#define XAPI_ERR_UPGRADE_NO_ITEM             0x1B00000A //
#define XAPI_ERR_UPGRADE_NO_USBDISK          0x1B00000B //
#define XAPI_ERR_UPGRADE_DISK_READ           0x1B00000C //
#define XAPI_ERR_UPGRADE_CPUTYPE			 0x1B00000D //CPU
#define XAPI_ERR_UPGRADE_SYSTEM_BUSY		 0x1B00000E //
#define XAPI_ERR_UPGRADE_INVALID_FILE        0x1B00000F //
#define XAPI_ERR_UPGRADE_ALLOC				 0x1B000010 //
#define XAPI_ERR_UPGRADE_DATA				 0x1B000011 //
#define XAPI_ERR_UPGRADE_OPEN                0x1B000012 //
#define XAPI_ERR_UPGRADE_WRITE               0x1B000013 //

//
#define XAPI_ERR_MBUF_NODATA				0x1C000001  //

//DDNS
#define XAPI_ERR_DDNS_CONNECT    0x1D000001	// 
#define XAPI_ERR_DDNS_DATA     	 0x1D000002	// 
#define XAPI_ERR_DDNS_RS      	 0x1D000003	// dns
#define XAPI_ERR_DDNS_EXISTED    0x1D000004	// ()

//
#define	XAPI_ERR_USER_CFG_NO_USER	0x1E000001		//

#endif
