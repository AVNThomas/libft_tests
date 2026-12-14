#define _POSIX_C_SOURCE 200809L
#include <criterion/criterion.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/libft.h"


#define BUF_SIZE 160
#define MAX_OFFSET 16
#define MAX_N 70

static void	fill_pattern(unsigned char *buf)
{
	int	i;

	i = 0;
	while (i < BUF_SIZE)
	{
		buf[i] = (unsigned char)(0xAA ^ (i * 7));
		i++;
	}
}

/* Tous les decalages, toutes les tailles, plusieurs valeurs de c. */
/* Le test s'arrete au premier echec et affiche off, n et c. */
Test(memset, offsets_tailles_et_valeurs)
{
	int				values[] = {0, 0x41, 0xFF, 0x80, 0x1FF, -1, 0x142, 256};
	unsigned char	a[BUF_SIZE];
	unsigned char	b[BUF_SIZE];
	void			*ret;
	size_t			v;
	size_t			n;
	int				off;

	for (v = 0; v < sizeof(values) / sizeof(values[0]); v++)
	{
		for (off = 0; off < MAX_OFFSET; off++)
		{
			for (n = 0; n < MAX_N; n++)
			{
				fill_pattern(a);
				fill_pattern(b);
				ret = ft_memset(a + off, values[v], n);
				memset(b + off, values[v], n);
				cr_assert(ret == a + off,
					"retour incorrect (off=%d n=%zu c=%d)",
					off, n, values[v]);
				cr_assert(memcmp(a, b, BUF_SIZE) == 0,
					"contenu different de memset, zone ou voisins (off=%d n=%zu c=%d)",
					off, n, values[v]);
			}
		}
	}
}

Test(memset, gros_buffer)
{
	size_t			size = (1 << 20) + 64;
	unsigned char	*a = malloc(size);
	unsigned char	*b = malloc(size);

	cr_assert_not_null(a);
	cr_assert_not_null(b);
	memset(a, 0xAA, size);
	memset(b, 0xAA, size);
	ft_memset(a + 3, 0x5A, 1 << 20);
	memset(b + 3, 0x5A, 1 << 20);
	cr_expect(memcmp(a, b, size) == 0, "gros buffer different");
	free(a);
	free(b);
}

static double	bench(void *(*volatile f)(void *, int, size_t),
					unsigned char *p, size_t n)
{
	struct timespec	t0;
	struct timespec	t1;
	int				i;

	clock_gettime(CLOCK_MONOTONIC, &t0);
	i = 0;
	while (i < 2000)
	{
		f(p, i, n);
		i++;
	}
	clock_gettime(CLOCK_MONOTONIC, &t1);
	return ((t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9);
}

/* A titre indicatif : ne fait jamais echouer les tests. */
Test(memset, vitesse, .timeout = 60)
{
	size_t			n = 1 << 20;
	unsigned char	*p = malloc(n + 16);
	void			*(*volatile mine)(void *, int, size_t) = ft_memset;
	void			*(*volatile libc)(void *, int, size_t) = memset;

	cr_assert_not_null(p);
	cr_log_info("Vitesse (2000 x %zu octets)", n);
	cr_log_info("  ft_memset : %.3f s", bench(mine, p + 1, n));
	cr_log_info("  memset    : %.3f s", bench(libc, p + 1, n));
	free(p);
}