// #include <stdio.h>
// #include <stdlib.h>
// #include <string.h>
#include "./headers/malloc.h"

// void prueba_char(char *prueba)
// {
//     prueba[0] = '4';
// }

// int main ()
// {
//     char *prueba = NULL;
    
//     prueba = malloc(sizeof(char) * 2);
//     prueba[0] = '0';
//     prueba[1] = 0;
//     prueba_char(prueba);
//     prueba = realloc(prueba, sizeof(char) * 200);
//     prueba = strcpy(prueba, "el meconio");
//     show_alloc_mem();
//     free(prueba);

//     return 0;
// }

// #include <stdint.h>
// #include <stdlib.h>
// #include <string.h>
// #include <unistd.h>

// void	show_alloc_mem(void);

// static void	put_str(const char *s)
// {
// 	if (s)
// 		(void)write(1, s, strlen(s));
// }

// static int	is_aligned_16(const void *ptr)
// {
// 	return (((uintptr_t)ptr & 0xFUL) == 0U);
// }

// static void	check_ptr(const char *label, void *ptr, size_t expected_min_cap)
// {
// 	put_str("[CHECK] ");
// 	put_str(label);
// 	if (!ptr)
// 	{
// 		put_str(" -> NULL\n");
// 		return ;
// 	}
// 	if (!is_aligned_16(ptr))
// 		put_str(" -> ERROR: puntero NO alineado a 16 bytes\n");
// 	else
// 		put_str(" -> alineado a 16 OK\n");
// 	if (expected_min_cap > 0)
// 		memset(ptr, 'A', expected_min_cap);
// }

// int	main(void)
// {
// 	void	*a;
// 	void	*b;
// 	void	*c;
// 	void	*re;
// 	void	*small_ptr;
// 	void	*large_ptr;

// 	put_str("=== 1. Casos limite: malloc(0) y free(NULL) ===\n");
// 	free(NULL);
// 	a = malloc(0);
// 	free(a);
// 	show_alloc_mem();

// 	put_str("\n=== 2. Reutilizacion de bloques libres (TINY) ===\n");
// 	a = malloc(24);
// 	b = malloc(240);
// 	c = malloc(64);
// 	check_ptr("a (24)", a, 24);
// 	check_ptr("b (240)", b, 240);
// 	check_ptr("c (64)", c, 64);
// 	strcpy((char *)a, "hola_tiny");
// 	show_alloc_mem();

// 	put_str("\n=== 3. Liberar b y pedir un bloque que quepa en el hueco ===\n");
// 	free(b);
// 	b = malloc(120);
// 	check_ptr("b reasignado (120)", b, 120);
// 	show_alloc_mem();

// 	put_str("\n=== 4. Realloc (crecer, reducir y sobre NULL) ===\n");
// 	re = realloc(NULL, 32);
// 	check_ptr("realloc(NULL, 32)", re, 32);
// 	strcpy((char *)re, "dato_inicial");
// 	re = realloc(re, 128);
// 	check_ptr("realloc crecer (128)", re, 128);
// 	re = realloc(re, 16);
// 	check_ptr("realloc reducir (16)", re, 16);
// 	show_alloc_mem();

// 	put_str("\n=== 5. Zonas SMALL y LARGE ===\n");
// 	small_ptr = malloc(1024);
// 	large_ptr = malloc(100000);
// 	check_ptr("small_ptr (1024)", small_ptr, 1024);
// 	check_ptr("large_ptr (100000)", large_ptr, 100000);
//     show_alloc_mem();

// 	put_str("\n=== 6. Limpieza final ===\n");
// 	free(a);
// 	free(b);
// 	free(c);
// 	free(re);
// 	free(small_ptr);
// 	free(large_ptr);
// 	show_alloc_mem();
// 	return (0);
// }

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void	show_alloc_mem(void);

static void	log_msg(const char *s)
{
	if (s)
		(void)write(1, s, strlen(s));
}

static int	aligned_16(const void *p)
{
	return (((uintptr_t)p & 0xFUL) == 0U);
}

static void	fill_pattern(void *ptr, size_t len, unsigned char seed)
{
	unsigned char	*buf;
	size_t			i;

	if (!ptr || len == 0)
		return ;
	buf = (unsigned char *)ptr;
	i = 0;
	while (i < len)
	{
		buf[i] = (unsigned char)((seed + (i * 13U)) & 0xFFU);
		i++;
	}
}

static int	verify_pattern(const void *ptr, size_t len, unsigned char seed)
{
	const unsigned char	*buf;
	size_t				i;

	if (!ptr || len == 0)
		return (1);
	buf = (const unsigned char *)ptr;
	i = 0;
	while (i < len)
	{
		if (buf[i] != (unsigned char)((seed + (i * 13U)) & 0xFFU))
			return (0);
		i++;
	}
	return (1);
}

static void	check_block(const char *tag, void *p, size_t len, unsigned char seed)
{
	log_msg("[");
	log_msg(tag);
	log_msg("] ");
	if (!p)
	{
		log_msg("NULL\n");
		return ;
	}
	if (!aligned_16(p))
		log_msg("FAIL: desalineado ");
	else
		log_msg("OK: alineado ");
	fill_pattern(p, len, seed);
	if (!verify_pattern(p, len, seed))
		log_msg("FAIL: patron corrupto\n");
	else
		log_msg("patron OK\n");
}

int	main(void)
{
	void	*ptrs[64];
	size_t	sizes[64];
	int		i;

	log_msg("--- 1. Bordes de tamano y alineacion ---\n");
	ptrs[0] = malloc(0);
	ptrs[1] = malloc(1);
	ptrs[2] = malloc(15);
	ptrs[3] = malloc(16);
	ptrs[4] = malloc(17);
	ptrs[5] = malloc(32);
	check_block("m0", ptrs[0], 0, 1);
	check_block("m1", ptrs[1], 1, 2);
	check_block("m15", ptrs[2], 15, 3);
	check_block("m16", ptrs[3], 16, 4);
	check_block("m17", ptrs[4], 17, 5);
	check_block("m32", ptrs[5], 32, 6);
	show_alloc_mem();

	log_msg("\n--- 2. Varios LARGE y borrar el primero / el medio ---\n");
	ptrs[10] = malloc(70000);
	ptrs[11] = malloc(120000);
	ptrs[12] = malloc(200000);
	check_block("L1", ptrs[10], 70000, 10);
	check_block("L2", ptrs[11], 120000, 11);
	check_block("L3", ptrs[12], 200000, 12);
	free(ptrs[10]);
	ptrs[10] = NULL;
	free(ptrs[11]);
	ptrs[11] = NULL;
	free(ptrs[12]);
	ptrs[12] = NULL;
	show_alloc_mem();

	log_msg("\n--- 3. Fragmentacion y fusion (coalescing) ---\n");
	i = 0;
	while (i < 16)
	{
		sizes[i] = (size_t)(48 + (i * 16));
		ptrs[20 + i] = malloc(sizes[i]);
		fill_pattern(ptrs[20 + i], sizes[i], (unsigned char)(40 + i));
		i++;
	}
	i = 0;
	while (i < 16)
	{
		if (i % 2 == 0)
		{
			free(ptrs[20 + i]);
			ptrs[20 + i] = NULL;
		}
		i++;
	}
	i = 1;
	while (i < 16)
	{
		if (!verify_pattern(ptrs[20 + i], sizes[i], (unsigned char)(40 + i)))
			log_msg("FAIL: bloque vivo alterado tras free alterno\n");
		i += 2;
	}
	ptrs[36] = malloc(256);
	check_block("coalesced_256", ptrs[36], 256, 77);
	show_alloc_mem();

	log_msg("\n--- 4. Realloc encadenado (subir, bajar, cambiar de zona) ---\n");
	ptrs[40] = realloc(NULL, 20);
	fill_pattern(ptrs[40], 20, 90);
	ptrs[40] = realloc(ptrs[40], 512);
	if (!verify_pattern(ptrs[40], 20, 90))
		log_msg("FAIL: perdidos datos al crecer realloc\n");
	fill_pattern(ptrs[40], 512, 91);
	ptrs[40] = realloc(ptrs[40], 4096);
	if (!verify_pattern(ptrs[40], 512, 91))
    log_msg("FAIL: perdidos datos al pasar a zona mayor\n");
    ptrs[40] = realloc(ptrs[40], 8);
	check_block("realloc_shrink_8", ptrs[40], 8, 92);
	show_alloc_mem();

	log_msg("\n--- 5. Rafaga pseudoaleatoria de malloc / realloc / free ---\n");
	i = 0;
	while (i < 24)
	{
        sizes[40 + i] = (size_t)(((i * 97U) + 16U) % 4500U) + 1U;
		ptrs[41 + i] = malloc(sizes[40 + i]);
		fill_pattern(ptrs[41 + i], sizes[40 + i], (unsigned char)(100 + i));
		i++;
	}
	i = 0;
	while (i < 24)
	{
		if (i % 3 == 0)
		{
			free(ptrs[41 + i]);
			ptrs[41 + i] = NULL;
		}
		else if (i % 3 == 1)
		{
			size_t	new_sz;

			new_sz = sizes[40 + i] / 2U + 16U;
			ptrs[41 + i] = realloc(ptrs[41 + i], new_sz);
			sizes[40 + i] = new_sz;
		}

		i++;
	}
	i = 0;
	while (i < 24)
	{
		if (ptrs[41 + i])
		{
			free(ptrs[41 + i]);
			ptrs[41 + i] = NULL;
		}
		i++;
	}
    show_alloc_mem();
	free(ptrs[40]);
	free(ptrs[36]);
	i = 1;
	while (i < 16)
	{
		free(ptrs[20 + i]);
		i += 2;
	}
	i = 0;
	while (i < 6)
	{
		free(ptrs[i]);
		i++;
	}
	log_msg("\n--- 6. Estado final ---\n");
    show_alloc_mem();
	return (0);
}