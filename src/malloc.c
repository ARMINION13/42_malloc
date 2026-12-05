#include "../headers/malloc.h"

static Arena ARENA = {
    .TINY = NULL,
    .SMALL = NULL,
    .LARGE = NULL
};

void    munmap_heap(Heap *heap, size_t type)
{
    Heap    **ptr_h = NULL;

    if (type == 1)
        ptr_h = &ARENA.TINY;
    else if (type == 2)
        ptr_h = &ARENA.SMALL;
    else
        ptr_h = &ARENA.LARGE;

    if (heap == *ptr_h)
    {
        heap->bck = NULL;
        *ptr_h = heap->fwd;
    }
    else
        unlink_heap(heap);
    munmap(heap, heap->size);
}

size_t  show_zone(Heap *ptr_h, char *type)
{
    Chunk   *ptr_c;
    Chunk   *next;
    Chunk   *end;
    size_t  total = 0;

    while (ptr_h)
    {
        ptr_c = (Chunk *)(ptr_h + 1);
        end = (Chunk *)((char *)ptr_h + ptr_h->size);
        write(1, type, ft_strlen(type));
        write(1, " : ", 3);
        ft_putaddr_fd((void *)ptr_h, 1);
        write(1, "\n", 1);
        while (ptr_c != end)
        {
            next = (Chunk *)((char *)ptr_c + unflag_size(ptr_c->size));
            if (!is_free(ptr_c))
            {
                total += unflag_size(ptr_c->size);
                ft_putaddr_fd((void *)ptr_c, 1);
                write(1, " - ", 3);
                ft_putaddr_fd((void *)next, 1);
                write(1, " : ", 3);
                ft_putnbr_fd(unflag_size(ptr_c->size), 1);
                write(1, " bytes\n", 8);
            }
            ptr_c = next;
        }
        ptr_h = ptr_h->fwd;
    }
    return total;
}

void show_alloc_mem()
{
    size_t  total = 0;

    total += show_zone(ARENA.TINY, "TINY");
    total += show_zone(ARENA.SMALL, "SMALL");
    total += show_zone(ARENA.LARGE, "LARGE");

    write(1, "Total : ", 8);
    ft_putnbr_fd(total, 1);
    write(1, " bytes\n", 8);
}

Heap *create_zone(size_t size)
{
    Heap *ptr_h = NULL;
    Chunk *ptr_c = NULL;

    size = parse_heap_size(size);
    if (size == 0)
        return NULL;

    ptr_h = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (ptr_h == MAP_FAILED)
        return NULL;

    // Inicializacion del header del heap o zona
    ptr_h->size = size;
    ptr_h->free_bin = (Chunk *)(ptr_h + 1);
    ptr_h->fwd = NULL;
    ptr_h->bck = NULL;
    // Inicializacion del header del chunk
    ptr_c = (Chunk *)(ptr_h + 1);
    ptr_c->prev_size = 0;
    ptr_c->size = set_flags(0x6, (ptr_h->size - HEAP_HEADER_SIZE));
    ptr_c->fwd = NULL;
    ptr_c->bck = NULL;
    
    return ptr_h;
}

Chunk *ft_split(Chunk *ptr_c, size_t size, size_t min_split_size)
{
    Chunk *unused = NULL;
    
    if ((unflag_size(ptr_c->size) - size) > min_split_size)
    {
        unused = (Chunk *)((char *)ptr_c + size);
        unused->prev_size = size;
        unused->size = set_flags(0x2, ptr_c->size - size);
        unused->fwd = ptr_c->fwd;
        unused->bck = ptr_c->bck;
        if (unused->fwd)
            unused->fwd->bck = unused;
        if (unused->bck)
            unused->bck->fwd = unused;
        ptr_c->fwd = unused;
        ptr_c->size = size;
    }
    else
    {
        unlink_chunk(ptr_c);
        ptr_c->size = unflag_size(ptr_c->size);
    }

    return ptr_c;
}

Chunk *find_free_chunk(size_t size)
{
    Heap    *ptr_h = NULL;
    Chunk   *ptr_c = NULL;
    size_t  min_split_size;

    if (size <= TINY_CHUNK)
    {
        min_split_size = MIN_CHUNK_SIZE;
        ptr_h = ARENA.TINY;
    }
    else if (size <= SMALL_CHUNK)
    {
        min_split_size = TINY_CHUNK;
        ptr_h = ARENA.SMALL;
    }

    while (ptr_h)
    {
        ptr_c = ptr_h->free_bin;
        while (ptr_c && size > unflag_size(ptr_c->size))
            ptr_c = ptr_c->fwd;
        if (ptr_c)
            break;
        ptr_h = ptr_h->fwd;
    }

    if (!ptr_h)
    {
        if (size <= TINY_CHUNK)
        {
            ptr_h = create_zone(TINY_HEAP);
            link_heap(ptr_h, &(ARENA.TINY));
        }
        else if (size <= SMALL_CHUNK)
        {
            ptr_h = create_zone(SMALL_HEAP);
            link_heap(ptr_h, &(ARENA.SMALL));
        }
        if (!ptr_h)
            return NULL;
        ptr_c = ptr_h->free_bin;
    }
    ptr_c = ft_split(ptr_c, size, min_split_size);
    fix_free_bin(ptr_h);

    return ptr_c;
}

void *malloc(size_t size)
{
    Chunk *ptr_c = NULL;
    Heap *ptr_h = NULL;

    if (!size)
        return NULL;
    size = parse_chunk_size(size);
    if (size <= TINY_CHUNK && ARENA.TINY == NULL)
        link_heap(create_zone(size), &(ARENA.TINY));
    else if (size <= SMALL_CHUNK && ARENA.SMALL == NULL)
        link_heap(create_zone(size), &(ARENA.SMALL));
    else if (size > SMALL_CHUNK)
    {
        ptr_h = create_zone(size);
        if (!ptr_h)
            return NULL;        
        link_heap(ptr_h, &(ARENA.LARGE));
        ptr_c = ptr_h->free_bin;
        ptr_c->size = set_flags(0x4, ptr_c->size);
        fix_free_bin(ptr_h);
        return (void *)(ptr_c + 1);
    }
    ptr_c = find_free_chunk(size);

    return (void *)(ptr_c + 1);
}