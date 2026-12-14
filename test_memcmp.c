#define _POSIX_C_SOURCE 200809L
#include <criterion/criterion.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/libft.h"

#define BUF_SIZE 160
#define MAX_OFFSET 16
#define MAX_N 70

static int	sign(int x)
{
	return ((x > 0) - (x < 0));
}

/* seed different pour a et b : les octets autour de la zone comparee */
/* sont differents, donc une lecture hors de n fausserait le resultat. */
static void	fill_pattern(unsigned char *buf, int seed)
{
	int	i;

	i = 0;
	while (i < BUF_SIZE)
	{
		buf[i] = (unsigned char)(seed ^ (i * 7));
		i++;
	}
}

/* Tous les couples (off1, off2), toutes les tailles, zones egales. */
/* Les voisins sont differents : ils ne doivent jamais etre pris en compte. */
Test(memcmp, egaux_offsets_et_tailles)
{
	unsigned char	a[BUF_SIZE];
	unsigned char	b[BUF_SIZE];
	size_t			n;
	int				o1;
	int				o2;

	for (o1 = 0; o1 < MAX_OFFSET; o1++)
	{
		for (o2 = 0; o2 < MAX_OFFSET; o2++)
		{
			for (n = 0; n < MAX_N; n++)
			{
				fill_pattern(a, 0xAA);
				fill_pattern(b, 0x55);
				memcpy(b + o2, a + o1, n);
				cr_assert(ft_memcmp(a + o1, b + o2, n) == 0,
					"devrait etre egal (o1=%d o2=%d n=%zu)", o1, o2, n);
			}
		}
	}
}

/* Une difference a chaque position possible, avec plusieurs ecarts. */
/* Seul le signe est compare : la valeur exacte n'est pas imposee par le man. */
Test(memcmp, difference_a_chaque_position)
{
	unsigned char	deltas[] = {0x01, 0x7F, 0x80, 0xFF};
	unsigned char	a[BUF_SIZE];
	unsigned char	b[BUF_SIZE];
	size_t			n;
	size_t			pos;
	size_t			d;
	int				o1;
	int				o2;

	for (o1 = 0; o1 < MAX_OFFSET; o1++)
	{
		for (o2 = 0; o2 < MAX_OFFSET; o2++)
		{
			for (n = 1; n < MAX_N; n++)
			{
				for (pos = 0; pos < n; pos++)
				{
					for (d = 0; d < sizeof(deltas); d++)
					{
						fill_pattern(a, 0xAA);
						fill_pattern(b, 0x55);
						memcpy(b + o2, a + o1, n);
						b[o2 + pos] ^= deltas[d];
						cr_assert_eq(sign(ft_memcmp(a + o1, b + o2, n)),
							sign(memcmp(a + o1, b + o2, n)),
							"signe incorrect (o1=%d o2=%d n=%zu pos=%zu delta=0x%02X)",
							o1, o2, n, pos, deltas[d]);
						cr_assert_eq(sign(ft_memcmp(b + o2, a + o1, n)),
							sign(memcmp(b + o2, a + o1, n)),
							"signe incorrect, args inverses (o1=%d o2=%d n=%zu pos=%zu delta=0x%02X)",
							o1, o2, n, pos, deltas[d]);
					}
				}
			}
		}
	}
}

/* Une difference juste apres les n octets ne doit pas etre vue. */
Test(memcmp, difference_hors_de_n)
{
	unsigned char	a[BUF_SIZE];
	unsigned char	b[BUF_SIZE];
	size_t			n;
	int				o1;
	int				o2;

	for (o1 = 0; o1 < MAX_OFFSET; o1++)
	{
		for (o2 = 0; o2 < MAX_OFFSET; o2++)
		{
			for (n = 0; n < MAX_N; n++)
			{
				fill_pattern(a, 0xAA);
				memcpy(b, a, BUF_SIZE);
				memcpy(b + o2, a + o1, n);
				b[o2 + n] = (unsigned char)(a[o1 + n] ^ 0xFF);
				cr_assert(ft_memcmp(a + o1, b + o2, n) == 0,
					"difference apres n prise en compte (o1=%d o2=%d n=%zu)",
					o1, o2, n);
			}
		}
	}
}

/* Comparaison non signee (0x00/0xFF, 0x7F/0x80) et octets nuls au milieu. */
Test(memcmp, non_signe_et_octets_nuls)
{
	unsigned char	pairs[4][2] = {{0x00, 0xFF}, {0xFF, 0x00},
		{0x7F, 0x80}, {0x80, 0x7F}};
	unsigned char	a[BUF_SIZE];
	unsigned char	b[BUF_SIZE];
	size_t			pos;
	size_t			p;
	int				o1;
	int				o2;

	for (o1 = 0; o1 < 8; o1++)
	{
		for (o2 = 0; o2 < 8; o2++)
		{
			for (p = 0; p < 4; p++)
			{
				for (pos = 0; pos < 40; pos++)
				{
					memset(a, 0, BUF_SIZE);
					memset(b, 0, BUF_SIZE);
					a[o1 + pos] = pairs[p][0];
					b[o2 + pos] = pairs[p][1];
					cr_assert_eq(sign(ft_memcmp(a + o1, b + o2, 40)),
						sign(memcmp(a + o1, b + o2, 40)),
						"signe incorrect (o1=%d o2=%d pos=%zu a=0x%02X b=0x%02X)",
						o1, o2, pos, pairs[p][0], pairs[p][1]);
				}
			}
		}
	}
}

/* n == 0 : toujours 0, meme si les buffers sont completement differents. */
Test(memcmp, n_nul)
{
	unsigned char	a[16];
	unsigned char	b[16];

	memset(a, 0x00, sizeof(a));
	memset(b, 0xFF, sizeof(b));
	cr_assert(ft_memcmp(a, b, 0) == 0);
	cr_assert(ft_memcmp(a + 1, b + 3, 0) == 0);
}

/* Buffers alloues a la taille exacte : a lancer sous ASan ou Valgrind. */
/* Sans outil, ce test verifie seulement le resultat ; avec, il detecte */
/* toute lecture d'un octet hors du buffer (lo/hi du cas desaligne). */
Test(memcmp, aucune_lecture_hors_buffer)
{
	unsigned char	*x;
	unsigned char	*y;
	size_t			n;
	size_t			pos;
	int				o1;
	int				o2;

	for (o1 = 0; o1 < 8; o1++)
	{
		for (o2 = 0; o2 < 8; o2++)
		{
			for (n = 1; n < MAX_N; n++)
			{
				x = malloc(o1 + n);
				y = malloc(o2 + n);
				cr_assert_not_null(x);
				cr_assert_not_null(y);
				memset(x, 0x42, o1 + n);
				memset(y, 0x42, o2 + n);
				cr_assert(ft_memcmp(x + o1, y + o2, n) == 0,
					"devrait etre egal (o1=%d o2=%d n=%zu)", o1, o2, n);
				pos = n - 1;
				y[o2 + pos] = 0x43;
				cr_assert(ft_memcmp(x + o1, y + o2, n) < 0,
					"derniere difference non vue (o1=%d o2=%d n=%zu)",
					o1, o2, n);
				free(x);
				free(y);
			}
		}
	}
}

Test(memcmp, gros_buffer)
{
	size_t			size = (1 << 20) + 64;
	unsigned char	*a = malloc(size);
	unsigned char	*b = malloc(size);
	size_t			pos[] = {0, 1, 7, 8, 4096, (1 << 19) + 5, (1 << 20) - 1};
	size_t			i;

	cr_assert_not_null(a);
	cr_assert_not_null(b);
	memset(a, 0xAA, size);
	memset(b, 0xAA, size);
	cr_expect(ft_memcmp(a + 3, b + 5, 1 << 20) == 0, "gros buffer egal");
	for (i = 0; i < sizeof(pos) / sizeof(pos[0]); i++)
	{
		b[5 + pos[i]] = 0xAB;
		cr_expect(ft_memcmp(a + 3, b + 5, 1 << 20) < 0,
			"difference a pos=%zu non vue (a<b)", pos[i]);
		cr_expect(ft_memcmp(b + 5, a + 3, 1 << 20) > 0,
			"difference a pos=%zu non vue (b>a)", pos[i]);
		b[5 + pos[i]] = 0xAA;
	}
	free(a);
	free(b);
}

static double	bench(int (*volatile f)(const void *, const void *, size_t),
					const unsigned char *p, const unsigned char *q, size_t n)
{
	struct timespec	t0;
	struct timespec	t1;
	volatile int	sink;
	int				i;

	clock_gettime(CLOCK_MONOTONIC, &t0);
	i = 0;
	while (i < 2000)
	{
		sink = f(p, q, n);
		i++;
	}
	clock_gettime(CLOCK_MONOTONIC, &t1);
	(void)sink;
	return ((t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9);
}

/* A titre indicatif : ne fait jamais echouer les tests. */
/* Buffers egaux = pire cas (il faut tout parcourir). */
Test(memcmp, vitesse, .timeout = 120)
{
	size_t			n = 1 << 20;
	unsigned char	*p = malloc(n + 16);
	unsigned char	*q = malloc(n + 16);
	int				(*volatile mine)(const void *, const void *, size_t) = ft_memcmp;
	int				(*volatile libc)(const void *, const void *, size_t) = memcmp;

	cr_assert_not_null(p);
	cr_assert_not_null(q);
	memset(p, 0x42, n + 16);
	memset(q, 0x42, n + 16);
	cr_log_info("Vitesse (2000 x %zu octets)", n);
	cr_log_info("  [meme alignement]");
	cr_log_info("    ft_memcmp : %.3f s", bench(mine, p, q, n));
	cr_log_info("    memcmp    : %.3f s", bench(libc, p, q, n));
	cr_log_info("  [meme desalignement : +1 / +1]");
	cr_log_info("    ft_memcmp : %.3f s", bench(mine, p + 1, q + 1, n));
	cr_log_info("    memcmp    : %.3f s", bench(libc, p + 1, q + 1, n));
	cr_log_info("  [desalignements differents : +1 / +3]");
	cr_log_info("    ft_memcmp : %.3f s", bench(mine, p + 1, q + 3, n));
	cr_log_info("    memcmp    : %.3f s", bench(libc, p + 1, q + 3, n));
	free(p);
	free(q);
}