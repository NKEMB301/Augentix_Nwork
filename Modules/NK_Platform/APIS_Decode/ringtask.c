
#include "NK_Export.h"

#define ringtask_next(n) ((n + 1) % rt->num)
#define ringtask_last(n) ((n + rt->num - 1) % rt->num)


int nk_ringtask_init(struct nk_ringtask *rt, size_t tasksz, int num, void *mem)
{
	if (!rt || !mem)
	{
		return -1;
	}

	memset(mem, 0, tasksz * num);
	memset(rt, 0, sizeof(struct nk_ringtask));

	rt->size = tasksz;
	rt->task = mem;
	rt->num = num;

	return 0;
}

void nk_ringtask_delete(struct nk_ringtask *rt)
{
	memset(rt, 0, sizeof(struct nk_ringtask));
}

int nk_ringtask_full(struct nk_ringtask *rt)
{
	return rt->full; //ringtask_next(rt->tail) == rt->cur;
}
int nk_ringtask_empty(struct nk_ringtask *rt)
{
	return (rt->tail == rt->cur) && !rt->full;
}
int nk_ringtask_count(struct nk_ringtask *rt)
{
	return rt->full ? rt->num : (rt->cur - rt->tail + rt->num) % rt->num;
}

void *nk_ringtask_curtask(struct nk_ringtask *rt)
{
	return rt->task + rt->cur * rt->size;
}
void *nk_ringtask_tailtask(struct nk_ringtask *rt)
{
	return rt->task + ringtask_next(rt->tail) * rt->size;
}
void *nk_ringtask_gettask(struct nk_ringtask *rt, int seq)
{
	return rt->task + seq * rt->size;
}

int nk_ringtask_addtask(struct nk_ringtask *rt)
{
	if (nk_ringtask_full(rt))
	{
		return -1;
	}
	rt->cur = ringtask_next(rt->cur);
	if (rt->cur == rt->tail)
	{
		rt->full = 1;
	}
	return rt->cur;
}
int nk_ringtask_freetail(struct nk_ringtask *rt)
{
	if (nk_ringtask_empty(rt))
	{
		return -1;
	}
	rt->full = 0;
	return rt->tail = ringtask_next(rt->tail);
}
int nk_ringtask_freecur(struct nk_ringtask *rt)
{
	if (nk_ringtask_empty(rt))
	{
		return -1;
	}
	rt->full = 0;
	return rt->cur = ringtask_last(rt->cur);
}
