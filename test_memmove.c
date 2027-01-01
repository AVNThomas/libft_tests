#define _POSIX_C_SOURCE 200809L
#include <criterion/criterion.h>
#include <criterion/logging.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/libft.h"

#define BUF_SIZE 160
#define MAX_POS 40
#define MAX_N 70
#define BIG (1 << 20)

static void	fill_pattern(unsigned char *buf, size_t size, int seed)
{
	size_t	i;

	i = 0;
	while (i < size)
	{
		buf[i] = (unsigned char)(seed ^ (i * 7));
		i++;
	}
}

/* src et dst dans le MEME buffer, toutes les positions de 0 a 39 : */
/* dst avant src, dst apres src, dst == src, avec ou sans chevauchement, */
/* et toutes les combinaisons d'alignement. */
/* On compare le buffer ENTIER avec celui de memmove. */
Test(memmove, chevauchement)
{
	unsigned char	a[BUF_SIZE];
	unsigned char	b[BUF_SIZE];
	void			*ret;
	size_t			n;
	int				so;
	int				d_o;

	for (so = 0; so < MAX_POS; so++)
	{
		for (d_o = 0; d_o < MAX_POS; d_o++)
		{
			for (n = 0; n < MAX_N; n++)
			{
				fill_pattern(a, BUF_SIZE, 0xAA);
				fill_pattern(b, BUF_SIZE, 0xAA);
				ret = ft_memmove(a + d_o, a + so, n);
				memmove(b + d_o, b + so, n);
				cr_assert(ret == a + d_o,
					"retour incorrect (so=%d do=%d n=%zu)", so, d_o, n);
				cr_assert(memcmp(a, b, BUF_SIZE) == 0,
					"different de memmove (so=%d do=%d n=%zu)", so, d_o, n);
			}
		}
	}
}

/* Buffers distincts : la source ne doit pas etre modifiee. */
Test(memmove, buffers_separes)
{
	unsigned char	src[BUF_SIZE];
	unsigned char	src_copy[BUF_SIZE];
	unsigned char	a[BUF_SIZE];
	unsigned char	b[BUF_SIZE];
	size_t			n;
	int				so;
	int				d_o;

	for (so = 0; so < 16; so++)
	{
		for (d_o = 0; d_o < 16; d_o++)
		{
			for (n = 0; n < MAX_N; n++)
			{
				fill_pattern(src, BUF_SIZE, 0xAA);
				fill_pattern(src_copy, BUF_SIZE, 0xAA);
				fill_pattern(a, BUF_SIZE, 0x55);
				fill_pattern(b, BUF_SIZE, 0x55);
				cr_assert(ft_memmove(a + d_o, src + so, n) == a + d_o,
					"retour incorrect (so=%d do=%d n=%zu)", so, d_o, n);
				memmove(b + d_o, src + so, n);
				cr_assert(memcmp(a, b, BUF_SIZE) == 0,
					"destination incorrecte (so=%d do=%d n=%zu)", so, d_o, n);
				cr_assert(memcmp(src, src_copy, BUF_SIZE) == 0,
					"la source a ete modifiee (so=%d do=%d n=%zu)", so, d_o, n);
			}
		}
	}
}

/* Les 256 valeurs d'octet, avec chevauchement dans les deux sens. */
Test(memmove, toutes_les_valeurs)
{
	unsigned char	a[256 + 32];
	unsigned char	b[256 + 32];
	size_t			i;
	int				so;
	int				d_o;

	for (so = 0; so < 16; so++)
	{
		for (d_o = 0; d_o < 16; d_o++)
		{
			for (i = 0; i < sizeof(a); i++)
				a[i] = (unsigned char)i;
			memcpy(b, a, sizeof(a));
			ft_memmove(a + d_o, a + so, 256);
			memmove(b + d_o, b + so, 256);
			cr_assert(memcmp(a, b, sizeof(a)) == 0,
				"valeurs d'octets incorrectes (so=%d do=%d)", so, d_o);
		}
	}
}

/* Bloc alloue a la taille exacte : a lancer sous ASan ou Valgrind */
/* pour detecter les acces apres la fin du bloc. */
Test(memmove, aucun_acces_hors_buffer)
{
	unsigned char	*a;
	unsigned char	*b;
	size_t			size;
	size_t			n;
	int				so;
	int				d_o;

	for (so = 0; so < 16; so++)
	{
		for (d_o = 0; d_o < 16; d_o++)
		{
			for (n = 1; n < MAX_N; n++)
			{
				size = (so > d_o ? so : d_o) + n;
				a = malloc(size);
				b = malloc(size);
				cr_assert_not_null(a);
				cr_assert_not_null(b);
				fill_pattern(a, size, 0x3C);
				fill_pattern(b, size, 0x3C);
				ft_memmove(a + d_o, a + so, n);
				memmove(b + d_o, b + so, n);
				cr_assert(memcmp(a, b, size) == 0,
					"copie incorrecte (so=%d do=%d n=%zu)", so, d_o, n);
				free(a);
				free(b);
			}
		}
	}
}

/* n == 0 : rien n'est ecrit, dst est retourne. */
Test(memmove, n_nul)
{
	unsigned char	buf[32];
	unsigned char	ref[32];

	fill_pattern(buf, sizeof(buf), 0x42);
	memcpy(ref, buf, sizeof(buf));
	cr_assert(ft_memmove(buf, buf + 8, 0) == buf);
	cr_assert(ft_memmove(buf + 9, buf + 1, 0) == buf + 9);
	cr_assert(memcmp(buf, ref, sizeof(buf)) == 0, "modifie avec n = 0");
}

/* 1 Mio avec differents decalages entre src et dst, dans les deux sens. */
Test(memmove, gros_buffer)
{
	static const int	shifts[] = {1, 3, 7, 8, 9, 16, 63, 4096};
	size_t				size;
	unsigned char		*a;
	unsigned char		*b;
	size_t				i;
	int					d;

	size = BIG + 8192;
	a = malloc(size);
	b = malloc(size);
	cr_assert_not_null(a);
	cr_assert_not_null(b);
	for (i = 0; i < sizeof(shifts) / sizeof(*shifts); i++)
	{
		d = shifts[i];
		fill_pattern(a, size, 0xAA);
		fill_pattern(b, size, 0xAA);
		ft_memmove(a + 5 + d, a + 5, BIG);
		memmove(b + 5 + d, b + 5, BIG);
		cr_expect(memcmp(a, b, size) == 0, "dst > src, decalage %d", d);
		fill_pattern(a, size, 0xAA);
		fill_pattern(b, size, 0xAA);
		ft_memmove(a + 5, a + 5 + d, BIG);
		memmove(b + 5, b + 5 + d, BIG);
		cr_expect(memcmp(a, b, size) == 0, "dst < src, decalage %d", d);
	}
	free(a);
	free(b);
}

static double	bench(void *(*volatile f)(void *, const void *, size_t),
					unsigned char *dst, const unsigned char *src, size_t n)
{
	struct timespec	t0;
	struct timespec	t1;
	int				i;

	clock_gettime(CLOCK_MONOTONIC, &t0);
	i = 0;
	while (i < 2000)
	{
		f(dst, src, n);
		i++;
	}
	clock_gettime(CLOCK_MONOTONIC, &t1);
	return ((t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9);
}

static void	compare_speed(const char *label, unsigned char *dst,
				const unsigned char *src)
{
	void	*(*volatile mine)(void *, const void *, size_t) = ft_memmove;
	void	*(*volatile libc)(void *, const void *, size_t) = memmove;

	cr_log_info("  [%s]", label);
	cr_log_info("    ft_memmove : %.3f s", bench(mine, dst, src, BIG));
	cr_log_info("    memmove    : %.3f s", bench(libc, dst, src, BIG));
}

/* A titre indicatif : ne fait jamais echouer les tests. */
Test(memmove, vitesse, .timeout = 120)
{
	unsigned char	*buf;

	buf = malloc(BIG + 64);
	cr_assert_not_null(buf);
	memset(buf, 0x42, BIG + 64);
	cr_log_info("Vitesse (2000 x %d octets)", BIG);
	compare_speed("arriere, meme alignement (dst = src + 16)", buf + 16, buf);
	compare_speed("arriere, alignements differents (dst = src + 3)",
		buf + 3, buf);
	compare_speed("avant, meme alignement (src = dst + 16)", buf, buf + 16);
	compare_speed("avant, alignements differents (src = dst + 3)",
		buf, buf + 3);
	free(buf);
}
