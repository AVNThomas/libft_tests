#define _POSIX_C_SOURCE 200809L
#include <criterion/criterion.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/libft.h"

#define BUF_SIZE 160
#define MAX_OFFSET 16
#define MAX_N 70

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

/* Tous les couples (offset src, offset dst), toutes les tailles. */
/* On compare le buffer destination ENTIER avec celui de memcpy : */
/* ca verifie la zone copiee ET que les voisins n'ont pas ete touches. */
/* Le test s'arrete au premier echec et affiche so, do et n. */
Test(memcpy, offsets_et_tailles)
{
	unsigned char	src[BUF_SIZE];
	unsigned char	src_copy[BUF_SIZE];
	unsigned char	a[BUF_SIZE];
	unsigned char	b[BUF_SIZE];
	void			*ret;
	size_t			n;
	int				so;
	int				d_o;

	for (so = 0; so < MAX_OFFSET; so++)
	{
		for (d_o = 0; d_o < MAX_OFFSET; d_o++)
		{
			for (n = 0; n < MAX_N; n++)
			{
				fill_pattern(src, 0xAA);
				fill_pattern(src_copy, 0xAA);
				fill_pattern(a, 0x55);
				fill_pattern(b, 0x55);
				ret = ft_memcpy(a + d_o, src + so, n);
				memcpy(b + d_o, src + so, n);
				cr_assert(ret == a + d_o,
					"retour incorrect (so=%d do=%d n=%zu)", so, d_o, n);
				cr_assert(memcmp(a, b, BUF_SIZE) == 0,
					"destination differente de memcpy, zone ou voisins (so=%d do=%d n=%zu)",
					so, d_o, n);
				cr_assert(memcmp(src, src_copy, BUF_SIZE) == 0,
					"la source a ete modifiee (so=%d do=%d n=%zu)",
					so, d_o, n);
			}
		}
	}
}

/* Les 256 valeurs d'octet, y compris les octets nuls au milieu. */
Test(memcpy, toutes_les_valeurs)
{
	unsigned char	src[256];
	unsigned char	a[256 + 16];
	unsigned char	b[256 + 16];
	int				i;
	int				so;
	int				d_o;

	for (i = 0; i < 256; i++)
		src[i] = (unsigned char)i;
	for (so = 0; so < 8; so++)
	{
		for (d_o = 0; d_o < 8; d_o++)
		{
			memset(a, 0x11, sizeof(a));
			memset(b, 0x11, sizeof(b));
			ft_memcpy(a + d_o, src + so, 256 - so);
			memcpy(b + d_o, src + so, 256 - so);
			cr_assert(memcmp(a, b, sizeof(a)) == 0,
				"valeurs d'octets incorrectes (so=%d do=%d)", so, d_o);
		}
	}
}

/* Buffers alloues a la taille exacte : a lancer sous ASan ou Valgrind. */
/* Sans outil, ce test verifie seulement le resultat ; avec, il detecte */
/* toute lecture de src ou ecriture dans dst hors de la zone de n octets. */
Test(memcpy, aucun_acces_hors_buffer)
{
	unsigned char	*src;
	unsigned char	*dst;
	size_t			n;
	size_t			i;
	int				so;
	int				d_o;

	for (so = 0; so < 8; so++)
	{
		for (d_o = 0; d_o < 8; d_o++)
		{
			for (n = 1; n < MAX_N; n++)
			{
				src = malloc(so + n);
				dst = malloc(d_o + n);
				cr_assert_not_null(src);
				cr_assert_not_null(dst);
				for (i = 0; i < so + n; i++)
					src[i] = (unsigned char)(i * 13 + 1);
				memset(dst, 0, d_o + n);
				ft_memcpy(dst + d_o, src + so, n);
				cr_assert(memcmp(dst + d_o, src + so, n) == 0,
					"copie incorrecte (so=%d do=%d n=%zu)", so, d_o, n);
				for (i = 0; i < (size_t)d_o; i++)
					cr_assert(dst[i] == 0,
						"ecriture avant dst (so=%d do=%d n=%zu)", so, d_o, n);
				free(src);
				free(dst);
			}
		}
	}
}

/* n == 0 : rien n'est ecrit, dst est retourne. */
Test(memcpy, n_nul)
{
	unsigned char	src[16];
	unsigned char	dst[16];
	unsigned char	ref[16];

	memset(src, 0xFF, sizeof(src));
	memset(dst, 0x42, sizeof(dst));
	memcpy(ref, dst, sizeof(dst));
	cr_assert(ft_memcpy(dst, src, 0) == dst);
	cr_assert(memcmp(dst, ref, sizeof(dst)) == 0, "dst modifie avec n = 0");
	cr_assert(ft_memcpy(dst + 3, src + 1, 0) == dst + 3);
	cr_assert(memcmp(dst, ref, sizeof(dst)) == 0, "dst modifie avec n = 0");
}

Test(memcpy, gros_buffer)
{
	size_t			size = (1 << 20) + 64;
	unsigned char	*src = malloc(size);
	unsigned char	*a = malloc(size);
	unsigned char	*b = malloc(size);
	size_t			i;

	cr_assert_not_null(src);
	cr_assert_not_null(a);
	cr_assert_not_null(b);
	for (i = 0; i < size; i++)
		src[i] = (unsigned char)(i * 31 + (i >> 8));
	memset(a, 0xAA, size);
	memset(b, 0xAA, size);
	ft_memcpy(a + 3, src + 5, 1 << 20);
	memcpy(b + 3, src + 5, 1 << 20);
	cr_expect(memcmp(a, b, size) == 0, "gros buffer different");
	free(src);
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

/* A titre indicatif : ne fait jamais echouer les tests. */
Test(memcpy, vitesse, .timeout = 120)
{
	size_t			n = 1 << 20;
	unsigned char	*src = malloc(n + 16);
	unsigned char	*dst = malloc(n + 16);
	void			*(*volatile mine)(void *, const void *, size_t) = ft_memcpy;
	void			*(*volatile libc)(void *, const void *, size_t) = memcpy;

	cr_assert_not_null(src);
	cr_assert_not_null(dst);
	memset(src, 0x42, n + 16);
	memset(dst, 0x00, n + 16);
	cr_log_info("Vitesse (2000 x %zu octets)", n);
	cr_log_info("  [meme alignement]");
	cr_log_info("    ft_memcpy : %.3f s", bench(mine, dst, src, n));
	cr_log_info("    memcpy    : %.3f s", bench(libc, dst, src, n));
	cr_log_info("  [meme desalignement : +1 / +1]");
	cr_log_info("    ft_memcpy : %.3f s", bench(mine, dst + 1, src + 1, n));
	cr_log_info("    memcpy    : %.3f s", bench(libc, dst + 1, src + 1, n));
	cr_log_info("  [desalignements differents : +1 / +3]");
	cr_log_info("    ft_memcpy : %.3f s", bench(mine, dst + 1, src + 3, n));
	cr_log_info("    memcpy    : %.3f s", bench(libc, dst + 1, src + 3, n));
	free(src);
	free(dst);
}