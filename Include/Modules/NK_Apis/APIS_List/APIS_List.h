/********************************************************************************************************
  Copyright
*********************************************************************************************************
 *
 * 
 * @file nk_list.h
 * @brief 
 * @author
 * @date 2017/10/10
 * @version 0.1
 *
 * 
 * --
 * |||
 * --|--|--|--
 * wenson| 20171010 | 0.1 | 
 *
 *********************************************************************************************************/

#include "NkUtils/types.h"

#ifndef __NK_LIST_H__
#define __NK_LIST_H__

#ifdef __cplusplus
extern "C" {
#endif

typedef struct nkLIST_NODE NK_LIST_NODE_S;

typedef void (*NK_DESTROY_FN)(NK_PVoid data);
typedef NK_Int (*NK_CB_FN)(NK_PVoid data, NK_PVoid user_data);
typedef NK_Int (*NK_IO_FN)(NK_UInt32 fd, NK_UInt32 event, NK_PVoid data, NK_PVoid user_data);
typedef NK_Int (*NK_COMP_FN)(NK_PVoid dataA, NK_PVoid dataB);
typedef NK_Int (*NK_FUNC_T)(NK_Int , NK_Int);

struct nkLIST_NODE
{
	NK_PVoid data;
	NK_LIST_NODE_S* down;
};

typedef struct nkLIST
{
	NK_LIST_NODE_S* top;
	NK_LIST_NODE_S* iter;
	int size;
	int item_size;
	NK_COMP_FN f_comp;
	NK_DESTROY_FN f_destroy;
	void* mutex;
}NK_LIST_S;

/**
 * 
 * 
 * iItemSize  freeFn 2
 * 1iItemSize > 0freeFn == NULL
 *		
 *		MEMDUP
 * 		POPFREEfreeFN
 * 2iItemSize > 0freeFn != NULL
 *		
 * 3iItemSize == 0freeFn == NULL
 *		
 * 4) itemsize == 0, freenFn != NULL
 *		
 *		POP
 *  	free
 * @brief 
 * @param int iItemSize ,
 * @param NK_Boolean bThreadSafe
 * 	
 * @param NK_COMP_FN comp
 * @return NK_LIST_S, 
 **/
NK_LIST_S *NK_LIST_New(NK_Int iItemSize, NK_Boolean bThreadSafe, NK_COMP_FN comp, NK_DESTROY_FN freeFn);

/**
 * 
 * @brief 
 * @param NK_LIST_S *list ,
 **/
void NK_LIST_Free(NK_LIST_S *list);

/**
 * 
 * @brief 
 * @param NK_LIST_S *list ,
 * @return NK_LIST_S, 
 **/
NK_LIST_S *NK_LIST_Dup(NK_LIST_S *list);

/**
 * 
 * @brief 
 * @param NK_LIST_S *list ,
 * @param NK_COMP_FN comp
 **/
void NK_LIST_SetCompare(NK_LIST_S *list, NK_COMP_FN comp);

/**
 * 
 * @brief 
 * @param NK_LIST_S *list ,
 **/
void NK_LIST_Reset(NK_LIST_S *list);

/**
 * 
 * @brief 
 * @param NK_LIST_S *list ,
 * @return NK_Boolean, TRUEFALSE
 **/
NK_Boolean NK_LIST_IsEmpty(NK_LIST_S *list);

/**
 * 
 * @brief 
 * @param NK_LIST_S *list ,
 * @return int, -1
 **/
int NK_LIST_GetSize(NK_LIST_S *list);

/**
 * , LIFO
 * @brief 
 * @param NK_LIST_S *list ,
 * @param NK_PVoid item , 
 * @return int, 0-1
 * @note 
 *	1ITEM SIZE0
 *	ITEM SIZE0
 **/
NK_Int NK_LIST_Push(NK_LIST_S *list,NK_PVoid item);

/**
 * , 
 * @brief 
 * @param NK_LIST_S *list ,
 * @param NK_PVoid item , 
 * @return int, 0-1
 * @note 
 *	1ITEM SIZE0
 *	ITEM SIZE0
 **/
NK_Int NK_LIST_Add(NK_LIST_S *list,NK_PVoid item);

/**
 * , ,
 * NK_LIST_Add
 * @brief 
 * @param NK_LIST_S *list ,
 * @param NK_PVoid item , 
 * @return int, 0-1
 * @note 
 *	1ITEM SIZE0
 *	ITEM SIZE0
 **/
NK_Int NK_LIST_AddEx(NK_LIST_S *list,NK_PVoid item);


/**
 * 
 * @brief 
 * @param NK_LIST_S *list ,
 * @param NK_PVoid item , 
 * @param NK_Boolean bAllowTheSame , 
 * @return int, 0-1
 **/
NK_Int NK_LIST_AddByInc(NK_LIST_S *list,NK_PVoid item, NK_Boolean bAllowTheSame);

/**
 * 
 * @brief 
 * @param NK_LIST_S *list ,
 * @param NK_PVoid item , 
 * @param NK_Boolean bAllowTheSame , 
 * @return int, 0-1
 **/
NK_Int NK_LIST_AddByDec(NK_LIST_S *list,NK_PVoid item, NK_Boolean bAllowTheSame);


/**
 * 
 * @brief 
 * @param NK_LIST_S *list ,
 * @param NK_PVoid item OUT,BUFFER
 * @return int, 0-1
 * @note 
 *	1item
 *	2GETPOP
 **/
NK_Int NK_LIST_CopyData(NK_LIST_S *list, NK_PVoid item);


/**
 * 
 * @brief 
 * @param NK_LIST_S *list ,
 * @param NK_PVoid item OUT,BUFFER
 * @return NK_PVoid, NULL
 * @note 
 *	1
 **/
NK_PVoid NK_LIST_Pop(NK_LIST_S *list,NK_PVoid pitem);

/**
 * 
 * @brief 
 * @param NK_LIST_S *list ,
 * @param NK_PVoid item , 
 * @return int, 0-1
 * @note 
 **/
int NK_LIST_Delete(NK_LIST_S *list,NK_PVoid pitem);
int NK_LIST_DeleteNolock(NK_LIST_S *list,NK_PVoid pitem);

NK_Void* NK_LIST_Detach(NK_LIST_S *thiz,NK_PVoid pitem);


NK_Void* NK_LIST_Iter(NK_LIST_S *list);
NK_Void* NK_LIST_IterNext(NK_LIST_S *list, NK_Void *iter);
NK_Void* NK_LIST_IterGetData(NK_Void *iter);


void NK_LIST_Foreach(NK_LIST_S *list,void (*visit)(NK_LIST_S *, void *));

/**
 * 
 * @brief 
 * @param NK_LIST_S *list ,
 * @param NK_PVoid item , 
 * @return int, 0
 **/
NK_Int NK_LIST_Find(NK_LIST_S *thiz, NK_PVoid pitem);

/**
 * 
 * @brief 
 * @param NK_LIST_S *list ,
 * @param NK_PVoid item , 
 * @return NK_PVoid, NULL
 **/
NK_PVoid NK_LIST_Get(NK_LIST_S *list, NK_PVoid pitem);


#ifdef __cplusplus
}
#endif
#endif /* __NK_LIST_H__ */

