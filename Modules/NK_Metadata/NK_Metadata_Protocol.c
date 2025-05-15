#include "NK_Export.h"

NK_Int NK_METADATA_ReadProtocol(pstCFG_PROTOCOLINFO pConfigProtocol)
{
	NK_EXPECT_RETURN_VAL(pConfigProtocol, -1);
	pConfigProtocol->bInitOnvif = NK_METADATA_GetBoolean("$.Protocol.InitOnvif", 0);
	pConfigProtocol->bRtmpEnable = NK_METADATA_GetBoolean("$.Protocol.RTMPClinet.Enabled", 0);
	NK_METADATA_GetString("$.Protocol.RTMPClinet.Url", pConfigProtocol->stRtmpUrl, sizeof(pConfigProtocol->stRtmpUrl), "");

	return 0;
}

NK_Int NK_METADATA_SaveProtocol(pstCFG_PROTOCOLINFO pConfigProtocol)
{
	NK_EXPECT_RETURN_VAL(pConfigProtocol, -1);

	NK_METADATA_UpdateBoolean("$.Protocol.InitOnvif", pConfigProtocol->bInitOnvif);
	NK_METADATA_UpdateBoolean("$.Protocol.RTMPClinet.Enabled", pConfigProtocol->bRtmpEnable);
	NK_METADATA_UpdateString("$.Protocol.RTMPClinet.Url", pConfigProtocol->stRtmpUrl);

	return NK_METADATA_CheckAndSave();
}

NK_Int NK_METADATA_ReadP2P(pstCFG_P2PINFO pConfigP2P)
{
	NK_EXPECT_RETURN_VAL(pConfigP2P, -1);

	NK_METADATA_GetString("$.Product.ODM.Protocol.P2P.AppBound", pConfigP2P->strAppBound, sizeof(pConfigP2P->strAppBound), "");
	NK_METADATA_GetString("$.Product.ODM.Protocol.P2P.P2PMod", pConfigP2P->strP2PMod, sizeof(pConfigP2P->strP2PMod), "");

	return 0;
}

NK_Int NK_METADATA_SaveP2P(pstCFG_P2PINFO pConfigP2P)
{
	NK_EXPECT_RETURN_VAL(pConfigP2P, -1);

	NK_METADATA_UpdateString("$.Product.ODM.Protocol.P2P.AppBound", pConfigP2P->strAppBound);
	NK_METADATA_UpdateString("$.Product.ODM.Protocol.P2P.P2PMod", pConfigP2P->strP2PMod);

	return NK_METADATA_CheckAndSave();
}
