#include "NK_Export.h"
#include <stdint.h> 
static NK_Int stdio_seek(lpNK_STREAM_RW context, NK_Int offset, NK_Int whence)
{
	NK_Int seek_where = SEEK_SET;
	if(!context)
	{
		NK_ERROR("context is null");
		return -1;
	}

	switch(whence)
	{
		case NK_STREAM_RW_SEEK_SET:
			seek_where = SEEK_SET;
			break;
		case NK_STREAM_RW_SEEK_CUR:
			seek_where = SEEK_CUR;
			break;
		case NK_STREAM_RW_SEEK_END:
			seek_where = SEEK_END;
			break;
		default:
			NK_ERROR("Unknown value for whence!");
			return(-1);
	}

	if(fseek(context->hidden.stdio.fp, offset, seek_where) == 0 )
	{
		return(ftell(context->hidden.stdio.fp));
	}
	else
	{
		NK_ERROR("fseek error!");
		return(-1);
	}
}

static NK_Int stdio_size(lpNK_STREAM_RW context)
{
	NK_Int offset = 0;
	NK_Int size = 0;
	if(!context)
	{
		NK_ERROR("context is null");
		return -1;
	}

	offset = ftell(context->hidden.stdio.fp);

	if(fseek(context->hidden.stdio.fp, offset, SEEK_END) == 0 )
	{
		size = ftell(context->hidden.stdio.fp);
	}
	else
	{
		NK_ERROR("get size fseek end error!");
		return -1;
	}

	if(fseek(context->hidden.stdio.fp, offset, SEEK_SET) != 0)
	{
		NK_ERROR("get size fseek reset error!");
		return -2;
	}
	return size;
}

static NK_Int stdio_read(lpNK_STREAM_RW context, NK_Void *ptr, NK_Int size, NK_Int maxnum)
{
	size_t nread;
	if(!context)
	{
		NK_ERROR("context is null");
		return -1;
	}

	nread = fread(ptr, size, maxnum, context->hidden.stdio.fp);
	if(nread == 0 && ferror(context->hidden.stdio.fp))
	{
		NK_ERROR("fread error!");
	}
	return(nread);
}

static NK_Int stdio_write(lpNK_STREAM_RW context, const NK_Void *ptr, NK_Int size, NK_Int num)
{
	size_t nwrote;
	if(!context)
	{
		NK_ERROR("context is null!");
		return -1;
	}

	nwrote = fwrite(ptr, size, num, context->hidden.stdio.fp);
	if(nwrote == 0 && ferror(context->hidden.stdio.fp))
	{
		NK_ERROR("fwrite error!");
	}
	return(nwrote);
}

static NK_Int stdio_close(lpNK_STREAM_RW context)
{
	if(context)
	{
		if ( context->hidden.stdio.autoclose ) {
			/* WARNING:  Check the return value here! */
			fclose(context->hidden.stdio.fp);
			context->hidden.stdio.fp = NULL;
		}
	}
	return(0);
}

/*
NK_UInt32 stdio_get_handle (lpNK_STREAM_RW context)
{
	if(context)
	{
		return (NK_UInt32) context->hidden.stdio.fp;
	}
	return(0);
}
*/
NK_UInt32 stdio_get_handle(lpNK_STREAM_RW context)
{
    if (context) {
        return (NK_UInt32)(uintptr_t) context->hidden.stdio.fp;
    }
    return 0;
}

static NK_Int mem_seek(lpNK_STREAM_RW context, NK_Int offset, NK_Int whence)
{
	NK_Char *newpos = NK_Nil;
	if(!context)
	{
		NK_ERROR("context is null!");
		return -1;
	}

	switch(whence)
	{
		case NK_STREAM_RW_SEEK_SET:
			newpos = context->hidden.mem.base+offset;
			break;
		case NK_STREAM_RW_SEEK_CUR:
			newpos = context->hidden.mem.here+offset;
			break;
		case NK_STREAM_RW_SEEK_END:
			newpos = context->hidden.mem.stop+offset;
			break;
		default:
			NK_ERROR("Unknown value for whence!");
			return(-1);
	}
	if(newpos < context->hidden.mem.base)
	{
		newpos = context->hidden.mem.base;
	}
	if(newpos > context->hidden.mem.stop)
	{
		newpos = context->hidden.mem.stop;
	}
	context->hidden.mem.here = newpos;
	return(context->hidden.mem.here-context->hidden.mem.base);
}

static NK_Int mem_size(lpNK_STREAM_RW context)
{
	if(!context)
	{
		NK_ERROR("context is null!");
		return -1;
	}
	return context->hidden.mem.here - context->hidden.mem.base;
}

static NK_Int mem_read(lpNK_STREAM_RW context, NK_Void *ptr, NK_Int size, NK_Int maxnum)
{
	size_t total_bytes = 0;
	size_t mem_available = 0;
	if(!context)
	{
		NK_ERROR("context is null!");
		return -1;
	}

	total_bytes = (maxnum * size);
	if ( (maxnum <= 0) || (size <= 0) || ((total_bytes / maxnum) != (size_t) size) ) {
		return 0;
	}

	mem_available = (context->hidden.mem.stop - context->hidden.mem.here);
	if (total_bytes > mem_available) {
		total_bytes = mem_available;
	}

	memcpy(ptr, context->hidden.mem.here, total_bytes);
	context->hidden.mem.here += total_bytes;

	return (total_bytes / size);
}

static NK_Int mem_write(lpNK_STREAM_RW context, const NK_Void *ptr, NK_Int size, NK_Int num)
{
	if(!context)
	{
		NK_ERROR("context is null!");
		return -1;
	}

	if((context->hidden.mem.here + (num*size)) > context->hidden.mem.stop)
	{
		num = (context->hidden.mem.stop-context->hidden.mem.here)/size;
	}
	memcpy(context->hidden.mem.here, ptr, num*size);
	context->hidden.mem.here += num*size;
	return(num);
}

static NK_Int mem_close(lpNK_STREAM_RW context)
{
	if(!context)
	{
		NK_ERROR("context is null!");
		return -1;
	}

	if(context->hidden.mem.autofree)
	{
		NK_STREAM_RW_FREE(context->hidden.mem.base);
		context->hidden.mem.base = NK_Nil;
	}
	return(0);
}
/*
NK_UInt32 mem_get_handle (lpNK_STREAM_RW context)
{
	if(context)
	{
		return (NK_UInt32) context->hidden.mem.base;
	}
	return(0);
}
*/

uintptr_t mem_get_handle (lpNK_STREAM_RW context)
{
    if (context) {
        return (uintptr_t) context->hidden.mem.base;
    }
    return 0;
}

/*NK_Int NK_STREAM_RWFromFile(lpNK_STREAM_RW rwops, const NK_Char *file, const NK_Char *mode)
{
	FILE *fp = NK_Nil;

	if(!file || !*file || !mode || !*mode)
	{
		NK_ERROR("NK_STREAM_RWFromFile args error!");
		return -1;
	}

	fp = fopen(file, mode);

	if(fp == NK_Nil)
	{
		NK_ERROR("fopen error\n");
		return -1;
	}
	return NK_STREAM_RWFromFP(rwops, fp, 1);
}
*/

NK_Int NK_STREAM_RWFromFile(lpNK_STREAM_RW rwops, const NK_Char *file, const NK_Char *mode)
{
    FILE *fp = NK_Nil;

    if (!file || !*file || !mode || !*mode) {
        NK_ERROR("NK_STREAM_RWFromFile args error!");
        return -1;
    }

    fp = fopen(file, mode);
    if (fp == NK_Nil) {
        NK_ERROR("fopen error\n");
        return -1;
    }

    NK_Int result = NK_STREAM_RWFromFP(rwops, fp, 1);
    if (result < 0) {
        fclose(fp);  // Close the file to avoid resource leak on failure
        return -1;
    }

    return result;
}


NK_Int NK_STREAM_RWFromFP(lpNK_STREAM_RW rwops, FILE *fp, NK_Int autoclose)
{
	if( rwops != NK_Nil)
	{
		rwops->seek = stdio_seek;
		rwops->size = stdio_size;
		rwops->read = stdio_read;
		rwops->write = stdio_write;
		rwops->close = stdio_close;
		rwops->get_handle = stdio_get_handle;
		rwops->hidden.stdio.fp = fp;
		rwops->hidden.stdio.autoclose = autoclose;
		return 0;
	}
	return -1;
}

NK_Int NK_STREAM_RWFromMem(lpNK_STREAM_RW rwops, NK_Void *mem, NK_Int size, NK_Int autofree)
{
	if(rwops != NK_Nil)
	{
		rwops->seek = mem_seek;
		rwops->size = mem_size;
		rwops->read = mem_read;
		rwops->write = mem_write;
		rwops->close = mem_close;
		rwops->get_handle = mem_get_handle;
		rwops->hidden.mem.base = (char *)mem;
		rwops->hidden.mem.here = rwops->hidden.mem.base;
		rwops->hidden.mem.stop = rwops->hidden.mem.base+size;
		rwops->hidden.mem.autofree = autofree;
		return 0;
	}
	return -1;
}


