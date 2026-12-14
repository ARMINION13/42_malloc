#include "../includes/malloc.h"

// Fases de free:
////// Funcion que fusiona CHUNKS libres

void    ft_coalesce(Chunk *ptr_c)
{
    Chunk *bck;
    Chunk *fwd;

    bck = (Chunk *)((char *)ptr_c - ptr_c->prev_size);
    fwd = (Chunk *)((char *)ptr_c + unflag_size(ptr_c->size));

    if (ptr_c->prev_size > 0 && is_free(bck))
    {
        bck->size = bck->size + unflag_size(ptr_c->size);
        if (ptr_c->fwd)
            fwd->prev_size = unflag_size(bck->size);
        unlink_chunk(ptr_c);
        ptr_c->size = unflag_size(ptr_c->size);
        bck->fwd = ptr_c->fwd;
    }
    if (ptr_c->fwd && is_free(fwd))
        ft_coalesce(fwd);
}

////// Funcion principal que:
////////// Maneja los escenarios de "user's misuse"
////////// Desmapea memoria en caso de ser un LARGE CHUNK

void    free(void *ptr)
{
    Chunk *ptr_c = NULL;
    Heap  *ptr_h = NULL;

    if (!ptr)
        return;

    ptr_c = ((Chunk *)ptr) - 1;
    if (get_flags(ptr_c->size) == 0x4)
    {
        ptr_h = (Heap *)ptr_c - 1;
        munmap_heap(ptr_h, 3);
        return;
    }

    link_free_chunk(ptr_c);
    ptr_c->size = set_flags(0x2, ptr_c->size);
    ft_coalesce(ptr_c);
}