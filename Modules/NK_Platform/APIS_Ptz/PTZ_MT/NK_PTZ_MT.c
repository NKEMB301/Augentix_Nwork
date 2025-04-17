#include "../APIS_AfInterface.h"
#include "NK_MT.h"
#include "NK_PTZ_MT.h"

//#define NK_MT_DEBUG

typedef struct
{
	NK_Int nMdTop;
	NK_Int nMdBottom;
	NK_Int nMdLeft;
	NK_Int nMdRight;
	NK_Int nXCentreLast;///X
	NK_Int nYCentreLast;
}MT_COORD_t;

struct mt_ctrl_info {
    NK_PVoid hMt;
    unsigned char runFlag;
    NK_Int hVi;
    MT_POINT curAngle;
	MT_COORD_t coord;
    int vidHeight;
    int vidWidth;
    int mdVSize;
    int bBoxRect;
	int nMTVerticalAngleMax;	//
    int nMTHorizontalAngleMax;	//
	pthread_mutex_t Mtmutex;
};

struct _box
{
  int left;
  int top;
  int width;
  int height;
};

static struct mt_ctrl_info g_st_MtCtrl = {0};
static struct _box box_rect = {0};

static NK_PVoid mt_handle()
{
    NK_PVoid hMt = NK_NULL;
    hMt = NK_MT_init();

    if (NK_NULL == hMt)
    {
		NK_ERROR("mt_handle hMt NULL\n");
        return NK_NULL;
    }
    return hMt;
	return 0;
}

static NK_Int mt_setting(NK_PVoid hMt)
{
	NK_PVoid pMtHandle = hMt;
	if(!pMtHandle)
	{
		NK_ERROR("mt_setting hMt NULL\n");
		return -1;
	}
	/// 
	NK_MT_set_camera_rotation_range(pMtHandle, 0, g_st_MtCtrl.nMTHorizontalAngleMax, 0, g_st_MtCtrl.nMTVerticalAngleMax);
	/// MT
	NK_MT_set_camera_init_angle(pMtHandle, g_st_MtCtrl.curAngle.px, g_st_MtCtrl.curAngle.py);
	///200ms
    NK_MT_set_wait_time(pMtHandle, 200);
    NK_MT_set_motion_region_params(pMtHandle, g_st_MtCtrl.mdVSize, 1, 300, 8, 6);
	NK_MT_set_max_decision_frames(g_st_MtCtrl.hMt, 3);
    NK_MT_set_fps(g_st_MtCtrl.hMt, 15);
	NK_MT_set_max_invalid_frames(g_st_MtCtrl.hMt, 150);
	//NK_MT_reverse_rotation_direction_v(g_st_MtCtrl.hMt);
	return 0;
}


/**
 * 
 * @return -10
 */
NK_Int NK_PTZ_MT_init(NK_Int nMTAnglePx,NK_Int nMTAnglePy,NK_Int nMTVerticalAngleMax,NK_Int nMTHorizontalAngleMax)
{
    if (NK_TRUE == g_st_MtCtrl.runFlag)
    {
		NK_ERROR("mt always init\n");
		return 0;
    }

    g_st_MtCtrl.hMt = mt_handle();
    if (NK_NULL == g_st_MtCtrl.hMt)
    {
		NK_ERROR("mt init failed\n");
		return -1;
    }
    g_st_MtCtrl.runFlag = NK_TRUE;
    g_st_MtCtrl.hVi = 0;
    g_st_MtCtrl.curAngle.px = nMTAnglePx;
    g_st_MtCtrl.curAngle.py = nMTAnglePy;
    g_st_MtCtrl.nMTHorizontalAngleMax = nMTHorizontalAngleMax;
    g_st_MtCtrl.nMTVerticalAngleMax = nMTVerticalAngleMax;
    g_st_MtCtrl.mdVSize = MT_V_SIZE;
	pthread_mutex_init(&g_st_MtCtrl.Mtmutex, NULL);

	mt_setting(g_st_MtCtrl.hMt);
    return 0;
}

NK_Int NK_PTZ_MT_exit()
{
    if (g_st_MtCtrl.runFlag)
    {
        g_st_MtCtrl.runFlag = NK_FALSE;
        NK_MT_close_camera_rotation_switch_v(g_st_MtCtrl.hMt);
        NK_MT_destroy(g_st_MtCtrl.hMt);
        g_st_MtCtrl.hMt = NULL;
    }
    return 0;
}

NK_Int NK_PTZ_MT_SetDetectBlock(NK_Char array[MT_V_SIZE * MT_H_SIZE])
{
	NK_Int mt_top[2] = {-1,-1};
	NK_Int mt_bottom[2] = {-1,-1};
	NK_Int mt_left[2] = {-1,-1};
	NK_Int mt_right[2] = {-1,-1};
	NK_Int mt_busy = 0;
	int j = 0;
	int bLeftMd = 0;
	int bRightMd = 0;
	NK_Int nBlckIdex = 0;
	NK_Int nSizeMax = MT_V_SIZE * MT_H_SIZE;
	NK_Char *arrayTmp = array;

	int r = 0;
	int v = 0;
	int nLeftBlock = 0; ///
	int nRightBlock = 0;///
	int nCentreBlock = 0;///W:10~12H:8~10
	for (r = 0; r < MT_V_SIZE; r++)
	{
		for (v = 0; v < MT_H_SIZE; v++)
		{
			if(*array >= 1)
			{
				///
				if (bLeftMd == 0 && v < MT_H_SIZE/2)
				{
					NK_Int i = 0;
					NK_Int MdCnt = 0;
					for(i = 0 ;i <= 3 && nBlckIdex + i <= nSizeMax - 1 && *(arrayTmp + nBlckIdex + i) >= 1; i++)
					{
						MdCnt++;
					}
					if (MdCnt >= 1)
					{
						bLeftMd = 1;
					}
					mt_top[0] = r;
					mt_bottom[0] = r;
					mt_left[0] = v;
					mt_right[0] = v + 2;
				}
				///
				if (bRightMd == 0 && v >= MT_H_SIZE/2)
				{
					NK_Int i = 0;
					NK_Int MdCnt = 0;
					for(i = 0 ;i <= 3 && nBlckIdex + i <= nSizeMax - 1 && *(arrayTmp + nBlckIdex + i) >= 1; i++)
					{
						MdCnt++;
					}
					if (MdCnt >= 1)
					{
						bRightMd = 1;
					}
					mt_top[1] = r;
					mt_bottom[1] = r;
					mt_left[1] = v;
					mt_right[1] = v + 2;
				}

				NK_Char *aN = array+1;
				NK_Char *aL = array-1;
				///
				if(NULL != aN && NULL != aL)
				{
					if(bLeftMd && v < MT_H_SIZE/2)
					{
						nLeftBlock++;
						if(*aN >= 1 || (v > 0 && *aL >= 1))
						{
							////
							if (r > mt_bottom[0] && (r-1 == mt_bottom[0] || r-2 == mt_bottom[0]))
							{
								if (abs(v - mt_left[0]) <= 2 || abs(v - mt_right[0]) <= 2)
								{
									mt_bottom[0] = r;
								}
							}

							if (v < mt_left[0] && abs(v - mt_left[0]) <= 2)
							{
								if (abs(r - mt_top[0]) <= 2 || abs(r - mt_bottom[0]) <= 2)
								{
									mt_left[0] = v;
								}
							}

							if (v > mt_right[0] && abs(v - mt_right[0]) <= 2)
							{
								if (abs(r - mt_top[0]) <= 2 || abs(r - mt_bottom[0]) <= 2)
								{
									mt_right[0] = v;
								}
							}
						}
					}
					else if(bRightMd && v >= MT_H_SIZE/2)
					{
						nRightBlock++;
						if(*aN >= 1 || (v > 0 && *aL >= 1))
						{
							////
							if (r > mt_bottom[1] && (r-1 == mt_bottom[1] || r-2 == mt_bottom[1]))
							{
								if (abs(v - mt_left[1]) <= 2 || abs(v - mt_right[1]) <= 2)
								{
									mt_bottom[1] = r;
								}
							}

							if (v < mt_left[1] && abs(v - mt_left[1]) <= 2)
							{
								if (abs(r - mt_top[1]) <= 2 || abs(r - mt_bottom[1]) <= 2)
								{
									mt_left[1] = v;
								}
							}

							if (v > mt_right[1] && abs(v - mt_right[1]) <= 2)
							{
								if (abs(r - mt_top[1]) <= 2 || abs(r - mt_bottom[1]) <= 2)
								{
									mt_right[1] = v;
								}
							}
						}
					}
					////,:3*3
					if((v >= MT_H_SIZE/2 - 1)  && (v <= MT_H_SIZE/2 + 1) &&
						(r >= MT_V_SIZE/2 - 1) && (r <= MT_V_SIZE/2 + 1))
					{
						nCentreBlock++;
					}
				}
			}
			array++;
			nBlckIdex++;
		}
	}

	if (nCentreBlock > 6)
	{
		return -1;
	}
	if((0 == bLeftMd && 0 == bRightMd ))
	{
		return -1;
	}
	if(nRightBlock > nLeftBlock)
	{
		j = 1;
	}

	{
		int mt_hc = (mt_left[j] + mt_right[j]) / 2;////X
		int mt_vc = (mt_top[j] + mt_bottom[j]) / 2;///Y
		if (g_st_MtCtrl.coord.nXCentreLast == mt_hc)
		{
			//NK_INFO("horized center %d -> %d", g_st_MtCtrl.coord.nXCentreLast, mt_hc);
		}
		if (g_st_MtCtrl.coord.nYCentreLast == mt_vc)
		{
			//NK_INFO("vertical center %d -> %d", g_st_MtCtrl.coord.nYCentreLast, mt_vc);
		}
		g_st_MtCtrl.coord.nXCentreLast = mt_hc;
		g_st_MtCtrl.coord.nYCentreLast = mt_vc;
		if(0 != mt_top[j] || 0 != mt_bottom[j])
		{
			pthread_mutex_lock (&g_st_MtCtrl.Mtmutex);
			g_st_MtCtrl.coord.nMdTop = mt_top[j];
			g_st_MtCtrl.coord.nMdBottom = mt_bottom[j];
			g_st_MtCtrl.coord.nMdLeft = mt_left[j];
			g_st_MtCtrl.coord.nMdRight = mt_right[j];
			pthread_mutex_unlock (&g_st_MtCtrl.Mtmutex);
		}
	}
	return 0;
}

NK_Int NK_PTZ_MT_SetDetectEvent(lpSDK_ENC_EVENT event)
{
	NK_Char block[MT_H_SIZE * MT_V_SIZE];
	NK_Int i = 0, j = 0, k = 0;
	NK_Int blockX = 0, blockY = 0, blockW = 0, blockH = 0;

	if(!event)
	{
		return -1;
	}

	memset(block, 0, sizeof(block));
	for(i = 0; i < event->ivdData.rectNum;i++)
	{
#if (defined(Ak3918AV100) || defined(FH885XV310) || defined(FH8862XX) || defined(GK7205V200) || defined(AUGENTIX))
		if(event->ivdData.rect[i].type != NK_HICHIP_IVD_TYPE_HD)
		{
			continue;
		}
#endif

		blockX = (event->ivdData.rect[i].x * MT_H_SIZE / event->ivdData.detectImageW);
		blockY = (event->ivdData.rect[i].y * MT_V_SIZE / event->ivdData.detectImageH);
		blockW = ((event->ivdData.rect[i].x + event->ivdData.rect[i].w) * MT_H_SIZE / event->ivdData.detectImageW);
		blockH = ((event->ivdData.rect[i].y + event->ivdData.rect[i].h) * MT_V_SIZE / event->ivdData.detectImageH);

		for(k = blockY; k < blockH; k++)
		{
			for(j = blockX; j < blockW; j++)
			{
				if(k*MT_H_SIZE + j > MT_H_SIZE * MT_V_SIZE - 1)//
				{
					break;
				}
				block[k*MT_H_SIZE + j] = 1;
			}
		}
	}

#ifdef NK_MT_DEBUG
	for(k = 0; k < MT_V_SIZE; k++)
	{
		for(j = 0; j < MT_H_SIZE; j++)
		{
			printf("%c", block[k*MT_H_SIZE + j] ? '#' : '.');
		}
		printf("\n");
	}
#endif

	return NK_PTZ_MT_SetDetectBlock(block);
}

NK_Int NK_PTZ_MT_SetDetectResult(NK_Int isBlock, NK_Char array[MT_V_SIZE * MT_H_SIZE], lpSDK_ENC_EVENT event)
{
	if(isBlock && array)
	{
		NK_PTZ_MT_SetDetectBlock(array);
		//
		if(event && event->ivdData.rectNum == 0)
		{
			pthread_mutex_lock (&g_st_MtCtrl.Mtmutex);
			event->ivdData.rect[0].x = g_st_MtCtrl.coord.nMdLeft * event->ivdData.detectImageW / MT_H_SIZE;
			event->ivdData.rect[0].y = g_st_MtCtrl.coord.nMdTop * event->ivdData.detectImageH / MT_V_SIZE;
			event->ivdData.rect[0].w = (g_st_MtCtrl.coord.nMdRight - g_st_MtCtrl.coord.nMdLeft + 1) * event->ivdData.detectImageW / MT_H_SIZE;
			event->ivdData.rect[0].h = (g_st_MtCtrl.coord.nMdBottom - g_st_MtCtrl.coord.nMdTop + 1) * event->ivdData.detectImageH / MT_V_SIZE;
			event->ivdData.rect[0].type = NK_HICHIP_IVD_TYPE_MD;
			pthread_mutex_unlock (&g_st_MtCtrl.Mtmutex);
		}
	}
	else
	{
		NK_PTZ_MT_SetDetectEvent(event);
	}
	return 0;
}

int set_box_rect(MT_RECTANGLE *rect)
{
    //FixMe: 22x18
//	NK_DEBUG("set_box_rect %d.%d %d.%d", rect->pt.px, rect->pt.py, rect->width, rect->height);

    return 0;
}

NK_Int NK_PTZ_MT_Check()
{
	pthread_mutex_lock (&g_st_MtCtrl.Mtmutex);
	if(0 == g_st_MtCtrl.coord.nMdLeft && 0 == g_st_MtCtrl.coord.nMdRight
		&& 0 == g_st_MtCtrl.coord.nMdTop && 0 == g_st_MtCtrl.coord.nMdBottom)
	{
		pthread_mutex_unlock (&g_st_MtCtrl.Mtmutex);
		return NK_FALSE;
	}
	pthread_mutex_unlock (&g_st_MtCtrl.Mtmutex);
	return NK_TRUE;
}
/**
 * 
 * @param *pAngleX x
 * @param *pAngleY y
 * @return 0 need no rotation; 1 need rotation; 2 need rotation and reset to inital position, -1 param error, no effect
 */

NK_Int NK_PTZ_MT_GetTracking(NK_Int *pAngleX, NK_Int *pAngleY)
{
	NK_Int bFilter;
	MT_POINT rt_angle = {0};
	int mv_cnt = 0;
	int mt_ret = 0;
    if ((NK_NULL == pAngleX) || (NK_NULL == pAngleY))
    {
        return -1;
    }
	static int nAngleX =  0;
	static int nAngleY = 0;
	static int nDirLCnt =  0;
	static int nDirRCnt =  0;

#if (defined(Ak3918AV100) || defined(FH885XV310) || defined(FH8862XX) || defined(GK7205V200) || defined(AUGENTIX))
	bFilter = NK_FALSE;
#endif

	if (NK_PTZ_MT_Check())
	{
		MT_RECTANGLE rect = {{0}};
		pthread_mutex_lock (&g_st_MtCtrl.Mtmutex);
		rect.pt.px = g_st_MtCtrl.coord.nMdLeft;
		rect.pt.py = g_st_MtCtrl.coord.nMdTop;
		rect.width = g_st_MtCtrl.coord.nMdRight - g_st_MtCtrl.coord.nMdLeft + 1;
		rect.height =g_st_MtCtrl.coord.nMdBottom - g_st_MtCtrl.coord.nMdTop + 1;
		pthread_mutex_unlock (&g_st_MtCtrl.Mtmutex);
		set_box_rect(&rect);

		mt_ret = NK_MT_tracking(g_st_MtCtrl.hMt, MT_H_SIZE, &rect, &rt_angle);
		if (mt_ret > 0)
		{
			if(nAngleX > rt_angle.px)
			{
				nDirLCnt++;
				nDirRCnt = 0;
			}
			if(nAngleX < rt_angle.px)
			{
				nDirRCnt++;
				nDirLCnt = 0;
			}

			////10
			if(rt_angle.px < 10)
			{
				rt_angle.px = 10;
			}

			if(rt_angle.px > (g_st_MtCtrl.nMTHorizontalAngleMax - 10))
			{
				rt_angle.px = g_st_MtCtrl.nMTHorizontalAngleMax - 10;
			}

			NK_DEBUG("***need turn to %d, %d **nDirRCnt:%d ddYCnt:%d**bFilter:%d**",rt_angle.px, rt_angle.py,nDirRCnt,nDirLCnt,bFilter);
			if(NK_FALSE == bFilter)
			{
				nAngleX = rt_angle.px;
				nAngleY = rt_angle.py;
				nDirLCnt = 0;
				nDirRCnt = 0;
			}
			else
			{
				if(nDirRCnt > 1 || nDirLCnt > 1 || rt_angle.py != nAngleY)
				{
					nAngleX = rt_angle.px;
					nAngleY = rt_angle.py;
					nDirLCnt = 0;
					nDirRCnt = 0;
				}
				else
				{
					return 0;
				}
			}
		}
	}
    *pAngleX = rt_angle.px;
    *pAngleY = rt_angle.py;
    return mt_ret;
}

/**
 *  
 * @return -10
 */
NK_Int NK_PTZ_MT_WaitRotating()
{
    return NK_MT_wait_camera_rotation(g_st_MtCtrl.hMt);
}

/**
 * 
 * @param angleX x
 * @param angleY y
 * @return -10
 */
NK_Int NK_PTZ_MT_UpdateAngle(NK_Int angleX, NK_Int angleY)
{
	pthread_mutex_lock (&g_st_MtCtrl.Mtmutex);
    g_st_MtCtrl.curAngle.px = angleX;
    g_st_MtCtrl.curAngle.py = angleY;
    g_st_MtCtrl.coord.nMdTop = 0;
    g_st_MtCtrl.coord.nMdBottom = 0;
    g_st_MtCtrl.coord.nMdLeft = 0;
    g_st_MtCtrl.coord.nMdRight = 0;
	pthread_mutex_unlock (&g_st_MtCtrl.Mtmutex);
    return NK_MT_update_camera_angle(g_st_MtCtrl.hMt, g_st_MtCtrl.curAngle.px, g_st_MtCtrl.curAngle.py);
}

/**
 * 
 * @return -10
 */
NK_Int NK_PTZ_MT_SyncRotationFrames()
{
    return 0;
}

/**
 * /
 * @param bEnable 01
 * @return -10
 */
NK_Int NK_PTZ_MT_BoxRectEnable(NK_Int bEnable)
{
    g_st_MtCtrl.bBoxRect = bEnable;
    return 0;
}

NK_Int NK_PTZ_MT_Set_mera_Rtation_Rnge(short min_agl_h, short max_agl_h,short min_agl_v, short max_agl_v)
{
	NK_MT_set_camera_rotation_range(g_st_MtCtrl.hMt,min_agl_h,max_agl_h,min_agl_v,max_agl_v);
	return 0;
}

NK_Int NK_PTZ_MT_Set_reverse_rotation_direction(NK_Int nHorizontal,NK_Int nVertical)
{
	if(NK_TRUE == nHorizontal)
	{
		NK_MT_reverse_rotation_direction_h(g_st_MtCtrl.hMt);
	}

	if(NK_TRUE == nVertical)
	{
		NK_MT_reverse_rotation_direction_v(g_st_MtCtrl.hMt);
	}
	return 0;
}

///()
NK_Int NK_PTZ_MT_TurnMulti(NK_Int nMulti)
{
	NK_MT_TurnMulti(g_st_MtCtrl.hMt,nMulti);
	return 0;
}

NK_Int NK_PTZ_MT_Clean()
{
	usleep(200*1000);///mdclean
	pthread_mutex_lock (&g_st_MtCtrl.Mtmutex);
	g_st_MtCtrl.coord.nMdLeft = 0;
	g_st_MtCtrl.coord.nMdTop = 0;
	g_st_MtCtrl.coord.nMdRight = 0;
	g_st_MtCtrl.coord.nMdBottom = 0;
	pthread_mutex_unlock (&g_st_MtCtrl.Mtmutex);
	return 0;
}
