#ifndef __AUGENTIX_DRAW_BOX_H__
#define __AUGENTIX_DRAW_BOX_H__

#define MAX_RECTS NK_HICHIP_IVD_MAX_RECT
#define MAX_BOX_NUM (5)
#define MAX_CHN_NUM (2)

int Augentix_DrawBoxInit();
int Augentix_DrawBox(int nChn, int nIdex, UINT16 x, UINT16 y, UINT16 w, UINT16 h, int type);
int Augentix_CleanBox(int nChn, int nIdex);
int Augentix_DrawBoxDeinit();
int Augentix_CleanAllBox();

#endif
