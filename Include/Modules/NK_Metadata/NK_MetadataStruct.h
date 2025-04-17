
#ifndef __NK_METADATA_STRUCT__
#define __NK_METADATA_STRUCT__

#ifdef __cplusplus
extern "C"{
#endif

#define DETECT_AREA_TYPE_MULTI    "MultiArea"
#define DETECT_AREA_TYPE_FIXED    "FixedGrid"

#define DETECT_MULTI_AREA_LINE    "Line"
#define DETECT_MULTI_AREA_GRID    "Grid"
#define DETECT_MULTI_AREA_NONE    "None"

/* 
    
    Inherit
    Inherit
    
    "SmartDetect": {
    	"DetectLevel": "Normal",        // 
    	"Human": {
    		"DetectLevel": "Inherit",   // 
    	},
    	"Motion": {
    		"DetectLevel": "Inherit",
    	},
    	"Sound": {
    		"DetectLevel": "Inherit",
    	},
    	"Pir": {
    		"DetectLevel": "Inherit",
    	},
    	"Vehicle": {
    		"DetectLevel": "Inherit",
    	}
    }
*/
#define DETECT_LEVEL_INHERIT "Inherit"
#define DETECT_LEVEL_HIGHEST "Highest"
#define DETECT_LEVEL_HIGH    "High"
#define DETECT_LEVEL_NORMAL  "Normal"
#define DETECT_LEVEL_LOW     "Low"
#define DETECT_LEVEL_LOWEST  "Lowest"

/*  */
#define DETECT_AREA_X_TO_PERCEN(x)  ((float)(x) * 100 / MOTION_AREA_WIDTH)
#define DETECT_AREA_Y_TO_PERCEN(y)  ((float)(y) * 100 / MOTION_AREA_HEIGHT)
#define DETECT_AREA_PERCEN_TO_X(x)  round((float)x * MOTION_AREA_WIDTH / 100)
#define DETECT_AREA_PERCEN_TO_Y(y)  round((float)y * MOTION_AREA_HEIGHT / 100)

typedef struct tagDETECTLEVEL_
{
	NK_UInt32 nHumanLevel;
	NK_UInt32 nMotionLevel;
	NK_UInt32 nSoundLevel;
	NK_UInt32 nPirLevel;
} stDETECTLEVEL, *pstDETECTLEVEL;

typedef struct
{
	NK_Int Enabled;								    //// 
	NK_Int Type;									////  @enREGION_TYPE
	NK_Int MaxLines;								////  nMaxLines <= VIDEO_CORDON_MAX
	NK_Int DirectionType;							//// 
	stREGION stLine[VIDEO_CORDON_LINE_MAX];		////  [0.0-100.0]
} CordonCfg_st;

typedef struct
{
	NK_Boolean Enabled;						//// 
	NK_Char DetectLevel[8];					//// 
	NK_Boolean HumanEnabled;
	NK_Boolean HumanDrwBox;
	NK_Boolean MotionEnabled;
	NK_Boolean SoundEnabled;
	NK_Boolean PirEnabled;
	stTimeSch DetectSch[4];
    /**
     * 
     * 
     *  True 
     *  32x24
     */
	NK_Int AreaMaxColumns;					//// 
	NK_Int AreaMaxRows;						//// 
	CordonCfg_st stCordonCfg;               //// 

	/*  */
	NK_UInt32 DetectArea[VIDEO_CORDON_GRID_MAX];			//// NK_UInt32,NK_UInt32(bit):0-4294967295
	NK_Int DetectArealist[MOTION_AREA_HEIGHT][MOTION_AREA_WIDTH];	////  1111000001111100000
} SmartDetectCfg_st;

#ifdef __cplusplus
}
#endif

#endif /* __NK_METADATA_STRUCT__ */

