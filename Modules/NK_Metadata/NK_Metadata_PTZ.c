
#include "NK_Export.h"

NK_Int NK_METADATA_ReadPTZ(pstCFG_PTZINFO pConfigPtz)
{
	NK_Int i = 0;
	NK_Char szJsonPath[64];

	if(NK_Nil == pConfigPtz)
	{
		return NK_FALSE;
	}

	/// Config
	pConfigPtz->nSpeed        = NK_METADATA_GetNumber("$.PTZ.Speed", 6);
	pConfigPtz->hCurAngle     = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Pan", 180);
	pConfigPtz->vCurAngle     = NK_METADATA_GetNumber("$.PTZ.CurrentPos.Tilt", 45);
	pConfigPtz->nCruiseType   = NK_METADATA_GetCruiseMode();
	pConfigPtz->nPresetMax    = NK_METADATA_GetMaxSize("$.PTZ.PresetList", 10);

	for(i = 0; i < pConfigPtz->nPresetMax; i++)
	{
		snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Enable", i);
		pConfigPtz->stPreset[i].bEnable = NK_METADATA_GetBoolean(szJsonPath, NK_FALSE);
		snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Pan", i);
		pConfigPtz->stPreset[i].hCurAngle =  NK_METADATA_GetNumber(szJsonPath, 0);
		snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Tilt", i);
		pConfigPtz->stPreset[i].vCurAngle =  NK_METADATA_GetNumber(szJsonPath, 0);
		snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Zoom", i);
		pConfigPtz->stPreset[i].nMagnification =  NK_METADATA_GetNumber(szJsonPath, 1.0);
	}

	/// Product
	pConfigPtz->nPtzHAngleMax = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxAngle", 266);
	pConfigPtz->nPtzHSteps    = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxStep", 3890);
	pConfigPtz->nPtzHHzMax    = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.MaxHZ", 0);
	pConfigPtz->nPtzHHz       = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Pan.DefHZ", 0);

	pConfigPtz->nPtzVAngleMax = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxAngle", 90);
	pConfigPtz->nPtzVSteps    = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxStep", 510);
	pConfigPtz->nPtzVHzMax    = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.MaxHZ", 0);
	pConfigPtz->nPtzVHz       = NK_METADATA_GetNumber("$.Product.ODM.PTZ.Tilt.DefHZ", 0);

	pConfigPtz->nbeat         = NK_METADATA_GetNumber("$.Product.ODM.PTZ.PTBeat", 8);
	pConfigPtz->bSelfCheck    = NK_METADATA_GetNumber("$.Product.ODM.PTZ.PTSelfCheck", 1);
	pConfigPtz->bPtzNoLimit   = NK_METADATA_GetNumber("$.Product.ODM.PTZ.PTNoLimit", 0);

	return NK_TRUE;
}

NK_Int NK_METADATA_ReadLenCtrl(pstCFG_LenCtrl pConfigLenCtrl)
{
	if(NK_Nil == pConfigLenCtrl)
	{
		return NK_FALSE;
	}

	pConfigLenCtrl->stMagnification.Max          = NK_METADATA_GetNumber("$.Product.ODM.LensCtrl.MaxLenMagnification", 10.0);
	pConfigLenCtrl->stLinkage.Centre.x           = NK_METADATA_GetFloat("$.Product.ODM.LensCtrl.LensLinkageCtrl.Centre.X", 1.0);
	pConfigLenCtrl->stLinkage.Centre.y           = NK_METADATA_GetFloat("$.Product.ODM.LensCtrl.LensLinkageCtrl.Centre.Y", 1.0);

	pConfigLenCtrl->stLinkage.LinkageEnabled     = NK_METADATA_GetBoolean("$.PTZ.Linkage.Enable", NK_FALSE);
	pConfigLenCtrl->stLinkage.CurCoordinates.x   = NK_METADATA_GetFloat("$.PTZ.Linkage.Current.X", 1.0);
	pConfigLenCtrl->stLinkage.CurCoordinates.y   = NK_METADATA_GetFloat("$.PTZ.Linkage.Current.Y", 1.0);

	pConfigLenCtrl->stCurPosition.nMagnification = NK_METADATA_GetFloat("$.PTZ.CurrentPos.Zoom", 1.0);

	return NK_TRUE;
}

NK_Int NK_METADATA_SavePTZ(pstCFG_PTZINFO pConfigPtz)
{
	NK_Int i = 0;
	NK_Char szJsonPath[64];

	if(NK_Nil == pConfigPtz)
	{
		return NK_FALSE;
	}

	NK_METADATA_UpdateNumber("$.PTZ.Speed", pConfigPtz->nSpeed);
	NK_METADATA_UpdateNumber("$.PTZ.CurrentPos.Pan", pConfigPtz->hCurAngle);
	NK_METADATA_UpdateNumber("$.PTZ.CurrentPos.Tilt", pConfigPtz->vCurAngle);
	NK_METADATA_SetCruiseMode(pConfigPtz->nCruiseType);

	for(i = 0; i < pConfigPtz->nPresetMax; i++)
	{
		snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Enable", i);
		NK_METADATA_UpdateBoolean(szJsonPath, pConfigPtz->stPreset[i].bEnable);
		snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Pan", i);
		NK_METADATA_UpdateNumber(szJsonPath, pConfigPtz->stPreset[i].hCurAngle);
		snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Tilt", i);
		NK_METADATA_UpdateNumber(szJsonPath, pConfigPtz->stPreset[i].vCurAngle);
		snprintf(szJsonPath, sizeof(szJsonPath), "$.PTZ.PresetList[%d].Zoom", i);
		NK_METADATA_UpdateNumber(szJsonPath, pConfigPtz->stPreset[i].nMagnification);
	}

	NK_METADATA_CheckAndSave();

	return NK_TRUE;
}

NK_Int NK_METADATA_SaveLenCtrl(pstCFG_LenCtrl pConfigLenCtrl)
{
	if(NK_Nil == pConfigLenCtrl)
	{
		return NK_FALSE;
	}

	pConfigLenCtrl->stLinkage.LinkageEnabled = NK_METADATA_UpdateBoolean("$.PTZ.Linkage.Enable", pConfigLenCtrl->stLinkage.LinkageEnabled);
	NK_METADATA_UpdateFloat("$.PTZ.Linkage.Current.X", pConfigLenCtrl->stLinkage.CurCoordinates.x);
	NK_METADATA_UpdateFloat("$.PTZ.Linkage.Current.Y", pConfigLenCtrl->stLinkage.CurCoordinates.y);
	NK_METADATA_UpdateFloat("$.PTZ.CurrentPos.Zoom", pConfigLenCtrl->stCurPosition.nMagnification);

	NK_METADATA_CheckAndSave();

	return NK_TRUE;
}

