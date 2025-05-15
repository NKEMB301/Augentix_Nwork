
#ifndef NK_NET_XSDK_N1_MEDIA_H_
#define NK_NET_XSDK_N1_MEDIA_H_

#ifdef __cplusplus
extern "C"{
#endif

NK_N1Error
OnSnapshot(NK_Int channel_id, NK_Size width, NK_Size height, NK_PByte pic, NK_Size *size);

/// @brief 
NK_N1Error
OnLiveConnected(NK_N1LiveSession *Session, NK_PVoid ctx);

NK_N1Error
OnLiveDisconnected(NK_N1LiveSession *Session, NK_PVoid ctx);

NK_SSize
OnLiveReadFrame(NK_N1LiveSession *Session, NK_PVoid ctx, NK_N1DataPayload *payload_type, NK_UInt32 *ts_ms, NK_PByte *data_r, NK_N1VideoFrameType *frametype);

NK_N1Error
OnLiveAfterReadFrame(NK_N1LiveSession *Session, NK_PVoid ctx, NK_PByte *data_r, NK_Size size);

#if 0
NK_Boolean
TwoWayTalkOnCalled(NK_PVoid ctx, NK_Int chid);

NK_Void
TwoWayTalkOnRecv(NK_PVoid ctx, NK_Int chid, NK_N1MediaPackage *Package, NK_PByte data, NK_Size len);

NK_Void
TwoWayTalkOnHungUp(NK_PVoid ctx, NK_Int chid);
#endif

#ifdef __cplusplus
}
#endif

#endif
