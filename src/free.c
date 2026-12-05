#include "../headers/malloc.h"


void    ft_coalesce(Chunk *ptr_c)
{
    Chunk *bck;
    Chunk *fwd;

    bck = ptr_c;
    fwd = ptr_c;
    if (is_free((Chunk *)((char *)bck - bck->prev_size)) && bck->prev_size)
    {
        bck = (Chunk *)((char *)bck - bck->prev_size);
        bck->size = bck->size + unflag_size(ptr_c->size);
        unlink_chunk(ptr_c);
    }
    if (is_free((Chunk *)((char *)fwd + unflag_size(fwd->size))))
    {
        fwd = (Chunk *)((char *)fwd + unflag_size(fwd->size));
        bck->size = bck->size + unflag_size(fwd->size);
        unlink_chunk(fwd);
    }
}

void    free(void *ptr)
{
    Chunk *ptr_c = ((Chunk *)ptr) - 1;
    Heap  *ptr_h = NULL;

    if (!ptr)
        return;
    
    if (get_flags(ptr_c->size) == 0x4)
    {
        ptr_h = (Heap *)ptr_c - 1;
        munmap_heap(ptr_h, 3);
        return;
    }
    
    link_free_chunk(ptr_c); //TODO: ¿ Hace esta funcion lo mismo que fix_free_bin ?
    ptr_c->size = set_flags(0x2, ptr_c->size);
    ft_coalesce(ptr_c); 
}