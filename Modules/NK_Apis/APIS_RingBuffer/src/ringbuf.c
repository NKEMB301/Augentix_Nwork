

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "NK_Export.h"

#define ADVANCE_CURSOR(rb, c) \
        do { \
                ++(c); \
                if ((c) == (rb)->buf + (rb)->size) \
                        (c) = (rb)->buf; \
        } while (0)

#define BACKUP_CURSOR(rb, c) \
        do { \
                if ((c) == (rb)->buf) \
                        (c) += ((rb)->size - 1u); \
                else \
                        --(c); \
        } while (0)

struct nk_ringbuf
{
  size_t size;
  unsigned char *buf;
  unsigned char *start;
  unsigned char *end;
  int full;
};

struct nk_ringbuf *
nk_ringbuf_new (size_t bufsz)
{
  unsigned char *buf = malloc (bufsz);
  struct nk_ringbuf *newbuf;
  if (!buf)
    return NULL;
  newbuf = malloc (sizeof *newbuf);
  if (!newbuf)
    {
      free (buf);
      return NULL;
    }

  newbuf->size = bufsz;
  newbuf->buf = buf;
  newbuf->start = buf;
  newbuf->end = buf;
  newbuf->full = 0;

  return newbuf;
}

void
nk_ringbuf_delete (struct nk_ringbuf *rb)
{
  free (rb->buf);
  free (rb);
}

int
nk_ringbuf_is_empty (struct nk_ringbuf *rb)
{
  return rb->start == rb->end && !rb->full;
}

int
nk_ringbuf_put (struct nk_ringbuf *rb, unsigned char c)
{
  if (rb->full)
    return 1;
  *rb->end++ = c;
  if (rb->end == rb->buf + rb->size)
    rb->end = rb->buf;
  if (rb->start == rb->end)
    rb->full = 1;
  return 0;
}

int
nk_ringbuf_putback (struct nk_ringbuf *rb, unsigned char c)
{
  if (rb->full)
    return 1;
  BACKUP_CURSOR (rb, rb->start);
  *rb->start = c;
  return 0;
}

size_t
nk_ringbuf_space_avail (struct nk_ringbuf * rb)
{
  if (rb->full)
    return 0u;
  if (rb->end >= rb->start)
    return (((rb->buf + rb->size) - rb->end) + (rb->start - rb->buf));
  return rb->start - rb->end;
}

size_t
nk_ringbuf_data_avail (struct nk_ringbuf * rb)
{
  if (rb->full)
    return rb->size;
  if (rb->end >= rb->start)
  	return rb->end - rb->start;
  else
    return (((rb->buf + rb->size) - rb->start) + (rb->end- rb->buf));
}


int
nk_ringbuf_putmem (struct nk_ringbuf *rb, const char *mem, size_t memsz)
{
  if (rb->full)
    return 1;
  if (nk_ringbuf_space_avail (rb) < memsz)
    return 1;
  if (rb->end >= rb->start)
    {
      size_t snip = rb->buf + rb->size - rb->end;
      if (snip > memsz)
        snip = memsz;
      memcpy (rb->end, mem, snip);
      memsz -= snip;
      rb->end += snip;
      if (rb->end == rb->buf + rb->size)
        rb->end = rb->buf;
      if (memsz == 0)
        return 0;
      mem += snip;
    }
  memcpy (rb->end, mem, memsz);
  rb->end += memsz;
  if (rb->end == rb->start)
    rb->full = 1;
  return 0;
}

int
nk_ringbuf_get (struct nk_ringbuf *rb)
{
  int ret;
  if (nk_ringbuf_is_empty (rb))
    return EOF;
  rb->full = 0;
  ret = *rb->start;
  ADVANCE_CURSOR (rb, rb->start);
  if (rb->start == rb->buf + rb->size)
    rb->start = rb->buf;
  return ret;
}


int nk_ringbuf_getmem (struct nk_ringbuf *rb, unsigned char *mem, size_t memsz)
{
	int memavaisz, i;
	if (NULL == rb || mem == NULL) return -1;
	memavaisz = nk_ringbuf_data_avail(rb);
	if (memsz > memavaisz)
		return -1;
	for ( i = 0; i < memsz; i++) {
		int val = nk_ringbuf_get(rb);
		if (val == EOF) return -1;
		else mem[i] = val & 0xff;
	}
	return 0;
}

int nk_ringbuf_getalldata(struct nk_ringbuf *rb, unsigned char *mem, size_t maxSize)
{
    int i = 0, memavaisz = 0, iRealLength = 0;
    
    if (NULL == rb || mem == NULL){
        return -1;
    }
    
    memavaisz = nk_ringbuf_data_avail(rb);
    if (memavaisz <= 0){
        return -1;
    }
    
    if (memavaisz < maxSize){
        iRealLength = memavaisz;
    } else{
        iRealLength = maxSize;
    }
    
    for (i = 0; i < iRealLength; i++){
        int val = nk_ringbuf_get(rb);
        if (val == EOF){
            return -1;
        } else{
            mem[i] = val & 0xff;
        }
    }
    
    return iRealLength;
}

void
nk_ringbuf_clear (struct nk_ringbuf *rb)
{
  rb->start = rb->end;
  rb->full = 0;
}

/* buffer iterator. */
struct nk_ringbuf_reader
{
  struct nk_ringbuf *rb;
  unsigned char *cursor;
};

struct nk_ringbuf_reader *
nk_ringbuf_reader_new (struct nk_ringbuf *rb)
{
  struct nk_ringbuf_reader *reader = malloc (sizeof *reader);
  if (!reader)
    return NULL;
  reader->rb = rb;
  nk_ringbuf_reader_reset (reader);
  return reader;
}

void
nk_ringbuf_reader_delete (struct nk_ringbuf_reader *reader)
{
  free (reader);
}

void
nk_ringbuf_reader_reset (struct nk_ringbuf_reader *reader)
{
  if (nk_ringbuf_is_empty (reader->rb))
    reader->cursor = NULL;
  else
    reader->cursor = reader->rb->start;
}

void
nk_ringbuf_reader_to_end (struct nk_ringbuf_reader *reader)
{
  reader->cursor = NULL;
}

int
nk_ringbuf_reader_at_end (struct nk_ringbuf_reader *reader)
{
  return reader->cursor == NULL;
}

int
nk_ringbuf_reader_get (struct nk_ringbuf_reader *reader)
{
  int ret;
  if (reader->cursor == NULL)
    return EOF;
  ret = *reader->cursor;
  ADVANCE_CURSOR (reader->rb, reader->cursor);
  if (reader->cursor == reader->rb->end)
    reader->cursor = NULL;
  return ret;
}

void
nk_ringbuf_reader_consume (struct nk_ringbuf_reader *reader)
{
  if (reader->cursor == NULL)
    {
      reader->rb->start = reader->rb->end;
      reader->rb->full = 0;
    }
  else if (reader->cursor != reader->rb->start)
    {
      reader->rb->start = reader->cursor;
      reader->rb->full = 0;
    }
}
