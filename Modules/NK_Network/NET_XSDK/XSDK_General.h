#include "NK_Export.h"
#include "n1_def.h"

#include <kp2p/p2psdk.h>

typedef enum
{
	EN_PROTOCOL_KP2P,		/// KP2P
	EN_PROTOCOL_ONENET,		/// OneNet
	EN_PROTOCOL_AWS,		/// AWS
	EN_PROTOCOL_N1,			/// N1
	EN_PROTOCOL_UNKOWN,
} enPROTOCOL_TYPE;

typedef struct tagNET_TALK_
{
	enPROTOCOL_TYPE enType;
	int bFistCallin;
	pstXAPIHANDLE pXapiHandle;
	CBMediaProc pfMediaCallBk;
	union
	{
		NK_N1MediaPackage *pstFrameHead_N1;
		kp2p_frame_head_t *pstFrameHead_P2P;
	};
}stNET_TALK, *pstNET_TALK;

typedef struct byPassFrame{
	int frameType;
	int dataSize;
	char data[0];
}ST_BYPASS_FRAME, *LP_BYPASS_FRAME;

///***APP***///
typedef struct PushAlarmParam
{
	int nPushType;
	int version;
	int Reverse;
}ST_PUSHALARM_PARAM, *LP_PUSHALARM_PARAM;

void *General_Talk_CallIn(pstNET_TALK talk_ctx, NK_PVoid session, NK_UInt32 channel, NK_Int *errno_num);
int General_Talk_Recv(pstNET_TALK talk_ctx, const void *data, size_t data_size);
int General_Talk_Hangup(pstNET_TALK talk_ctx);
