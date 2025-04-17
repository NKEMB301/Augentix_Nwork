/******************************************************************************

  Copyright

 ******************************************************************************
  File Name    : stack.c
  Version       : Initial Draft
  Author        : (kaga)
  Created       : 2014/3/21
  Last Modified : 2014/3/21
  Description   : stack

  History       :
  1.Date        : 2014/3/21
    	Author      : kaga
 	Modification: Created file
******************************************************************************/

#include "NK_Export.h"

#define LM_STACK	"STACK"

#include <NkUtils/macro.h>
#include <NkUtils/assert.h>
#include <NkEmbedded/rw_lock.h>


static int stack_default_comp(NK_PVoid a, NK_PVoid b)
{
	return (a == b) ? 0 : -1;
}

static void stack_default_free(NK_PVoid data)
{
	if (data)
	{
		free(data);
	}
}
static void stack_default_free_none(NK_PVoid data)
{

}

static inline void stack_free_unused_data(NK_LIST_S *list, NK_PVoid data)
{
	if (data && list->f_destroy && list->f_destroy != stack_default_free && list->f_destroy != stack_default_free_none)
	{
		list->f_destroy(data);
	}
}

static NK_Int list_wrlock(NK_LIST_S *list)
{
	if (list && list->mutex)
	{
		NK_RWLock *mutex = (NK_RWLock *)list->mutex;
		return mutex->wrLock(mutex);
	}
	return 0;
}
static NK_Int list_rdlock(NK_LIST_S *list)
{
	if (list && list->mutex)
	{
		NK_RWLock *mutex = list->mutex;
		return mutex->rdLock(mutex);
	}
	return 0;
}
static void list_unlock(NK_LIST_S *list)
{
	if (list && list->mutex)
	{
		NK_RWLock *mutex = list->mutex;
		mutex->unlock(mutex);
	}
}


NK_LIST_S *NK_LIST_New(int item_size, NK_Boolean bThreadSafe, NK_COMP_FN comp, NK_DESTROY_FN freeFn)
{

	NK_LIST_S *thiz = NULL;

	if (item_size > 0 && freeFn != NULL) /* invalid args */
	{
		NK_Log()->error("invalid args");
		return NULL;
	}
	thiz = (NK_LIST_S *)malloc(sizeof(NK_LIST_S));
	if (thiz == NULL) {
		NK_Log()->error("calloc failed");
		return NULL;
	}
	thiz->top = NULL;
	thiz->size = 0;
	thiz->item_size = item_size;
	thiz->iter = NULL;
	if (comp == NULL)
	{
		comp = stack_default_comp;
	}
	if (freeFn == NULL)
	{
		if (item_size == 0)
		{
			freeFn = stack_default_free_none;
		}
		else
		{
			freeFn = stack_default_free;
		}
	}
	thiz->f_comp = comp;
	thiz->f_destroy = freeFn;
	if (bThreadSafe)
	{
		thiz->mutex = (void *)NK_RWLock_Create(NK_DEF_MEMALLOC());
	} else {
		thiz->mutex = NULL;
	}
	return thiz;
}

void NK_LIST_SetCompare(NK_LIST_S *thiz, NK_COMP_FN comp)
{
	if (thiz) {
		thiz->f_comp = comp;
	}
}

#ifdef __MACH__
NK_Boolean list_is_empty(NK_LIST_S *thiz)
#else
static inline NK_Boolean list_is_empty(NK_LIST_S *thiz)
#endif
{
	NK_Boolean flag;
	if (thiz == NULL) return NK_True;
	if(thiz->top == NULL && thiz->size == 0)
		flag = NK_True;
	else
		flag = NK_False;
	return flag;
}


NK_Boolean NK_LIST_IsEmpty(NK_LIST_S *thiz)
{
	NK_Boolean flag;
	if (list_rdlock(thiz) != 0){
		return NK_True;
	}
	flag = list_is_empty(thiz);
	list_unlock(thiz);
	return flag;
}

static inline int list_get_size(NK_LIST_S *thiz)
{
	return thiz->size;
}


int NK_LIST_GetSize(NK_LIST_S *thiz)
{
	int size;
	if (list_rdlock(thiz) != 0){
		return 0;
	}
	size =  list_get_size(thiz);
	list_unlock(thiz);
	return size;
}

NK_LIST_NODE_S* list_get_top(NK_LIST_S *thiz,NK_PVoid pitem)
{
	if(list_is_empty(thiz) != NK_True && pitem!=NULL)
	{
		memcpy(pitem, thiz->top->data, thiz->item_size);
	}
	return thiz->top;
}


static NK_LIST_NODE_S* GetTop(NK_LIST_S *thiz,NK_PVoid pitem)
{
	NK_LIST_NODE_S* node = NULL;
	if (list_rdlock(thiz) != 0){
		return NULL;
	}
	node = list_get_top(thiz, pitem);
	list_unlock(thiz);
	return node;
}

NK_Int NK_LIST_CopyData(NK_LIST_S *list,NK_PVoid item)
{
	if (GetTop(list, item))
	{
		return 0;
	}
	return -1;
}

/*
* sortType :
*/
#define NK_LIST_SORT_NONE	(0)
#define NK_LIST_SORT_INC	(1)
#define NK_LIST_SORT_DEC	(2)

NK_Void* LIST_Push(NK_LIST_S *thiz,NK_PVoid item, NK_Boolean bStack, NK_Int sortType, NK_Boolean bAllowTheSame)
{
	NK_LIST_NODE_S* pnode =NULL;

	pnode = (NK_LIST_NODE_S*)malloc(sizeof(NK_LIST_NODE_S));
	if (pnode == NULL) {
		NK_Log()->error("calloc failed");
		stack_free_unused_data(thiz, item);
		return NULL;
	}
	if ((sortType == NK_LIST_SORT_NONE) && (bAllowTheSame == NK_False))
	{
		/*  */
		/* 20180721 by zzd */
		NK_Void *pData = NK_LIST_Get(thiz, item);
		if (pData != NULL )
		{
			stack_free_unused_data(thiz, item);
			free(pnode);
			return NULL;
		}
	}
	if(thiz->item_size > 0 )
	{
		pnode->data = (NK_PVoid)malloc(thiz->item_size);
		if (pnode->data == NULL) {
			NK_Log()->error("calloc failed");
			free(pnode);
			return NULL;
		}
		memcpy(pnode->data, item, thiz->item_size);
	}
	else
	{
		pnode->data = item;
	}


	if (list_wrlock(thiz) != 0){
		thiz->f_destroy(pnode->data);
		free(pnode);
		return NULL;
	}

	if (sortType == NK_LIST_SORT_NONE)
	{
		if (bStack)
		{
			/*  */
			pnode->down = list_get_top(thiz,NULL);
			thiz->size++;
			thiz->top = pnode;
		}
		else
		{
			/*  */
			NK_LIST_NODE_S *p = thiz->top;
			int i = thiz->size;
			while(i > 1)
			{
				p = p->down;
				i--;
			}
			pnode->down = NULL;
			thiz->size++;
			if (p) p->down = pnode;
			if (thiz->top == NULL) thiz->top = pnode;
			if (!p && thiz->top != pnode)
			{
				NK_ERROR("Push node failed!");
				thiz->f_destroy(pnode->data);
				free(pnode);
				list_unlock(thiz);
				return NULL;
			}
		}
	}
	else
	{
		NK_LIST_NODE_S* p = NULL;
		NK_LIST_NODE_S* prev = NULL;
		int i ;
		// got insert position
		p = thiz->top;
		i = thiz->size;
		prev = thiz->top;
		while(i > 0)
		{
			if (thiz->f_comp(item, p->data) < 0)  // item < p
			{
				break;
			}
			else if (thiz->f_comp(item, p->data) == 0)  // item == p
			{
				if (bAllowTheSame == NK_False) {
					thiz->f_destroy(pnode->data);
					free(pnode);
					list_unlock(thiz);
					return p;
				} else {
					break;
				}
			}
			prev = p;
			p = p->down;
			i--;
		}
		//
		if (thiz->top == NULL || i == thiz->size) { // add to top
			pnode->down = thiz->top;
			thiz->top = pnode;
		} else{
			pnode->down = prev->down;
			prev->down = pnode;
		}
        thiz->size++;
	}

	list_unlock(thiz);

	return pnode->data;
}

NK_Int NK_LIST_Push(NK_LIST_S *list,NK_PVoid item)
{
	return (LIST_Push(list, item, NK_True, NK_LIST_SORT_NONE, NK_TRUE) != NULL) ? 0 : -1;
}

NK_Int NK_LIST_Add(NK_LIST_S *list,NK_PVoid item)
{
	return (LIST_Push(list, item, NK_False, NK_LIST_SORT_NONE, NK_TRUE) != NULL) ? 0 : -1;
}

NK_Int NK_LIST_AddEx(NK_LIST_S *list,NK_PVoid item)
{
	return (LIST_Push(list, item, NK_False, NK_LIST_SORT_NONE, NK_False) != NULL) ? 0 : -1;
}

NK_Int NK_LIST_AddByInc(NK_LIST_S *list,NK_PVoid item, NK_Boolean bAllowTheSame)
{
	return (LIST_Push(list, item, NK_False, NK_LIST_SORT_INC, bAllowTheSame) != NULL) ? 0 : -1;
}
NK_Int NK_LIST_AddByDec(NK_LIST_S *list,NK_PVoid item, NK_Boolean bAllowTheSame)
{
	return (LIST_Push(list, item, NK_False, NK_LIST_SORT_DEC, bAllowTheSame) != NULL) ? 0 : -1;
}

NK_PVoid NK_LIST_Pop(NK_LIST_S *thiz,NK_PVoid pitem)
{
	NK_LIST_NODE_S* p = NULL;
	NK_PVoid ret = NULL;

	if (thiz == NULL) return NULL;
	if (list_wrlock(thiz) != 0){
		printf("stack pop failed , because lock failed!\n");
		return NULL;
	}
	p = thiz->top;
	if(list_is_empty(thiz) != NK_True && p != NULL)
	{
		if(pitem != NULL && thiz->item_size > 0) {
			memcpy(pitem, p->data, thiz->item_size);
			ret = pitem;
		}
		else if (thiz->item_size == 0)
		{
			ret = p->data;
		}
		thiz->size--;
		if(thiz->iter == thiz->top)
		{
			thiz->iter = thiz->top->down;
		}
		thiz->top = thiz->top->down;
		thiz->f_destroy(p->data);
		free(p);
		//p = NULL;
	}
	//printf("pop a item, current size: %d\n", thiz->size);
	list_unlock(thiz);
	return ret;
}


void NK_LIST_Reset(NK_LIST_S *thiz)
{
	//printf("$$$ stack clear now $$$$$\n");
	while(NK_LIST_IsEmpty(thiz ) != NK_True)
	{
		NK_LIST_Pop(thiz,NULL);
	}
}



void NK_LIST_Free(NK_LIST_S *thiz)
{
	if (thiz != NULL) {
		NK_LIST_Reset(thiz);
		if (thiz->mutex)
		{
			NK_RWLock_Free((NK_RWLock **)&thiz->mutex);
		}
		free(thiz);
	}
}

NK_Void* NK_LIST_Iter(NK_LIST_S *thiz)
{
	if (thiz)
	{
		thiz->iter = thiz->top;
		return thiz->iter;
	}
	return NK_Nil;
}

NK_Void* NK_LIST_IterNext(NK_LIST_S *thiz, NK_Void *iter)
{
	NK_EXPECT_RETURN_VAL(NK_Nil != thiz, NK_Nil);

	if (thiz->iter)
	{
		thiz->iter = thiz->iter->down;
	}
	return thiz->iter;
}

NK_Void* NK_LIST_IterGetData(NK_Void *iter)
{
	NK_LIST_NODE_S* node = (NK_LIST_NODE_S *)iter;
	if (node)
	{
		return node->data;
	}
	return NK_Nil;
}


void NK_LIST_Foreach(NK_LIST_S *thiz,void (*visit)(NK_LIST_S *, void *))
{
	NK_LIST_NODE_S* p = NULL, *n = NULL;
	int i ;
	if (thiz == NULL) return;
	if (list_rdlock(thiz) != 0){
		return;
	}
	p = thiz->top;
	i = thiz->size;
	while(i--)
	{
		n = p->down;
		visit(thiz, p->data);
		p = n;
	}
	list_unlock(thiz);
}

NK_LIST_S *NK_LIST_Dup2(NK_LIST_S *thiz, NK_Boolean push_to_buttom)
{
	NK_LIST_S *stack;
	NK_LIST_NODE_S* p = NULL;
	int i ;
	if (thiz == NULL) return NULL;

	stack = NK_LIST_New(thiz->item_size, thiz->mutex ? NK_True : NK_False, thiz->f_comp, thiz->f_destroy);
	if (stack == NULL) return NULL;
	if (list_rdlock(thiz) != 0){
		NK_LIST_Free(stack);
		return NULL;
	}
	p = thiz->top;
	i = thiz->size;
	while(i--)
	{
		NK_LIST_Push(stack, p->data);
		p = p->down;
	}
	stack->f_comp = thiz->f_comp;
	list_unlock(thiz);

	return stack;
}

NK_LIST_S *NK_LIST_Dup(NK_LIST_S *thiz)
{
	return NK_LIST_Dup2(thiz, 0);
}


static NK_Int LIST_Find(NK_LIST_S *thiz, NK_PVoid pitem)
{
	NK_LIST_NODE_S* p = NULL;
	int i , repeat_count = 0;
	if (thiz == NULL) return 0;
	p = thiz->top;
	i = thiz->size;
	while(i--)
	{
		if (thiz->f_comp == stack_default_comp)
		{
			if ( 0 == memcmp(p->data, pitem,thiz->item_size)) {
				repeat_count++;
			}
		}
		else
		{
			if (thiz->f_comp(pitem, p->data) == 0) {
				repeat_count++;
			}
		}
		p = p->down;
	}
	return repeat_count;
}

NK_Int NK_LIST_Find(NK_LIST_S *thiz, NK_PVoid pitem)
{
	NK_LIST_NODE_S* p = NULL;
	int i , repeat_count = 0;
	if (thiz == NULL) return 0;
	if (list_rdlock(thiz) != 0){
		return 0;
	}
	repeat_count = LIST_Find(thiz, pitem);
	list_unlock(thiz);
	return repeat_count;
}


NK_PVoid NK_LIST_Get(NK_LIST_S *thiz, NK_PVoid pitem)
{
	NK_LIST_NODE_S* p = NULL;
	int i ;
	NK_Boolean found =NK_False;
	if (thiz == NULL) return NULL;
	if (list_rdlock(thiz) != 0){
		return NULL;
	}
	p = thiz->top;
	i = thiz->size;
	while(i--)
	{
		if (thiz->f_comp(pitem, p->data) == 0) {
			found = NK_True;
			break;
		}
		p = p->down;
	}
	list_unlock(thiz);
	if (found)
		return p->data;
	else
		return NULL;
}

static NK_Void* LIST_Delete(NK_LIST_S *thiz,NK_PVoid pitem, NK_Boolean bDeleteData, NK_Boolean bLock)
{
	NK_LIST_NODE_S* p = NULL;
	NK_LIST_NODE_S* prev = NULL;
	int i ;
	NK_Void *ret = NULL;

	if (thiz == NULL) return NULL;

	if(bLock)
	{
		if (list_wrlock(thiz) != 0){
			return NULL;
		}
	}

	p = thiz->top;
	i = thiz->size;
	while(i--)
	{
		if (thiz->f_comp(pitem, p->data) == 0) {
			if (p == thiz->iter)
			{
				thiz->iter = p->down;
			}
			ret = p->data;
			if (prev) {
				prev->down = p->down;
			} else {
				thiz->top = p->down;
			}
			thiz->size--;
			if (bDeleteData)
			{
				thiz->f_destroy(p->data);
				ret = (void *)1;
			}
			free(p);
			//p = NULL;
			break;
		}
		prev = p;
		p = p->down;
	}

	if(bLock)
	{
		list_unlock(thiz);
	}
	return ret;
}

int NK_LIST_Delete(NK_LIST_S *thiz,NK_PVoid pitem)
{
	return (LIST_Delete(thiz, pitem, NK_True, NK_True) ? 0 : -1);
}

int NK_LIST_DeleteNolock(NK_LIST_S *thiz,NK_PVoid pitem)
{
	return (LIST_Delete(thiz, pitem, NK_True, NK_False) ? 0 : -1);
}

NK_Void* NK_LIST_Detach(NK_LIST_S *thiz,NK_PVoid pitem)
{
	return LIST_Delete(thiz, pitem, NK_False, NK_True);
}
