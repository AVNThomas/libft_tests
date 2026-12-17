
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

/* Toutes les combinaisons de decalages et de longueurs. */
/* Les chaines sont identiques, mais leur environnement est different. */
Test(strcmp, egales_offsets_et_tailles)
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
				a[o1 + n] = '\0';
				b[o2 + n] = '\0';
				cr_assert_eq(ft_strcmp((char *)a + o1,
						(char *)b + o2), 0,
					"chaines egales (o1=%d o2=%d n=%zu)", o1, o2, n);
			}
		}
	}
}

/* Une difference a chaque position possible. */
/* Plusieurs valeurs sont testees pour verifier le signe. */
Test(strcmp, difference_a_chaque_position)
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
						a[o1 + n] = '\0';
						b[o2 + n] = '\0';
						b[o2 + pos] ^= deltas[d];

						cr_assert_eq(sign(ft_strcmp((char *)a + o1,
								(char *)b + o2)),
							sign(strcmp((char *)a + o1,
								(char *)b + o2)),
							"signe incorrect (o1=%d o2=%d n=%zu pos=%zu delta=0x%02X)",
							o1, o2, n, pos, deltas[d]);

						cr_assert_eq(sign(ft_strcmp((char *)b + o2,
								(char *)a + o1)),
							sign(strcmp((char *)b + o2,
								(char *)a + o1)),
							"signe incorrect, args inverses (o1=%d o2=%d n=%zu pos=%zu delta=0x%02X)",
							o1, o2, n, pos, deltas[d]);
					}
				}
			}
		}
	}
}

/* Une difference apres le premier '\0' ne doit pas etre vue. */
Test(strcmp, difference_apres_terminateur)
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
				a[o1 + n] = '\0';
				b[o2 + n] = '\0';

				a[o1 + n + 1] = 0x11;
				b[o2 + n + 1] = 0xFF;

				cr_assert_eq(ft_strcmp((char *)a + o1,
						(char *)b + o2), 0,
					"difference apres le terminator prise en compte (o1=%d o2=%d n=%zu)",
					o1, o2, n);
			}
		}
	}
}

/* Verification de la comparaison des caracteres non signes. */
Test(strcmp, comparaison_non_signee)
{
	unsigned char	pairs[][2] = {
		{0x00, 0xFF},
		{0xFF, 0x00},
		{0x7F, 0x80},
		{0x80, 0x7F},
		{0xFE, 0xFF},
		{0xFF, 0xFE}
	};
	unsigned char	a[BUF_SIZE];
	unsigned char	b[BUF_SIZE];
	size_t			p;
	size_t			pos;
	int				o1;
	int				o2;

	for (o1 = 0; o1 < 8; o1++)
	{
		for (o2 = 0; o2 < 8; o2++)
		{
			for (p = 0; p < sizeof(pairs) / sizeof(pairs[0]); p++)
			{
				for (pos = 0; pos < 40; pos++)
				{
					memset(a, 0x42, BUF_SIZE);
					memset(b, 0x42, BUF_SIZE);
					a[o1 + pos] = pairs[p][0];
					b[o2 + pos] = pairs[p][1];
					a[o1 + pos + 1] = '\0';
					b[o2 + pos + 1] = '\0';

					cr_assert_eq(sign(ft_strcmp((char *)a + o1,
								(char *)b + o2)),
							sign(strcmp((char *)a + o1,
								(char *)b + o2)),
						"signe incorrect (o1=%d o2=%d pos=%zu a=0x%02X b=0x%02X)",
						o1, o2, pos, pairs[p][0], pairs[p][1]);
				}
			}
		}
	}
}

/* Les chaines vides doivent toujours etre egales entre elles. */
Test(strcmp, chaines_vides)
{
	cr_assert_eq(ft_strcmp("", ""), 0);
	cr_assert_eq(ft_strcmp("", "a") < 0, 1);
	cr_assert_eq(ft_strcmp("a", "") > 0, 1);
}

/* Le premier caractere different determine le resultat. */
Test(strcmp, premiere_difference)
{
	cr_assert_eq(sign(ft_strcmp("abc", "abd")),
		sign(strcmp("abc", "abd")));
	cr_assert_eq(sign(ft_strcmp("abd", "abc")),
		sign(strcmp("abd", "abc")));
	cr_assert_eq(sign(ft_strcmp("abc", "xbc")),
		sign(strcmp("abc", "xbc")));
	cr_assert_eq(sign(ft_strcmp("xbc", "abc")),
		sign(strcmp("xbc", "abc")));
}

/* Les chaines avec un prefixe commun de longueurs differentes. */
Test(strcmp, longueurs_differentes)
{
	cr_assert(ft_strcmp("a", "ab") < 0);
	cr_assert(ft_strcmp("ab", "a") > 0);
	cr_assert(ft_strcmp("abc", "abcd") < 0);
	cr_assert(ft_strcmp("abcd", "abc") > 0);
	cr_assert(ft_strcmp("abcdef", "abcdefg") < 0);
	cr_assert(ft_strcmp("abcdefg", "abcdef") > 0);
}

/* Plusieurs caracteres nuls dans les buffers : seul le premier compte. */
Test(strcmp, premier_zero_uniquement)
{
	unsigned char	a[] = {'a', 'b', '\0', 'x', 'y', '\0'};
	unsigned char	b[] = {'a', 'b', '\0', '1', '2', '\0'};

	cr_assert_eq(ft_strcmp((char *)a, (char *)b), 0);
	cr_assert_eq(ft_strcmp((char *)b, (char *)a), 0);
}

/* Buffers alloues a la taille exacte : ASan / Valgrind. */
/* Chaque chaine possede exactement sa zone utile et son '\0'. */
Test(strcmp, aucune_lecture_hors_buffer)
{
	unsigned char	*x;
	unsigned char	*y;
	size_t			n;
	int				o1;
	int				o2;

	for (o1 = 0; o1 < 8; o1++)
	{
		for (o2 = 0; o2 < 8; o2++)
		{
			for (n = 0; n < MAX_N; n++)
			{
				x = malloc(o1 + n + 1);
				y = malloc(o2 + n + 1);
				cr_assert_not_null(x);
				cr_assert_not_null(y);

				memset(x, 0x42, o1 + n + 1);
				memset(y, 0x42, o2 + n + 1);
				x[o1 + n] = '\0';
				y[o2 + n] = '\0';

				cr_assert_eq(ft_strcmp((char *)x + o1,
						(char *)y + o2), 0,
					"chaines egales (o1=%d o2=%d n=%zu)", o1, o2, n);

				if (n > 0)
				{
					y[o2 + n - 1] = 0x43;
					cr_assert_eq(sign(ft_strcmp((char *)x + o1,
								(char *)y + o2)),
							sign(strcmp((char *)x + o1,
								(char *)y + o2)),
						"derniere difference non vue (o1=%d o2=%d n=%zu)",
						o1, o2, n);
				}
				free(x);
				free(y);
			}
		}
	}
}

/* Gros buffer : egalite puis differences a plusieurs positions. */
Test(strcmp, gros_buffer)
{
	size_t			n = 1 << 20;
	unsigned char	*a = malloc(n + 16);
	unsigned char	*b = malloc(n + 16);
	size_t			pos[] = {0, 1, 7, 8, 4096,
		(1 << 19) + 5, (1 << 20) - 1};
	size_t			i;

	cr_assert_not_null(a);
	cr_assert_not_null(b);

	memset(a, 0x42, n + 16);
	memset(b, 0x42, n + 16);
	a[n] = '\0';
	b[n] = '\0';

	cr_assert_eq(ft_strcmp((char *)a + 3, (char *)b + 5), 0,
		"gros buffer egal");

	for (i = 0; i < sizeof(pos) / sizeof(pos[0]); i++)
	{
		b[5 + pos[i]] = 0x43;
		cr_assert_eq(sign(ft_strcmp((char *)a + 3, (char *)b + 5)),
			sign(strcmp((char *)a + 3, (char *)b + 5)),
			"difference a pos=%zu non vue", pos[i]);
		b[5 + pos[i]] = 0x42;
	}

	free(a);
	free(b);
}

/* Benchmark indicatif : ne fait jamais echouer les tests. */
static double	bench(int (*volatile f)(const char *, const char *),
					const char *p, const char *q)
{
	struct timespec	t0;
	struct timespec	t1;
	volatile int	sink;
	int				i;

	clock_gettime(CLOCK_MONOTONIC, &t0);
	i = 0;
	while (i < 2000)
	{
		sink = f(p, q);
		i++;
	}
	clock_gettime(CLOCK_MONOTONIC, &t1);
	(void)sink;
	return ((t1.tv_sec - t0.tv_sec)
		+ (t1.tv_nsec - t0.tv_nsec) / 1e9);
}

Test(strcmp, vitesse, .timeout = 120)
{
	size_t			n = 1 << 20;
	char			*p = malloc(n + 16);
	char			*q = malloc(n + 16);
	int				(*volatile mine)(const char *, const char *) = ft_strcmp;
	int				(*volatile libc)(const char *, const char *) = strcmp;

	cr_assert_not_null(p);
	cr_assert_not_null(q);

	memset(p, 'A', n + 16);
	memset(q, 'A', n + 16);
	p[n] = '\0';
	q[n] = '\0';

	cr_log_info("Vitesse (2000 comparaisons de %zu octets)", n);
	cr_log_info("  [meme alignement]");
	cr_log_info("    ft_strcmp : %.3f s", bench(mine, p, q));
	cr_log_info("    strcmp    : %.3f s", bench(libc, p, q));

	cr_log_info("  [meme desalignement : +1 / +1]");
	cr_log_info("    ft_strcmp : %.3f s", bench(mine, p + 1, q + 1));
	cr_log_info("    strcmp    : %.3f s", bench(libc, p + 1, q + 1));

	cr_log_info("  [desalignements differents : +1 / +3]");
	cr_log_info("    ft_strcmp : %.3f s", bench(mine, p + 1, q + 3));
	cr_log_info("    strcmp    : %.3f s", bench(libc, p + 1, q + 3));

	free(p);
	free(q);
}
