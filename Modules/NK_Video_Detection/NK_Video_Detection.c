#include "NK_Export.h"

stVideoDetParam g_stVDetParam;

/* note: r1r130%r2falser1 */
static NK_Boolean __is_center_moved(pstRECT_Ex r1, pstRECT_Ex r2 , NK_Int nIntersect)
{
    NK_DFloat centerX1, centerY1;
    NK_DFloat centerX2, centerY2;
    NK_Int r = 0;

    if (abs(r1->nPosx - r2->nPosx) > abs(r1->nPosy - r2->nPosy)) {
        r = r1->nWidth * nIntersect / 100;
    }
    else {
        r = r1->nHeight * nIntersect / 100;
    }

    centerX1 = (r1->nWidth / 2) + r1->nPosx;
    centerY1 = (r1->nHeight / 2) + r1->nPosy;
    centerX2 = (r2->nWidth / 2) + r2->nPosx;
    centerY2 = (r2->nHeight / 2) + r2->nPosy;

    return r >= (NK_Int)sqrt(pow(centerX2 - centerX1, 2) + pow(centerY2 - centerY1, 2)) ? NK_False : NK_True;
}

/* note: r1r2r1r1 */
static NK_UInt32 cal_intersect_percentage(pstRECT_Ex r1, pstRECT_Ex r2)
{
    NK_UInt32 intersect = 0;
    NK_UInt32 x;
    NK_UInt32 y;

    for (x = 0; x < r2->nWidth; x++) {
        for (y = 0; y < r2->nHeight; y++) {
            if (((x + r2->nPosx) >= r1->nPosx) && ((x + r2->nPosx) <= r1->nPosx + r1->nWidth) && ((y + r2->nPosy) >= r1->nPosy) && ((y + r2->nPosy) <= r1->nPosy + r1->nHeight)) {
                intersect++;
            }
        }
    }

    return ((intersect * 100) / (r1->nWidth * r1->nHeight));
}

/* note: r1r2 */
static NK_Int __get_move_pixel(pstRECT_Ex r1, pstRECT_Ex r2 , NK_Int nIntersect)
{
    NK_DFloat centerX1, centerY1;
    NK_DFloat centerX2, centerY2;
    NK_Int r = 0;

    if (abs(r1->nPosx - r2->nPosx) > abs(r1->nPosy - r2->nPosy)) {
        r = r1->nWidth * nIntersect / 100;
    }
    else {
        r = r1->nHeight * nIntersect / 100;
    }

    centerX1 = (r1->nWidth / 2) + r1->nPosx;
    centerY1 = (r1->nHeight / 2) + r1->nPosy;
    centerX2 = (r2->nWidth / 2) + r2->nPosx;
    centerY2 = (r2->nHeight / 2) + r2->nPosy;

    return (NK_Int)sqrt(pow(centerX2 - centerX1, 2) + pow(centerY2 - centerY1, 2));
}

static NK_Void nk_vehicle_evt_correct(pstVideoDetRst pVehicleEvt)
{
    NK_Boolean bDirtyData[NK_MAX_RECT_RST_NUM] = {NK_False, };
    memset(bDirtyData, 0, sizeof(bDirtyData));
    NK_Boolean bCorrected = NK_False;
    NK_UInt32 n1, n2;
    stVideoDetRst stCorrectedRst;
    memset(&stCorrectedRst, 0, sizeof(stCorrectedRst));
    stRECT_Ex stFullScreenRc = {
        .nPosx = 0,
        .nPosy = 0,
        .nWidth = CHN16_WIDTH,
        .nHeight = CHN16_HEIGHT,
    };

    /* 80% */
    for (n1 = 0; n1 < pVehicleEvt->nCnt; n1++) {
        if (85 <= cal_intersect_percentage(&stFullScreenRc, &pVehicleEvt->stRect[n1])) {
            bDirtyData[n1] = NK_True;
            bCorrected = NK_True;
        }
    }

    /*  */
    for (n1 = 0; n1 < pVehicleEvt->nCnt; n1++) {
        for (n2 = n1 + 1; n2 < pVehicleEvt->nCnt; n2++) {
            if (NK_True == bDirtyData[n2] || NK_True == bDirtyData[n1])
                continue;

            if (80 <= cal_intersect_percentage(&pVehicleEvt->stRect[n1], &pVehicleEvt->stRect[n2])
                || 80 <= cal_intersect_percentage(&pVehicleEvt->stRect[n2], &pVehicleEvt->stRect[n1])) {
                if ((pVehicleEvt->stRect[n1].nWidth * pVehicleEvt->stRect[n1].nHeight)
                    > (pVehicleEvt->stRect[n2].nWidth * pVehicleEvt->stRect[n2].nHeight)) {
                        bDirtyData[n1] = NK_True;   ///< n1n2
                        bCorrected = NK_True;
                }
                else {
                    bDirtyData[n2] = NK_True;   ///< n2n1
                    bCorrected = NK_True;
                }
            }
        }
    }

    /*  */
    if (bCorrected) {
        for (n1 = 0; n1 < pVehicleEvt->nCnt; n1++) {
            if (bDirtyData[n1])
                continue;

            memcpy(&pVehicleEvt->stRect[stCorrectedRst.nCnt], &pVehicleEvt->stRect[n1], sizeof(stRECT_Ex));
            stCorrectedRst.stRect[stCorrectedRst.nCnt].nScore = pVehicleEvt->stRect[n1].nScore;
            stCorrectedRst.nCnt++;
        }

        memcpy(pVehicleEvt, &stCorrectedRst, sizeof(stVideoDetRst));
    }

    return;
}

static NK_Void nk_vehicle_evt_correct_ex(pVDetRst pEvtInfo)
{
    NK_UInt32 n1, n2, n3, n4;
    pstVideoDetParam thiz = &g_stVDetParam;

    /*  */
    for (n1 = 0 ; n1 < MAX_RESEULT_SIZE ; n1++)
    {
        nk_vehicle_evt_correct(&pEvtInfo[n1].stVehicleResult);
    }

    /*  */
    for (n1 = 0; n1 < MAX_RESEULT_SIZE; n1++) {
        for (n2 = 0; n2 < pEvtInfo[n1].stVehicleResult.nCnt; n2++) {
            if (thiz->stCfgs.stVehicleCfgs.nDefConfid <= pEvtInfo[n1].stVehicleResult.stRect[n2].nScore) {
                continue;
            }

            for (n3 = 0; n3 < MAX_RESEULT_SIZE; n3++) {
                for (n4 = 0; n4 < pEvtInfo[n3].stVehicleResult.nCnt; n4++) {
                    if (thiz->stCfgs.stVehicleCfgs.nDefConfid > pEvtInfo[n3].stVehicleResult.stRect[n4].nScore) {
                        continue;
                    }

                    /*  */
                    if (!__is_center_moved(&pEvtInfo[n1].stVehicleResult.stRect[n2],
                                            &pEvtInfo[n3].stVehicleResult.stRect[n4],
                                            thiz->stCfgs.stVehicleCfgs.nDefIntersect)) {
                        pEvtInfo[n1].stVehicleResult.stRect[n2].nScore = thiz->stCfgs.stVehicleCfgs.nDefConfid;
                    }
                }
            }
        }
    }

    /*  */
    for(n1 = 0 ; n1 < thiz->stStanderRst.stVehicleResult.nCnt; n1++)
    {
        for (n2 = 0; n2 < MAX_RESEULT_SIZE; n2++)
        {
            for (n3 = 0; n3 < pEvtInfo[n2].stVehicleResult.nCnt; n3++)
            {
                if (thiz->stCfgs.stVehicleCfgs.nDefConfid <= pEvtInfo[n2].stVehicleResult.stRect[n3].nScore) {
                    continue;
                }

                /*  */
                if (!__is_center_moved(&thiz->stStanderRst.stVehicleResult.stRect[n1],
                                        &pEvtInfo[n2].stVehicleResult.stRect[n3],
                                        thiz->stCfgs.stVehicleCfgs.nDefIntersect)) {
                    pEvtInfo[n2].stVehicleResult.stRect[n3].nScore = thiz->stCfgs.stVehicleCfgs.nDefConfid;
                }
            }
        }
    }

    return;
}

static NK_Void nk_vehicle_evt_delete_low_confid_ex(pVDetRst pEvtInfo)
{
    pstVideoDetParam thiz = &g_stVDetParam;

    NK_Boolean bDirtyData[NK_MAX_RECT_RST_NUM] = {NK_False, };
    memset(bDirtyData, 0, sizeof(bDirtyData));
    NK_Boolean bCorrected = NK_False;
    NK_UInt32 n1, n2;
    stVideoDetRst stCorrectedRst;
    memset(&stCorrectedRst, 0, sizeof(stCorrectedRst));

    for (n1 = 0; n1 < MAX_RESEULT_SIZE; n1++) {
        /*  */
        for (n2 = 0; n2 < pEvtInfo[n1].stVehicleResult.nCnt; n2++) {
            if (thiz->stCfgs.stVehicleCfgs.nDefConfid > pEvtInfo[n1].stVehicleResult.stRect[n2].nScore) {
                bDirtyData[n2] = NK_True;
                bCorrected = NK_True;
            }
        }

        /*  */
        if (bCorrected) {
            for (n2 = 0; n2 < pEvtInfo[n1].stVehicleResult.nCnt; n2++) {
                if (bDirtyData[n2])
                    continue;

                memcpy(&stCorrectedRst.stRect[stCorrectedRst.nCnt], &pEvtInfo[n1].stVehicleResult.stRect[n2], sizeof(stRECT_Ex));
                stCorrectedRst.stRect[stCorrectedRst.nCnt].nScore = pEvtInfo[n1].stVehicleResult.stRect[n2].nScore;
                stCorrectedRst.nCnt++;
            }

            memcpy(&pEvtInfo[n1].stVehicleResult, &stCorrectedRst, sizeof(stVideoDetRst));
        }

        memset(&stCorrectedRst, 0, sizeof(stCorrectedRst));
        memset(bDirtyData, 0, sizeof(bDirtyData));
    }

    return;
}

static NK_Boolean nk_vehicle_mov_detecte(pstVideoDetRst v1, pstVideoDetRst v2, NK_Int *nMovePixel)
{
    pstVideoDetParam thiz = &g_stVDetParam;

    NK_Boolean bMoved = NK_True;
    NK_UInt32 n1, n2;

    /* v1v2v1
         */
    for (n1 = 0; n1 < v1->nCnt; n1++) {
        for (n2 = 0; n2 < v2->nCnt; n2++) {
            if (!__is_center_moved(&v1->stRect[n1], &v2->stRect[n2] , thiz->stCfgs.stVehicleCfgs.nDefIntersect)) {
               nMovePixel[n1] = __get_move_pixel(&v1->stRect[n1], &v2->stRect[n2] , thiz->stCfgs.stVehicleCfgs.nDefIntersect);
            }
        }
//
//        if (NK_False == bMoved)
//            bMoved = NK_True;
//        else
//            return NK_True;
    }

    return NK_False;
}

#define MOV_PIX_MIN         (10)
#define MOV_PIX_INC_STEP     (7)
static NK_Boolean nk_vehicle_mov_detecte_ex(pVDetRst pEvtInfo , NK_UInt32 nTargetVehiclesCnt)
{
    NK_UInt32 n1, n2, n3;
    NK_Int nMovePixel[NK_MAX_RECT_RST_NUM];
    memset(nMovePixel, -1, sizeof(nMovePixel));

    NK_Int nMaxMovePixel[NK_MAX_RECT_RST_NUM];
    memset(nMaxMovePixel, 0, sizeof(nMaxMovePixel));

    NK_Int nMaxMovePixel1[NK_MAX_RECT_RST_NUM];
    memset(nMaxMovePixel1, 0, sizeof(nMaxMovePixel1));

    NK_Boolean bMoved = NK_False;

    /*  */
    for (n1 = 0; n1 < MAX_RESEULT_SIZE; n1++) {
        if (nTargetVehiclesCnt == pEvtInfo[n1].stVehicleResult.nCnt) {
            break;
        }
    }

    /*  */
    for (n2 = n1 + 1; n2 < MAX_RESEULT_SIZE; n2++) {
        if (nTargetVehiclesCnt == pEvtInfo[n2].stVehicleResult.nCnt) {
            /*  */
            nk_vehicle_mov_detecte(&pEvtInfo[n1].stVehicleResult, &pEvtInfo[n2].stVehicleResult, nMovePixel);

            for (n3 = 0; n3 < pEvtInfo[n1].stVehicleResult.nCnt; n3++) {
                if (nMovePixel[n3] == -1)
                    return NK_True;

                if (nMovePixel[n3] >= MOV_PIX_MIN)
                {
                    if (nMaxMovePixel1[n3] == 0 )
                    {
                        nMaxMovePixel1[n3] = NK_MAX(nMaxMovePixel1[n3], nMovePixel[n3]);
                    }


                    if (abs(nMovePixel[n3] - nMaxMovePixel1[n3]) > MOV_PIX_INC_STEP) {
                        NK_INFO("Detected Car moved between the frames");
                        bMoved  = NK_True;
                    }
                    else if (nMovePixel[n3] >= 80) {
                        NK_INFO("Detected Car moved between the frames");
                        bMoved  = NK_True;
                    }
                }
                nMaxMovePixel[n3] = NK_MAX(nMaxMovePixel[n3], nMovePixel[n3]);
            }
        }
    }

    return bMoved;
}

static NK_Boolean nk_vehicle_mov_detecte_ex2(pstVideoDetRst pstStoredVehicle, pstVideoDetRst pEvtVehicle, NK_Int *nMovePixel)
{
    NK_UInt32 nNoMovedCounter = 0;
    NK_UInt32 n1 , n2;
    pstVideoDetParam thiz = &g_stVDetParam;

    /*  */
    for(n1 = 0; n1 < pstStoredVehicle->nCnt; n1++)
    {
        for (n2 = 0; n2 < pEvtVehicle->nCnt; n2++)
        {
            if (!__is_center_moved(&pstStoredVehicle->stRect[n1] , &pEvtVehicle->stRect[n2] , thiz->stCfgs.stVehicleCfgs.nDefIntersect))
            {
                nMovePixel[n2] = __get_move_pixel(&pstStoredVehicle->stRect[n1] , &pEvtVehicle->stRect[n2] , thiz->stCfgs.stVehicleCfgs.nDefIntersect);
            }
        }
    }

    return NK_True;
}

static NK_Int nk_VDT_Fill_Rect(lpSDK_ENC_EVENT event, int type, stRECT_Ex *rect)
{
    int ii = 0;
    if(event->ivdData.rectNum >= NK_HICHIP_IVD_MAX_RECT){
        return -1;
    }

    for (ii = 0; ii < event->ivdData.rectNum; ii++)
    {
        if (event->ivdData.rect[ii].h < rect->nHeight)
        {
            memmove(&(event->ivdData.rect[ii+1]), &event->ivdData.rect[ii], (event->ivdData.rectNum - ii)*sizeof(stNK_EVENT_IVD_RECT));
            break;
        }
    }

    event->ivdData.rect[ii].type = type;
    event->ivdData.rect[ii].x = rect->nPosx;
    event->ivdData.rect[ii].y = rect->nPosy;
    event->ivdData.rect[ii].w = rect->nWidth;
    event->ivdData.rect[ii].h = rect->nHeight;
    event->ivdData.rectNum++;

    return 0;
}

static NK_Int NK_Video_Detection_Vichel_Handler(pVDetRst pEvtInfo)
{
    NK_Boolean bConfirmed = NK_False;
    pstVideoDetParam thiz = &g_stVDetParam;
    NK_Int32 n1, n2, n3;
    stVideoDetRst stVehicleResult;
    NK_UInt32 nVehicleCntEqual = 0;
    NK_UInt32 nVehicleCntInc = 0;
    NK_UInt32 nVehicleCntDec = 0;
    NK_UInt32 nMaxVehiclesDetected = 0;
    NK_UInt32 nMaxVehiclesStored = 0;
    memset(&stVehicleResult , 0 , sizeof(stVideoDetRst));

    pthread_mutex_lock(&thiz->VDTMutex);
    nMaxVehiclesStored = thiz->stStanderRst.stVehicleResult.nCnt;

    /*  */
    nk_vehicle_evt_correct_ex(pEvtInfo);
    nk_vehicle_evt_delete_low_confid_ex(pEvtInfo);

    /*  */
    for (n1 = 0; n1 < MAX_RESEULT_SIZE; n1++)
    {
        nMaxVehiclesDetected = NK_MAX(pEvtInfo[n1].stVehicleResult.nCnt, nMaxVehiclesDetected);

        /*  */
        if (nMaxVehiclesStored > pEvtInfo[n1].stVehicleResult.nCnt) {
            nVehicleCntDec++;
        }
        /*  */
        else if (nMaxVehiclesStored < pEvtInfo[n1].stVehicleResult.nCnt) {
            nVehicleCntInc++;
        }
        /*  */
        else {
            nVehicleCntEqual++;
        }
    }

    /*  */
    if (MAX_RESEULT_SIZE == nVehicleCntDec) {
        NK_INFO("Detected Car Num decrease %d -> %d", nMaxVehiclesStored, nMaxVehiclesDetected);
        bConfirmed = NK_True;
    }
    /*  */
    else if (3 <= nVehicleCntInc) {
        NK_INFO("Detected Car Num increase %d -> %d", nMaxVehiclesStored, nMaxVehiclesDetected);
        bConfirmed = NK_True;
    }
    /*  */
    else {
        ///
        if (nk_vehicle_mov_detecte_ex(pEvtInfo , nMaxVehiclesDetected)) {
            bConfirmed = NK_True;
        }
        ///
        else {
            NK_Int nMovePixel[NK_MAX_RECT_RST_NUM];
            memset(nMovePixel, -1, sizeof(nMovePixel));

            NK_Int nMaxMovePixel[NK_MAX_RECT_RST_NUM];
            memset(nMaxMovePixel, 0, sizeof(nMaxMovePixel));

            NK_Int nMaxMovePixel1[NK_MAX_RECT_RST_NUM];
            memset(nMaxMovePixel1, 0, sizeof(nMaxMovePixel1));

            NK_Boolean bMoved = NK_False;

            for (n1 = 0; n1 < MAX_RESEULT_SIZE; n1++) {
                if (nMaxVehiclesStored != pEvtInfo[n1].stVehicleResult.nCnt)
                    continue;

                //
                if (nk_vehicle_mov_detecte_ex2(&thiz->stStanderRst.stVehicleResult , &pEvtInfo[n1].stVehicleResult, nMovePixel)) {
//                    printf("mpp_vehicle_evt_filter_extra::moved between the frames and stored vehicles\n");
//                    bConfirmed = NK_True;
                }

                for (n3 = 0; n3 < pEvtInfo[n1].stVehicleResult.nCnt; n3++) {
                    if (nMovePixel[n3] == -1) {
                        bConfirmed = NK_True;
                    }

                    if (nMovePixel[n3] >= MOV_PIX_MIN)
                    {
                        if (nMaxMovePixel1[n3] == 0 )
                        {
                            nMaxMovePixel1[n3] = NK_MAX(nMaxMovePixel1[n3], nMovePixel[n3]);
                        }

                        if (nMovePixel[n3] - nMaxMovePixel1[n3] > MOV_PIX_INC_STEP) {
                            NK_INFO("Detected Car moved between frames and storaed");
                            bConfirmed  = NK_True;
                        }
                        else if (nMovePixel[n3] >= 80) {
                            bConfirmed  = NK_True;
                            NK_INFO("Detected Car moved between frames and storaed");
                        }
                    }
                    nMaxMovePixel[n3] = NK_MAX(nMaxMovePixel[n3], nMovePixel[n3]);
                }
            }
        }
    }

    /*  */
    if (bConfirmed)
    {
        for (n1 = MAX_RESEULT_SIZE - 1; n1 >= 0; n1--) {
            if (nMaxVehiclesDetected != pEvtInfo[n1].stVehicleResult.nCnt)
                continue;

            memset(&thiz->stStanderRst.stVehicleResult , 0 , sizeof(stVideoDetRst));
            memcpy(&thiz->stStanderRst.stVehicleResult , &pEvtInfo[n1].stVehicleResult , sizeof(stVideoDetRst));

            NK_INFO("Storage vehicle data update");

            break;
        }
    }

    pthread_mutex_unlock(&thiz->VDTMutex);
    return bConfirmed;
}

static NK_Int NK_Video_Detection_Human_Handler(pVDetRst pEvtInfo)
{
    NK_UInt32 n1, n2;
    pstVideoDetParam thiz = &g_stVDetParam;
    NK_Boolean bConfirmed = NK_False;

    //
    pthread_mutex_lock(&thiz->VDTMutex);
    for(n1 = 0 ; n1 < MAX_RESEULT_SIZE ; n1++)
    {
        for(n2 = 0 ; n2 < pEvtInfo[n1].stHumanResult.nCnt ; n2++)
        {
            if(thiz->stCfgs.stHumanCfgs.nDefConfid <= pEvtInfo[n1].stHumanResult.stRect[n2].nScore)
            {
                bConfirmed = NK_True;
                break;
            }
        }

        if(bConfirmed)
        {
            break;
        }
    }

    /*  */
    if (bConfirmed)
    {
        memset(&thiz->stStanderRst.stHumanResult , 0 , sizeof(stVideoDetRst));
        memcpy(&thiz->stStanderRst.stHumanResult , &pEvtInfo[n1].stHumanResult , sizeof(stVideoDetRst));
    }

    pthread_mutex_unlock(&thiz->VDTMutex);
    return bConfirmed;
}

static NK_Int NK_Video_Detection_Handler()
{
    NK_Int bEvent = NK_False;
    NK_UInt32 n1 = 0 , n2 = 0;
    pstVideoDetParam thiz = &g_stVDetParam;
    stSDK_ENC_EVENT event;
    memset(&event, 0, sizeof(stSDK_ENC_EVENT));
    stSDK_ENC_EVENT tmpevent;
    memset(&tmpevent, 0, sizeof(stSDK_ENC_EVENT));

    stVDetRst stRst[MAX_RESEULT_SIZE];
    memset(stRst , 0 , sizeof(stVDetRst) * MAX_RESEULT_SIZE);

    //
    void __list_foreach(NK_LIST_S *pslt, pstVideoDetRst node)
    {
        for (n2 = 0; n2 < node->nCnt ; n2++)
        {
            if(NK_HICHIP_IVD_TYPE_HD == node->stRect[n2].nLable)
            {
                memcpy(&stRst[n1].stHumanResult.stRect[stRst[n1].stHumanResult.nCnt] , &node->stRect[n2] ,sizeof(stRECT_Ex));
                stRst[n1].stHumanResult.nCnt++;
            }
            else if(NK_HICHIP_IVD_TYPE_VEHICLED == node->stRect[n2].nLable)
            {
                memcpy(&stRst[n1].stVehicleResult.stRect[stRst[n1].stVehicleResult.nCnt] , &node->stRect[n2] ,sizeof(stRECT_Ex));
                stRst[n1].stVehicleResult.nCnt++;
            }
        }
        n1++;
    }

    NK_LIST_Foreach(thiz->plstResult , (void (*)(NK_LIST_S *, void *))__list_foreach);

    //handle
    if(NK_True == NK_Video_Detection_Human_Handler(stRst))
    {
        event.ivdData.type |= NK_HICHIP_IVD_TYPE_HD;
        bEvent = NK_True;
    }

    //handle
    if(NK_True == NK_Video_Detection_Vichel_Handler(stRst))
    {
        event.ivdData.type |= NK_HICHIP_IVD_TYPE_VEHICLED;
        bEvent = NK_True;
    }

    //
    if(NK_True == bEvent)
    {
        //
        stVideoDetRst stStanderRst;
        memset(&stStanderRst , 0 , sizeof(stVideoDetRst));
        NK_Video_Detection_GetStanderRst(&stStanderRst);

        for(n1 = 0; n1 < stStanderRst.nCnt ; n1++)
        {
            nk_VDT_Fill_Rect(&event, stStanderRst.stRect[n1].nLable , &stStanderRst.stRect[n1]);
        }

        event.ivdData.detViChn = 0;
        event.ivdData.detectImageW = CHN16_WIDTH;
        event.ivdData.detectImageH = CHN16_HEIGHT;


        //
        if(!thiz->alarmCallback)
        {
            if(MAX_EVENT_SIZE > NK_LIST_GetSize(thiz->plstEvent))
            {
                NK_LIST_Add(thiz->plstEvent , &event);
            }
        }
    }

    if(thiz->alarmCallback)
    {
        //
        while(NK_Nil != NK_LIST_Pop(thiz->plstEvent , &tmpevent))
        {
            NK_EXPECT_CONTINUE(NK_TRUE != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_COOLDOWN_STATUS));
            thiz->alarmCallback(0, NULL, &tmpevent);
        }

        NK_EXPECT_RETURN_VAL(NK_TRUE != NK_CONFIG_GetStatus(SYS_STATUS_TYPE_COOLDOWN_STATUS), 0);
        //
        if(NK_True == bEvent)
        {
            thiz->alarmCallback(0, NULL, &event);
        }
    }

    return 0;
}

static NK_Void * NK_Video_Detection_Handle_Loop(NK_Void * arg)
{
    stVideoDetRst stVDTResult;
    pstVideoDetParam thiz = &g_stVDetParam;

    HTHREAD phThread = (HTHREAD)arg;

#ifdef SUPPORT_BATIPC
    //LPCM
    stVideoDetRst stLPCMRst;
    memset(&stLPCMRst , 0 , sizeof(stVDetRst));
    if(-1 != NK_LPCM_GetVDTRst(&stLPCMRst))
    {
        //
        NK_Video_Detection_SetStanderRst(&stLPCMRst);
    }
#endif

    while(APIS_THR_Triger(phThread))
    {
        if(EN_SYS_STATUS_SYSTEM_STOP == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_SYSTEM)
            || NK_TRUE == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_COOLDOWN_STATUS)
            || NK_WORKSTA_PRODUCTION_TEST == NK_CONFIG_GetStatus(SYS_STATUS_TYPE_WORKSTATUS))
        {
            sleep(1);
        }

        if(MAX_RESEULT_SIZE <= NK_LIST_GetSize(thiz->plstResult))
        {
            //
            NK_Video_Detection_Handler();

            //
            NK_LIST_Pop(thiz->plstResult , &stVDTResult);
        }

        memset(&stVDTResult , 0 , sizeof(stVideoDetRst));
        if(NK_True == APIS_VHD_Det_ResultEx(&stVDTResult))
        {
            //
            NK_LIST_Add(thiz->plstResult , &stVDTResult);
        }

        usleep(100 * 1000);
    };

    APIS_THR_Cancel(thiz->pTHead);
    return NK_Nil;
}

NK_Int NK_Video_Detection_Init()
{
    pstVideoDetParam thiz = &g_stVDetParam;

    if(thiz->bInit)
    {
        NK_ERROR("Module is init");
        return -1;
    }

    memset(thiz , 0 , sizeof(stVideoDetParam));

    /*  */
    thiz->stCfgs.stHumanCfgs.nDefConfid = NK_METADATA_GetNumber("$.SmartDetect.Human.Confidence" , 650);

    /*  */
    thiz->stCfgs.stVehicleCfgs.nDefConfid = NK_METADATA_GetNumber("$.SmartDetect.Vehicle.Confidence" , 780);
    thiz->stCfgs.stVehicleCfgs.nDefIntersect = NK_METADATA_GetNumber("$.SmartDetect.Vehicle.Intersect" , 40);

    //
    thiz->plstResult = NK_LIST_New(sizeof(stVideoDetRst), NK_TRUE, NK_Nil, NK_Nil);
    if(NK_Nil == thiz->plstResult)
    {
        NK_ERROR("List Result New Err");
        return -1;
    }

    //
    thiz->plstEvent = NK_LIST_New(sizeof(stSDK_ENC_EVENT), NK_TRUE, NK_Nil, NK_Nil);
    if(NK_Nil == thiz->plstEvent)
    {
        NK_ERROR("List Event New Err");
        return -1;
    }

    thiz->pTHead = APIS_THR_CreateEx(NK_Video_Detection_Handle_Loop , NK_Nil);
    if(NK_Nil == thiz->pTHead)
    {
        NK_ERROR("Detection_Handle Create Err");
        if(thiz->plstResult)
        {
            NK_LIST_Free(thiz->plstResult);
            thiz->plstResult = NK_Nil;
        }

        if(thiz->plstEvent)
        {
            NK_LIST_Free(thiz->plstEvent);
            thiz->plstEvent = NK_Nil;
        }
        return -1;
    }

    pthread_mutex_init(&thiz->VDTMutex, NULL);

    NK_INFO("Init Success CarConf:%d Ines:%d HumamConf:%d" , thiz->stCfgs.stVehicleCfgs.nDefConfid,
                                                             thiz->stCfgs.stVehicleCfgs.nDefIntersect,
                                                             thiz->stCfgs.stHumanCfgs.nDefConfid);

    thiz->bInit = NK_True;

    return 0;
}

NK_Int NK_Video_Detection_DeInit()
{
    pstVideoDetParam thiz = &g_stVDetParam;

    if(!thiz->bInit)
    {
        NK_ERROR("Module is not init");
        return -1;
    }

    if(thiz->plstResult)
    {
        NK_LIST_Free(thiz->plstResult);
        thiz->plstResult = NK_Nil;
    }

    if(thiz->plstEvent)
    {
        NK_LIST_Free(thiz->plstEvent);
        thiz->plstEvent = NK_Nil;
    }

    if(thiz->pTHead)
    {
        APIS_THR_Destory(thiz->pTHead);
        thiz->pTHead = NK_Nil;
    }

    pthread_mutex_destroy(&thiz->VDTMutex);

    NK_INFO("DeInit Success");
    thiz->bInit = NK_False;

    return 0;
}

//
NK_Int NK_Video_Detection_GetStanderRst(pstVideoDetRst pVdtRst)
{
    NK_Int n1 = 0;
    pstVideoDetParam thiz = &g_stVDetParam;
    stVDetRst stStanderRst;

    if(!pVdtRst)
    {
        return -1;
    }

    memset(&stStanderRst , 0 , sizeof(stVDetRst));
    pthread_mutex_lock(&thiz->VDTMutex);
    memcpy(&stStanderRst , &thiz->stStanderRst , sizeof(stVDetRst));
    pthread_mutex_unlock(&thiz->VDTMutex);

    for(n1 = 0 ; n1 < stStanderRst.stHumanResult.nCnt ; n1++)
    {
        memcpy(&pVdtRst->stRect[pVdtRst->nCnt] , &stStanderRst.stHumanResult.stRect[n1] , sizeof(stRECT_Ex));
        pVdtRst->nCnt++;
    }

    for(n1 = 0 ; n1 < stStanderRst.stVehicleResult.nCnt ; n1++)
    {
        memcpy(&pVdtRst->stRect[pVdtRst->nCnt] , &stStanderRst.stVehicleResult.stRect[n1] , sizeof(stRECT_Ex));
        pVdtRst->nCnt++;
    }

    return 0;
}

//
NK_Int NK_Video_Detection_SetStanderRst(pstVideoDetRst pVdtRst)
{
    NK_Int n1 = 0;
    pstVideoDetParam thiz = &g_stVDetParam;
    stVDetRst stStanderRst;

    if(!pVdtRst)
    {
        return -1;
    }

    memset(&stStanderRst , 0 , sizeof(stVDetRst));

    for(n1 = 0 ; n1 < pVdtRst->nCnt ; n1++)
    {
        if(NK_HICHIP_IVD_TYPE_HD == pVdtRst->stRect[n1].nLable)
        {
            memcpy(&stStanderRst.stHumanResult.stRect[stStanderRst.stHumanResult.nCnt] , &pVdtRst->stRect[n1] ,sizeof(stRECT_Ex));
            stStanderRst.stHumanResult.nCnt++;
        }
        else if(NK_HICHIP_IVD_TYPE_VEHICLED == pVdtRst->stRect[n1].nLable)
        {
            memcpy(&stStanderRst.stVehicleResult.stRect[stStanderRst.stVehicleResult.nCnt] , &pVdtRst->stRect[n1] ,sizeof(stRECT_Ex));
            stStanderRst.stVehicleResult.nCnt++;
        }
    }

    pthread_mutex_lock(&thiz->VDTMutex);
    memcpy(&thiz->stStanderRst , &stStanderRst , sizeof(stVDetRst));
    pthread_mutex_unlock(&thiz->VDTMutex);

    return 0;
}

//
NK_Int NK_Video_Detection_SetAlarmCallBack(fSDK_EVENT_DO_TRAP do_trap)
{
    pstVideoDetParam thiz = &g_stVDetParam;

    if(thiz->alarmCallback)
    {
        return -1;
    }
    else
    {
        thiz->alarmCallback = do_trap;
    }

    return 0;
}
