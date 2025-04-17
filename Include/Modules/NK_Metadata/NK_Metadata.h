
#ifndef __NK_METADATA_SERVICES__
#define __NK_METADATA_SERVICES__

#ifdef __cplusplus
extern "C"{
#endif

#include <NkMetadata/NkMetadata.h>
#include <NkMetadata/json_api.h>
#include "NK_MetadataStruct.h"

#define NK_METADATA_TEMPLATE_PATH   "/usr/local/metadata"   ///<  templateproduct 
#define NK_METADATA_WORK_PATH       "/etc/jffs2"   ///< 
#define NK_METADATA_JSON_PATH       "/etc/jffs2/json"   ///< json

NK_API NK_Int
NK_METADATA_ServicesStart();

/**
 * @brief 
 */
NK_API NK_Int
NK_METADATA_NightModeGetNumber(NK_PChar pIndexPath);

NK_API NK_Int
NK_METADATA_UpdateNightMode(NK_PChar pIndexPath, enLIGHTMODE lightMode);

NK_API NK_Int
NK_METADATA_SetNightMode(NK_PChar pIndexPath, enLIGHTMODE lightMode);

/**
 * @brief 
 */
NK_Boolean
NK_METADATA_HumanGetEnabled();

/**
 * @brief 
 */
NK_Boolean
NK_METADATA_MotionGetEnabled();

/**
 * @brief 
 */
NK_Boolean
NK_METADATA_PirGetEnabled();


/**
 * @brief Inherit
 *
 *    @param metadata
 *        $.SmartDetect.DetectLevel
 *        $.SmartDetect.Human.DetectLevel
 *        $.SmartDetect.Motion.DetectLevel
 *        $.SmartDetect.Sound.DetectLevel
 *        $.SmartDetect.Pir.DetectLevel
 *        $.SmartDetect.Vehicle.DetectLevel
 */
NK_API NK_Int
NK_METADATA_DetLevelGet(NK_Char *path);

/**
 * @brief Inherit
 *  Inherit$.SmartDetect.DetectLevel
 *
 *    @param metadata
 *        $.SmartDetect.Human.DetectLevel
 *        $.SmartDetect.Motion.DetectLevel
 *        $.SmartDetect.Sound.DetectLevel
 *        $.SmartDetect.Pir.DetectLevel
 *        $.SmartDetect.Vehicle.DetectLevel
 */
NK_API NK_Int
NK_METADATA_DetInheritLevelGet(NK_Char *path);

NK_API NK_Int
NK_METADATA_DetLevelToStr(NK_DetectLevel_en enLevel, NK_Char *pStr, NK_Int nLen);

/**
 * @brief 
 * Metadata$.SmartDetect.DetectLevel
 * @param nSensitivity 0-100
 *
 * @return  NK_DetectLevel_en
 */
NK_API NK_DetectLevel_en NK_METADATA_DetSensitivityToLv(NK_Int nSensitivity);

/**
 * @brief Metadata$.SmartDetect.DetectLevel
 *       0-100
 * @param  enLevel  NK_DetectLevel_en
 *
 * @return 0-100
 */
NK_API NK_Int NK_METADATA_DetLvToSensitivity(NK_DetectLevel_en enLevel);

/**
 * @brief stTimeSch
 * @param pstData stTimeSch
 * @param nDataSize stTimeSch pstData[4] sizeof(stTimeSch)*4
 */
NK_API NK_Int
NK_METADATA_GetSch(NK_PChar szKeyPtah , stTimeSch *pstData, NK_Int nSchSize);

NK_API NK_Int
NK_METADATA_SaveSch(NK_PChar szKeyPtah , stTimeSch *pstData, NK_Int nSchSize);

NK_Int
NK_METADATA_UpdateSch(NK_PChar szKeyPtah , stTimeSch *pstData, NK_Int nSchSize);

/**
 * @note SizeNK_METADATA_GetMaxSize()
 */
NK_API NK_Boolean
NK_METADATA_CheckSch(stTimeSch *pstData , NK_Int nSchSize);

/**
 * @brief 
 */
NK_API NK_Boolean
NK_METADATA_Check_IsPrivateMode();

/**
 * @brief 
 */
NK_API NK_WorkMode_en
NK_METADATA_GetWorkMode(NK_PChar pIndexPath);

NK_API NK_Int
NK_METADATA_UpdateWorkMode(NK_PChar pIndexPath, NK_WorkMode_en wkMode);

NK_API NK_Int
NK_METADATA_SaveOrSetWorkMode(NK_PChar pIndexPath, NK_WorkMode_en wkMode, NK_Boolean bSet);

NK_API enMULTILINGUALTYPE
NK_METADATA_GetPromptSoundTypeNum(NK_PChar pIndexPath);

NK_Int
NK_METADATA_UpdatePromptSoundType(enMULTILINGUALTYPE nSoundType);

NK_API NK_Int
NK_METADATA_SetPromptSoundType(enMULTILINGUALTYPE nSoundType);

NK_API NK_Int
NK_METADATA_GetOdmBandType(NK_Char *szJosnPath);

NK_API NK_Int
NK_METADATA_SetOdmBandType(NK_Int nOdmBandType, NK_Char *szJosnPath);

NK_API NK_Int
NK_METADATA_GetCloudType();

NK_API NK_Int
NK_METADATA_SetCloudType(NK_Int nCloudType);

NK_API enALARMSOUND
NK_METADATA_GetAlarmSoundMode();

NK_API NK_Int
NK_METADATA_SetAlarmSoundMode(enALARMSOUND nSoundType);

NK_API enAENCTYPE
NK_METADATA_GetAlarmSoundEncType();

NK_API NK_Int
NK_METADATA_SetAlarmSoundEncType(enAENCTYPE nAlarmType);

NK_API LIGHTALARMTYPE
NK_METADATA_GetLightAlarmType();

NK_API NK_Int
NK_METADATA_SetLightAlarmType(LIGHTALARMTYPE nAlarmType);

NK_Int
NK_METADATA_GetAlarmSoundPlayFile();

NK_Int
NK_METADATA_SetAlarmSoundPlayFile(NK_Int nAudioPlayFile);

NK_API NK_Int
NK_METADATA_GetDefaultModuleName(NK_PChar szModuleName, NK_Int nSize);

/**
 * @brief 
 */
NK_API NK_Int
NK_METADATA_TimeGetStruct(pstSYSTIME pData);

NK_API enPTZ_CRUISE_TYPE
NK_METADATA_GetCruiseMode();
NK_API NK_Int
NK_METADATA_SetCruiseMode(enPTZ_CRUISE_TYPE CruiseMode);

NK_API NK_Int
NK_METADATA_GridIntToBit(pstCORDONALARM pstIn, pstMOTDETALARM pstOut);

NK_API NK_Int
NK_METADATA_GridBitToInt(pstMOTDETALARM pstIn, pstCORDONALARM pstOut);

/// szKeyPath"$.PTZ.Guard.BitSchedule"
NK_API NK_Int NK_METADATA_NumberArray(NK_PChar szKeyPath, NK_Int *array, NK_Int size, NK_Int flag);
NK_API NK_Int NK_METADATA_UInt32Array(NK_PChar szKeyPath, NK_UInt32 *array, NK_Int size, NK_Int flag);
NK_API NK_Int NK_METADATA_UInt64Array(NK_PChar szKeyPath, NK_UInt64 *array, NK_Int size, NK_Int flag);
NK_API NK_Int NK_METADATA_FloatArray(NK_PChar szKeyPath, NK_Float *array, NK_Int size, NK_Int flag);
NK_API NK_Int NK_METADATA_DoubleArray(NK_PChar szKeyPath, NK_DFloat *array, NK_Int size, NK_Int flag);
NK_API NK_Int NK_METADATA_StringArray(NK_PChar szKeyPath, NK_PChar *array, NK_Int bufSize, NK_Int size, NK_Int flag);

#define NK_METADATA_GetNumberArray(path, array, size) NK_METADATA_NumberArray(path, array, size, 0)
#define NK_METADATA_GetUInt32Array(path, array, size) NK_METADATA_UInt32Array(path, array, size, 0)
#define NK_METADATA_GetUInt64Array(path, array, size) NK_METADATA_UInt64Array(path, array, size, 0)
#define NK_METADATA_GetFloatArray(path, array, size) NK_METADATA_FloatArray(path, array, size, 0)
#define NK_METADATA_GetDoubleArray(path, array, size) NK_METADATA_DoubleArray(path, array, size, 0)
#define NK_METADATA_GetStringArray(path, array, bufSize, size) NK_METADATA_StringArray(path, array, bufSize, size, 0)

#define NK_METADATA_SaveNumberArray(path, array, size) NK_METADATA_NumberArray(path, array, size, 1)
#define NK_METADATA_SaveUInt32Array(path, array, size) NK_METADATA_UInt32Array(path, array, size, 1)
#define NK_METADATA_SaveUInt64Array(path, array, size) NK_METADATA_UInt64Array(path, array, size, 1)
#define NK_METADATA_SaveFloatArray(path, array, size) NK_METADATA_FloatArray(path, array, size, 1)
#define NK_METADATA_SaveDoubleArray(path, array, size) NK_METADATA_DoubleArray(path, array, size, 1)
#define NK_METADATA_SaveStringArray(path, array, size) NK_METADATA_StringArray(path, array, 0, size, 1)

#define NK_METADATA_UpdateNumberArray(path, array, size) NK_METADATA_NumberArray(path, array, size, 2)
#define NK_METADATA_UpdateUInt32Array(path, array, size) NK_METADATA_UInt32Array(path, array, size, 2)
#define NK_METADATA_UpdateUInt64Array(path, array, size) NK_METADATA_UInt64Array(path, array, size, 2)
#define NK_METADATA_UpdateFloatArray(path, array, size) NK_METADATA_FloatArray(path, array, size, 2)
#define NK_METADATA_UpdateDoubleArray(path, array, size) NK_METADATA_DoubleArray(path, array, size, 2)
#define NK_METADATA_UpdateStringArray(path, array, size) NK_METADATA_StringArray(path, array, 0, size, 2)


//snprintfGet/Update/Save
// int mtu = NK_METADATA_Format_Get(Number, 0, "$.Network.%s[%d].MTU", interface_name, index);
//char path[128]ex
#define NK_METADATA_Format_Get(type, def, format, ...)\
	({\
		char path[128] = { 0 };\
		snprintf(path, sizeof(path), format, __VA_ARGS__);\
		NK_METADATA_Get##type(path, def);\
	})
#define NK_METADATA_Format_GetData(buf, size, def, format, ...)\
	({\
		char path[128] = { 0 };\
		snprintf(path, sizeof(path), format, __VA_ARGS__);\
		NK_METADATA_GetData(path, buf, size, def);\
	})
#define NK_METADATA_Format_GetString(buf, size, def, format, ...)\
	({\
		char path[128] = { 0 };\
		snprintf(path, sizeof(path), format, __VA_ARGS__);\
		NK_METADATA_GetString(path, buf, size, def);\
	})

//expath[128]
#define NK_METADATA_Format_Get_ex(type, def, format, ...)\
	({\
		snprintf(path, sizeof(path), format, __VA_ARGS__);\
		NK_METADATA_Get##type(path, def);\
	})
#define NK_METADATA_Format_GetData_ex(buf, size, def, format, ...)\
	({\
		snprintf(path, sizeof(path), format, __VA_ARGS__);\
		NK_METADATA_GetData(path, buf, size, def);\
	})
#define NK_METADATA_Format_GetString_ex(buf, size, def, format, ...)\
	({\
		snprintf(path, sizeof(path), format, __VA_ARGS__);\
		NK_METADATA_GetString(path, buf, size, def);\
	})

//UpdateSavetypeStringData
#define NK_METADATA_Format_Update(type, value, format, ...)\
	({\
		char path[128] = { 0 };\
		snprintf(path, sizeof(path), format, __VA_ARGS__);\
		NK_METADATA_Update##type(path, value);\
	})
#define NK_METADATA_Format_Update_ex(type, value, format, ...)\
	({\
		snprintf(path, sizeof(path), format, __VA_ARGS__);\
		NK_METADATA_Update##type(path, value);\
	})
#define NK_METADATA_Format_Save(type, value, format, ...)\
	({\
		char path[128] = { 0 };\
		snprintf(path, sizeof(path), format, __VA_ARGS__);\
		NK_METADATA_Save##type(path, value);\
	})
#define NK_METADATA_Format_Save_ex(type, value, format, ...)\
	({\
		snprintf(path, sizeof(path), format, __VA_ARGS__);\
		NK_METADATA_Save##type(path, value);\
	})

#define NK_METADATA_Format_UpdateString(value, format, ...)\
	({\
		char path[128] = { 0 };\
		snprintf(path, sizeof(path), format, __VA_ARGS__);\
		NK_METADATA_UpdateString(path, value);\
	})
#define NK_METADATA_Format_UpdateString_ex(value, format, ...)\
	({\
		snprintf(path, sizeof(path), format, __VA_ARGS__);\
		NK_METADATA_UpdateString(path, value);\
	})
#define NK_METADATA_Format_SaveString(value, format, ...)\
	({\
		char path[128] = { 0 };\
		snprintf(path, sizeof(path), format, __VA_ARGS__);\
		NK_METADATA_SaveString(path, value);\
	})
#define NK_METADATA_Format_SaveString_ex(value, format, ...)\
	({\
		snprintf(path, sizeof(path), format, __VA_ARGS__);\
		NK_METADATA_SaveString(path, value);\
	})

/**
 * @brief Max
 * @param szKeyPath ($.Video.Input)($.Product.Capability.Max.Video/Input)
 * @param Max 
 * @return MaxMax
 */
NK_API NK_Int
NK_METADATA_GetMaxSize(NK_PChar szKeyPath, NK_Int Max);

/**
 * @brief $.Product.Default
 * @param szPath ($.Video.Input[0].FlipHorizontal)
 *               default($.Product.Default.Video/Input/0/FlipHorizontal)
 * @return def
 *         String0-1
 */
NK_API NK_Int
NK_METADATA_GetDefaultNumber(NK_PChar szPath, NK_Int nDefVal);
NK_API NK_UInt32
NK_METADATA_GetDefaultUInt32(NK_PChar szPath, NK_UInt32 nDefVal);
NK_API NK_UInt64
NK_METADATA_GetDefaultUInt64(NK_PChar szPath, NK_UInt64 nDefVal);
NK_API NK_Float
NK_METADATA_GetDefaultFloat(NK_PChar szPath, NK_Float nDefVal);
NK_API NK_DFloat
NK_METADATA_GetDefaultDouble(NK_PChar szPath, NK_DFloat nDefVal);
NK_API NK_Boolean
NK_METADATA_GetDefaultBoolean(NK_PChar szPath, NK_Boolean nDefVal);
NK_API NK_Int
NK_METADATA_GetDefaultString(NK_PChar szPath, NK_Char *szBuf, NK_Size nBufSize, const NK_Char *szDefVal);

/**
 * @brief $.Stat
 * @param path ($.Video.Input[0].FlipHorizontal)
 * @return 0-1
 */
#define NK_METADATA_InitStat(type, path, def)\
	NK_METADATA_Format_Update(type, NK_METADATA_Get##type(path, def), "$.Stat.%s", (path) + 2)
/**
 * @brief $.Stat
 * @param path ($.Video.Input[0].SensorId)
 * @return 0-1
 */
#define NK_METADATA_InitStatString(path, def)\
({\
	char buf[1024] = { 0 };\
	NK_METADATA_GetString(path, buf, sizeof(buf), def);\
	NK_METADATA_Format_Update(String, buf, "$.Stat.%s", (path) + 2);\
})
/**
 * @brief $.Stat
 * @param path ($.Video.Input[0])
 * @return 0-1
 */
#define NK_METADATA_InitStatData(path, def)\
({\
	char buf[2048] = { 0 };\
	NK_METADATA_GetData(path, buf, sizeof(buf), def);\
	NK_METADATA_Format_Update(Data, buf, "$.Stat.%s", (path) + 2);\
})

/**
 * @brief $.Stat
 * @param path ($.Video.Input[0].FlipHorizontal)
 * @return def
 *         String0-1
 */
#define NK_METADATA_GetStat(type, path, def)  NK_METADATA_Format_Get(type, def, "$.Stat.%s", (path) + 2)
#define NK_METADATA_GetStatString(path, buf, bufsize, def)  NK_METADATA_Format_GetString(buf, bufsize, def, "$.Stat.%s", (path) + 2)
#define NK_METADATA_GetStatNumber(path, def)  NK_METADATA_Format_Get(Number, def, "$.Stat.%s", (path) + 2)
#define NK_METADATA_GetStatUInt32(path, def)  NK_METADATA_Format_Get(UInt32, def, "$.Stat.%s", (path) + 2)
#define NK_METADATA_GetStatUInt64(path, def)  NK_METADATA_Format_Get(UInt64, def, "$.Stat.%s", (path) + 2)
#define NK_METADATA_GetStatFloat(path, def)  NK_METADATA_Format_Get(Float, def, "$.Stat.%s", (path) + 2)
#define NK_METADATA_GetStatDouble(path, def)  NK_METADATA_Format_Get(Double, def, "$.Stat.%s", (path) + 2)
#define NK_METADATA_GetStatBoolean(path, def)  NK_METADATA_Format_Get(Boolean, def, "$.Stat.%s", (path) + 2)

/**
 * @brief $.Stat
 * @param path ($.Video.Input[0].FlipHorizontal)
 * @return 0-1
 */
#define NK_METADATA_UpdateStat(type, path, val)  NK_METADATA_Format_Update(type, val, "$.Stat.%s", (path) + 2)
#define NK_METADATA_UpdateStatNumber(path, val)  NK_METADATA_Format_Update(Number, val, "$.Stat.%s", (path) + 2)
#define NK_METADATA_UpdateStatUInt32(path, val)  NK_METADATA_Format_Update(UInt32, val, "$.Stat.%s", (path) + 2)
#define NK_METADATA_UpdateStatUInt64(path, val)  NK_METADATA_Format_Update(UInt64, val, "$.Stat.%s", (path) + 2)
#define NK_METADATA_UpdateStatFloat(path, val)  NK_METADATA_Format_Update(Float, val, "$.Stat.%s", (path) + 2)
#define NK_METADATA_UpdateStatDouble(path, val)  NK_METADATA_Format_Update(Double, val, "$.Stat.%s", (path) + 2)
#define NK_METADATA_UpdateStatBoolean(path, val)  NK_METADATA_Format_Update(Boolean, val, "$.Stat.%s", (path) + 2)
#define NK_METADATA_UpdateStatString(path, val)  NK_METADATA_Format_Update(String, val, "$.Stat.%s", (path) + 2)

#define NK_METADATA_GetMultiString(path, buf, bufsize, def, flag)\
({\
	int ret;\
	if (flag)\
		ret = NK_METADATA_GetStatString(path, buf, bufsize, def);\
	else\
		ret = NK_METADATA_GetString(path, buf, bufsize, def);\
	ret;\
})

#define NK_METADATA_GetMulti(type, path, def, flag)\
({\
	int ret;\
	if (flag)\
		ret = NK_METADATA_GetStat##type(path, def);\
	else\
		ret = NK_METADATA_Get##type(path, def);\
	ret;\
})

#define NK_METADATA_UpdateMulti(type, path, val, flag)\
({\
	int ret;\
	if (flag)\
		ret = NK_METADATA_UpdateStat##type(path, val);\
	else\
		ret = NK_METADATA_Update##type(path, val);\
	ret;\
})

#define NK_METADATA_GetMultiNumber(path, def, flag)  NK_METADATA_GetMulti(Number, path, def, flag)
#define NK_METADATA_GetMultiUInt32(path, def, flag)  NK_METADATA_GetMulti(UInt32, path, def, flag)
#define NK_METADATA_GetMultiUInt64(path, def, flag)  NK_METADATA_GetMulti(UInt64, path, def, flag)
#define NK_METADATA_GetMultiFloat(path, def, flag)  NK_METADATA_GetMulti(Float, path, def, flag)
#define NK_METADATA_GetMultiDouble(path, def, flag)  NK_METADATA_GetMulti(Double, path, def, flag)
#define NK_METADATA_GetMultiBoolean(path, def, flag)  NK_METADATA_GetMulti(Boolean, path, def, flag)

#define NK_METADATA_UpdateMultiNumber(path, val, flag)  NK_METADATA_UpdateMulti(Number, path, val, flag)
#define NK_METADATA_UpdateMultiUInt32(path, val, flag)  NK_METADATA_UpdateMulti(UInt32, path, val, flag)
#define NK_METADATA_UpdateMultiUInt64(path, val, flag)  NK_METADATA_UpdateMulti(UInt64, path, val, flag)
#define NK_METADATA_UpdateMultiFloat(path, val, flag)  NK_METADATA_UpdateMulti(Float, path, val, flag)
#define NK_METADATA_UpdateMultiDouble(path, val, flag)  NK_METADATA_UpdateMulti(Double, path, val, flag)
#define NK_METADATA_UpdateMultiBoolean(path, val, flag)  NK_METADATA_UpdateMulti(Boolean, path, val, flag)
#define NK_METADATA_UpdateMultiString(path, val, flag)  NK_METADATA_UpdateMulti(String, path, val, flag)

/**
 * @brief $.Stat
 * @param path ($.Video.Input[0].FlipHorizontal)
 * @param flag 0Update1Save
 * @return 0-1
 */
#define NK_METADATA_SaveStat(type, path, def, flag)\
({\
	int ret;\
	if (flag)\
		ret = NK_METADATA_Save##type(path, NK_METADATA_Format_Get(type, def, "$.Stat.%s", (path) + 2));\
	else\
		ret = NK_METADATA_Update##type(path, NK_METADATA_Format_Get(type, def, "$.Stat.%s", (path) + 2));\
	ret;\
})
 /**
 * @brief $.Stat
 * @param path ($.Video.Input[0].SensorId)
 * @param flag 0Update1Save
 * @return 0-1
 */
#define NK_METADATA_SaveStatString(path, def, flag)\
({\
	int ret;\
	char buf[1024] = { 0 };\
	NK_METADATA_Format_GetString(buf, sizeof(buf), def, "$.Stat.%s", (path) + 2);\
	if (flag)\
		ret = NK_METADATA_SaveString(path, buf);\
	else\
		ret = NK_METADATA_UpdateString(path, buf);\
	ret;\
})
/**
 * @brief $.Stat
 * @param path ($.Video.Input[0])
 * @param flag 0Update1Save
 * @return 0-1
 */
#define NK_METADATA_SaveStatData(path, def, flag)\
({\
	int ret;\
	char buf[2048] = { 0 };\
	NK_METADATA_Format_GetData(buf, sizeof(buf), def, "$.Stat.%s", (path) + 2);\
	if (flag)\
		ret = NK_METADATA_SaveData(path, buf);\
	else\
		ret = NK_METADATA_UpdateData(path, buf);\
	ret;\
})


NK_API NK_Char *
NK_METADATA_PathReplace(NK_Char *prefixBuf, NK_Int size, NK_Char *path, NK_Boolean bZeroIdx);

NK_API NK_Int
NK_METADATA_ReadPTZ(pstCFG_PTZINFO pConfigPtz);

NK_API NK_Int
NK_METADATA_SavePTZ(pstCFG_PTZINFO pConfigPtz);

NK_API NK_Int
NK_METADATA_ReadLenCtrl(pstCFG_LenCtrl pConfigLenCtrl);

NK_API NK_Int
NK_METADATA_SaveLenCtrl(pstCFG_LenCtrl pConfigLenCtrl);

NK_API NK_Int
NK_METADATA_ReadDevice(pstCFG_DEVINFO pConfigDevice);

NK_API NK_Int
NK_METADATA_SaveDevice(pstCFG_DEVINFO pConfigDevice);

NK_API NK_Int
NK_METADATA_ReadCloud(pstCFG_CLOUDINFO pConfigCloud);

NK_API NK_Int
NK_METADATA_SaveCloud(pstCFG_CLOUDINFO pConfigCloud);

NK_API NK_Int
NK_METADATA_ReadUser(pstCFG_USERINFO pConfigUser);

NK_API NK_Int
NK_METADATA_SaveUser(pstCFG_USERINFO pConfigUser);

NK_API NK_Int
NK_METADATA_ReadNetwork_ex(NK_PVoid pConfigNet, NK_Int nSize);
#define NK_METADATA_ReadNetwork(pConfigNet) NK_METADATA_ReadNetwork_ex(pConfigNet, sizeof(stCFG_NETINFO))

NK_API NK_Int
NK_METADATA_SaveNetwork_ex(NK_PVoid pConfigNet, NK_Int nSize);
#define NK_METADATA_SaveNetwork(pConfigNet) NK_METADATA_SaveNetwork_ex(pConfigNet, sizeof(stCFG_NETINFO))

NK_API NK_Int
NK_METADATA_ReadAlarm(pstCFG_ALARMINFO pConfigAlarm);

NK_API NK_Int
NK_METADATA_SaveAlarm(pstCFG_ALARMINFO pConfigAlarm);

NK_API NK_Int
NK_METADATA_ReadVideo(NkCfgVideo_st *pstConfigVideo);

NK_API NK_Int
NK_METADATA_SaveVideo(NkCfgVideo_st *pstConfigVideo);

NK_API NK_Int
NK_METADATA_SaveArcVideo();

NK_API NK_Int
NK_METADATA_ReadAudio(pstCFG_AUDIOINFO pstConfigAudio);

NK_API NK_Int
NK_METADATA_SaveAudio(pstCFG_AUDIOINFO pstConfigAudio);

NK_API NK_Int
NK_METADATA_ReadLight(pstLIGHTPARAM pConfigLight);

NK_API NK_Int
NK_METADATA_SaveLight(pstLIGHTPARAM pConfigLight);

NK_API NK_Int
NK_METADATA_ReadLightCtl(pstCFG_LightCtlInfo pConfigLightCtl);

NK_API NK_Int
NK_METADATA_SaveLightCtl(pstCFG_LightCtlInfo pConfigLightCtl);

NK_API NK_Int
NK_METADATA_ReadTFCard(pstCFG_TFCARDINFO pConfigTFCard);

NK_API NK_Int
NK_METADATA_SaveTFCard(pstCFG_TFCARDINFO pConfigTFCard);

NK_API NK_Int
NK_METADATA_ReadSysMisc(pstCFG_SYSMISCINFO pConfigSysMisc);

NK_API NK_Int
NK_METADATA_SaveSysMisc(pstCFG_SYSMISCINFO pConfigSysMisc);

NK_API NK_Int
NK_METADATA_SaveCapability(pstCFG_CAPABILITYSETINFO pConfigCapability);

NK_API NK_Int
NK_METADATA_ReadProductOdm(pstCFG_SYSOEMINFO pConfigOdm);

NK_API NK_Int
NK_METADATA_SaveProductOdm(pstCFG_SYSOEMINFO pConfigOdm);

NK_API NK_Int
NK_METADATA_ReadProductDefault(pstCFG_SYSOEMINFO pConfigOdm);

NK_API NK_Int
NK_METADATA_ReadCapability(pstCFG_CAPABILITYSETINFO pConfigCapability);

NK_API NK_Int
NK_METADATA_ReadProtocol(pstCFG_PROTOCOLINFO pConfigProtocol);

NK_API NK_Int
NK_METADATA_SaveProtocol(pstCFG_PROTOCOLINFO pConfigProtocol);

NK_API NK_Int
NK_METADATA_ReadP2P(pstCFG_P2PINFO pConfigP2P);

NK_API NK_Int
NK_METADATA_SaveP2P(pstCFG_P2PINFO pConfigP2P);

NK_API NK_Int
NK_METADATA_OsdCfgGet(pstOSDPARAM pstOsdCfg, NK_PChar pIndexPath);

NK_API NK_Int
NK_METADATA_GetVencCfgByPath(pstVIDEOENCODE pstVencCfg, NK_PChar pIndexPath);

NK_API NK_Int
NK_METADATA_UpdateVencCfgByPath(pstVIDEOENCODE pstVencCfg, NK_PChar pIndexPath);

NK_API NK_Int
NK_METADATA_GetDstSystem(pstSYSTEMDST pstDst);

NK_API NK_Int
NK_METADATA_SaveDstSystem(stSYSTEMDST stDst);

NK_API NK_Int
NK_METADATA_GetDstByPath(pstSYSTEMDST pstDst, NK_PChar pIndexPath, NK_PChar ch);

NK_API NK_Int
NK_METADATA_UpdateDstByPath(pstSYSTEMDST pstDst, NK_PChar pIndexPath, NK_PChar ch);

NK_API NK_Int
NK_METADATA_SaveAndSetDST(pstSYSTEMDST pstDst);

NK_API NK_Int
NK_METADATA_GetPirTriggerType(NK_PChar pIndexPath);

NK_API NK_Int
NK_METADATA_UpdatePirTriggerType(PIR_TIGGER_TYPE_E nTriggerType);

NK_API NK_Int
NK_METADATA_SavePirTriggerType(PIR_TIGGER_TYPE_E nTriggerType);

NK_API NK_Int
NK_METADATA_ReadSystem(pstCFG_SYSTEMINFO pConfigSystem);

NK_API NK_Int
NK_METADATA_SaveSystem(pstCFG_SYSTEMINFO pConfigSystem);

NK_API NK_Int
NK_METADATA_ReadOdmLensCtrl(pstLensOdm pConfigLens);

NK_API NK_Int
NK_METADATA_ReadFactory(pstCFG_FACTORYINFO pConfigFactory);

NK_API NK_Int
NK_METADATA_SaveFactory(pstCFG_FACTORYINFO pConfigFactory);

NK_API NK_Int
NK_METADATA_ReadProduct(pstCFG_ProductInfo pConfigProduct);

NK_API NK_Int
NK_METADATA_SaveProduct(pstCFG_ProductInfo pConfigProduct);

NK_API NK_JSON *
NK_JSON_ParsePatch(NK_Char *str);

/**
 * @brief 1
 * @param x1 x
 * @param x1 y
 * @param x2 x
 * @param x2 y
 */
NK_API NK_Int
NK_METADATA_LineInGrids(NK_Int x1, NK_Int y1, NK_Int x2, NK_Int y2, NK_Int pData[MOTION_AREA_HEIGHT][MOTION_AREA_WIDTH]);

/**
 * @brief 1
 * @param x1 x
 * @param x1 y
 * @param x2 x
 * @param x2 y
 * @param pData 
 */
NK_API NK_Int
NK_METADATA_MarkGrids(NK_Int x1, NK_Int y1, NK_Int x2, NK_Int y2, NK_Int pData[MOTION_AREA_HEIGHT][MOTION_AREA_WIDTH]);

/**
 * @brief 
 * @param input sensor0
 * @param index $.MultiArea[]0
 * @param enType  enREGION_TYPE
 * @param pstRect 
 */
NK_API NK_Int
NK_METADATA_SaveMultiArea(NK_Int input, NK_Int index, enREGION_TYPE enType, pstRECT pstRect);

NK_API NK_UInt32
NK_METADATA_TimeToLocal(NK_UInt32 nTime);

NK_API NK_UInt32
NK_METADATA_LocalToTime(NK_UInt32 nTime);

/**
.*@brief   stat
**/
NK_API
NK_Void NK_METADATA_ProductTest_Init();

NK_API NK_Boolean NK_Metadata_HttpHandle(NK_Char *UrlPath, NK_Boolean is_set, NK_Char *content, NK_Size *contentlen, NK_Char *response, NK_Size *responselen);


#ifdef __cplusplus
}
#endif

#endif /* __NK_METADATA_SERVICES__ */
