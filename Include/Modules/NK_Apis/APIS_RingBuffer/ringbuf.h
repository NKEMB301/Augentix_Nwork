
#ifndef NK_RINGBUF_H
#define NK_RINGBUF_H

#ifdef __cplusplus
extern "C" {
#endif

struct nk_ringbuf;

struct nk_ringbuf *nk_ringbuf_new (size_t);
void nk_ringbuf_delete (struct nk_ringbuf *);
int nk_ringbuf_is_empty (struct nk_ringbuf *rb);
size_t nk_ringbuf_space_avail (struct nk_ringbuf *rb);
size_t nk_ringbuf_data_avail (struct nk_ringbuf * rb);
int nk_ringbuf_putmem (struct nk_ringbuf *rb, const char *mem, size_t memsz);
int nk_ringbuf_put (struct nk_ringbuf *, unsigned char);
int nk_ringbuf_putback (struct nk_ringbuf *, unsigned char);
int nk_ringbuf_get (struct nk_ringbuf *);
int nk_ringbuf_getmem (struct nk_ringbuf *, unsigned char *mem, size_t memsz);
void nk_ringbuf_clear (struct nk_ringbuf *);

/**
 * @brief buf
 * @param[in] nk_ringbuf *rb buf
 * @param[in/out] unsigned char *mem 
 * @param[in] size_t maxSize 
 * @return int,  -1
 **/
int nk_ringbuf_getalldata(struct nk_ringbuf *rb, unsigned char *mem, size_t maxSize);

/* buffer iterator. */
struct nk_ringbuf_reader;

struct nk_ringbuf_reader *nk_ringbuf_reader_new (struct nk_ringbuf *);
void nk_ringbuf_reader_delete (struct nk_ringbuf_reader *);
void nk_ringbuf_reader_reset (struct nk_ringbuf_reader *);
void nk_ringbuf_reader_to_end (struct nk_ringbuf_reader *);
int nk_ringbuf_reader_at_end (struct nk_ringbuf_reader *);
int nk_ringbuf_reader_get (struct nk_ringbuf_reader *);
void nk_ringbuf_reader_consume (struct nk_ringbuf_reader *);

#ifdef __cplusplus
}
#endif

#endif
