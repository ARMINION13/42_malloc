#include "../includes/malloc.h"
#include <string.h>

// Funcion grande que:
////// Combina logicas del free y del malloc pero adaptadas
////// Usa free & malloc en caso de adaptarse adecuadamente

void *realloc(void *chunk, size_t resize)
{
    Chunk   *ptr_c;
    Chunk   *fwd;
    void    *copy;
    size_t  size_used;
    size_t  raw_size;
    size_t  min_split_size;

    if (!chunk)
        return malloc(resize);
    if (resize == 0)
    {
        free(chunk);
        return NULL;
    }

    copy = NULL;
    ptr_c = ((Chunk *)chunk) - 1;
    raw_size = unflag_size(ptr_c->size);
    min_split_size = 0;
    size_used = (raw_size - CHUNK_HEADER_SIZE);
    resize = parse_chunk_size(resize);
    fwd = (Chunk *)((char *)ptr_c + raw_size);

    if (resize == raw_size)
        return chunk;

    if (resize <= TINY_CHUNK)
        min_split_size = MIN_CHUNK_SIZE;
    else if (resize <= SMALL_CHUNK)
        min_split_size = TINY_CHUNK;

    if (min_split_size && raw_size <= SMALL_CHUNK)
    {
        if (ptr_c->fwd && is_free(fwd) && resize > raw_size)
        {
            if (resize <= (size_used + unflag_size(fwd->size)))
            {
                if ((resize - raw_size) < MIN_CHUNK_SIZE)
                    resize = MIN_CHUNK_SIZE;
                else
                    resize = (resize - raw_size);
                fwd = ft_split(fwd, resize, min_split_size);
                ptr_c->size = raw_size + unflag_size(fwd->size);
                return chunk;
            }
        }
        else if (resize < raw_size && (raw_size - resize) >= min_split_size)
        {
            fwd = (Chunk *)((char *)ptr_c + unflag_size(ptr_c->size));
            if (ptr_c->fwd)
                fwd->prev_size = unflag_size(ptr_c->size - resize);
            fwd = (Chunk *)((char *)ptr_c + resize);
            fwd->prev_size = resize;
            fwd->size = (ptr_c->size - resize);
            fwd->fwd = ptr_c->fwd;
            fwd->bck = ptr_c;
            ptr_c->size = resize;
            free(fwd + 1);
            return chunk;
        }
    }
    copy = malloc(resize - CHUNK_HEADER_SIZE);
    if (resize > raw_size)
        ft_memcpy(copy, chunk, raw_size - CHUNK_HEADER_SIZE);
    else
        ft_memcpy(copy, chunk, resize - CHUNK_HEADER_SIZE);
    free(chunk);
    chunk = copy;

    return chunk;
}
