#include "../headers/malloc.h"


// Funciones de la libft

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

void    ft_putnbr_fd(int n, int fd)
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

// Funciones Auxiliares de mi malloc

////// Funciones de flags del Size

bool is_free(Chunk *chunk)
{
    size_t flags;
    //Cuidado con esta funcion que devuelve lo mismo cuando no es free que cuando es NULL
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

////// Funcion para evitar que el puntero free_bin no sea free

void fix_free_bin(Heap *ptr_h)
{
    Chunk *ptr_c;

    ptr_c = ptr_h->free_bin;
    while (!is_free(ptr_c) && ptr_c)
        ptr_c = ptr_c->fwd;
    ptr_h->free_bin = ptr_c;

}

////// Funciones para añadir y eliminar nodos

void  link_heap(Heap *new, Heap **list)
{
    Heap *ptr_h;

    ptr_h = *list;
    if (!new)
        return;
    if (!*list)
    {
        *list = new;
        return;
    }
    while (ptr_h->fwd != NULL)
        ptr_h = ptr_h->fwd;
    ptr_h->fwd = new;
    new->bck = ptr_h;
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
    if (ptr_c->prev_size == 0 && !is_free(ptr_c))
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

////// Funciones para arreglar los Sizes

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
    if (offset <= 0)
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

////// Funcion para crear nodos (CHUNKS)

Heap *create_heap(size_t size)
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