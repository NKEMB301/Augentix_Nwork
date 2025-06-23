
#ifndef NK_RINGTASK_H
#define NK_RINGTASK_H

#ifdef __cplusplus
extern "C" {
#endif

struct nk_ringtask
{
	int cur;
	int tail;
	int num;
	int size;
	int full;
	void *task;
};

int nk_ringtask_init(struct nk_ringtask *rt, size_t tasksz, int num, void *mem);
void nk_ringtask_delete(struct nk_ringtask *rt);

int nk_ringtask_full(struct nk_ringtask *rt);
int nk_ringtask_empty(struct nk_ringtask *rt);
int nk_ringtask_count(struct nk_ringtask *rt);

int nk_ringtask_addtask(struct nk_ringtask *rt);
int nk_ringtask_freetail(struct nk_ringtask *rt);
int nk_ringtask_freecur(struct nk_ringtask *rt);

void *nk_ringtask_curtask(struct nk_ringtask *rt);
void *nk_ringtask_tailtask(struct nk_ringtask *rt);
void *nk_ringtask_gettask(struct nk_ringtask *rt, int seq);

#ifdef __cplusplus
}
#endif

#endif
