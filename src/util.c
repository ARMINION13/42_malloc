#include "../headers/malloc.h"


size_t	ft_strlen(const char *str)
{
	size_t	a;

	a = 0;
	while (str[a])
		a++;
	return (a);
}

void    ft_putaddr_fd(void *ptr, int fd)
{
    char        *base = "0123456789ABCDEF";
    size_t      addr = (size_t)ptr;
    char        str[2 + sizeof(size_t) * 2];
    int         i;

    str[0] = '0';
    str[1] = 'x';
    i = 2 + (int)(sizeof(size_t) * 2);
    while (--i >= 2)
    {
        str[i] = base[addr & 0xFU];
        addr >>= 4;
    }
    write(fd, str, 2 + sizeof(size_t) * 2);
}

void    ft_putnbr_fd(size_t n, int fd)
{
	long int	nbr;
	char		a;

	nbr = n;
	if (nbr < 0)
	{
		nbr = nbr * -1;
		write(fd, "-", 1);
	}
	if (nbr >= 10)
	{
		ft_putnbr_fd(nbr / 10, fd);
		a = (nbr % 10) + '0';
		write(fd, &a, 1);
	}
	else
	{
		a = (nbr % 10) + '0';
		write(fd, &a, 1);
	}
}

void	*ft_memcpy(void *b, const void *c, size_t len)
{
	char		*ptr;
	const char	*ptr2;

	ptr2 = c;
	ptr = b;
	if (b == 0 && c == 0)
		return (0);
	while (len != 0)
	{
		*(ptr++) = *(ptr2++);
		len--;
	}
	return (b);
}

bool is_free(Chunk *chunk)
{
    size_t flags;
    //TODO : Cuidado con esta funcion que devuelve lo mismo cuando no es free que cuando es NULL
    if (!chunk)
        return false;
    
    flags = get_flags(chunk->size);
    if (flags != 2 && flags != 3 && flags != 6 && flags != 7)
        return false;
    return true;
}

size_t unflag_size(size_t size)
{
    return size & ~0x7; // Tamaño sin flags
}

size_t set_flags(size_t hex, size_t size)
{
    size = size & ~0x7;
    size = size | hex;

    return size; 
}

size_t get_flags(size_t size)
{
    return size - (size & ~0x7); // Tamaño con flags
}

void fix_free_bin(Heap *ptr_h)
{
    Chunk *aux;
    size_t flags;

    aux = ptr_h->free_bin;
    flags = get_flags(aux->size);
    while (!is_free(aux) && aux)
        aux = aux->fwd;
    ptr_h->free_bin = aux;
}

void  link_heap(Heap *new, Heap **list)
{
    Heap *it;

    it = *list;
    if (!new)
        return;
    if (!*list)
    {
        *list = new;
        return;
    }
    while (it->fwd != NULL)
        it = it->fwd;
    it->fwd = new;
    new->bck = it;
}

void  link_free_chunk(Chunk *new)
{
    Chunk *ptr_c;
    Heap  *ptr_h;
    size_t real_size;

    ptr_c = new;
    ptr_h = NULL;
    while (ptr_c->prev_size > 0 && !is_free(ptr_c))
        ptr_c = (Chunk *)((char *)ptr_c - ptr_c->prev_size);
    if (ptr_c->prev_size == 0)
    {
        ptr_h = (Heap *)(ptr_c - 1);
        ptr_c = ptr_h->free_bin;
        ptr_h->free_bin = new;
        if (ptr_c)
            ptr_c->bck = new;
        new->bck = NULL;
        new->fwd = ptr_c;
        return ;
    }
    else
    {
        new->bck = ptr_c;
        if (ptr_c->fwd)
            ptr_c->fwd->bck = new;
        new->fwd = ptr_c->fwd;
        ptr_c->fwd = new;
    }
}

void unlink_chunk(Chunk *old)
{
    Chunk *bck;
    Chunk *fwd;

    if (!old)
        return;
    bck = old->bck;
    fwd = old->fwd;
    if (bck)
        bck->fwd = fwd;
    if (fwd)
        fwd->bck = bck;    
}

void unlink_heap(Heap *old)
{
    Heap *bck;
    Heap *fwd;

    if (!old)
        return;
    bck = old->bck;
    fwd = old->fwd;
    if(bck)
        bck->fwd = fwd;
    if(fwd)
        fwd->bck = bck;
}

size_t parse_chunk_size(size_t size)
{
    size_t aux;

    aux = size / 16;
    if (size % 16)
        aux = (aux + 1);
    aux = (aux * 16) + CHUNK_HEADER_SIZE;

    return (aux);
}

size_t parse_heap_size(size_t size)
{
    size_t aux = 0;
    size_t offset = 0;

    offset = sysconf(_SC_PAGESIZE); // tamaño de la pagina de mi sistema operativo
    if (offset < 0)
        return -1;
    if (size <= TINY_CHUNK)
        return (offset * TINY_HEAP);
    else if (size <= SMALL_CHUNK)
        return (offset * SMALL_HEAP);

    aux = size / offset;
    if (size % offset)
        aux = (aux + 1);
    aux = (aux * offset);

    return (aux);
}