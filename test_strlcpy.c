#define _POSIX_C_SOURCE 200809L
#include <criterion/criterion.h>
#include <criterion/logging.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/libft.h"

#define BUF_SIZE 160
#define MAX_OFFSET 16
#define MAX_LEN 40
#define MAX_SIZE 48

/* Reference : strlcpy n'existe pas dans toutes les libc (glibc < 2.38), */
/* on la reecrit donc ici avec strlen et memcpy. */
static size_t	ref_strlcpy(char *dst, const char *src, size_t size)
{
	size_t	len;
	size_t	n;

	len = strlen(src);
	if (size > 0)
	{
		n = len;
		if (n >= size)
			n = size - 1;
		memcpy(dst, src, n);
		dst[n] = '\0';
	}
	return (len);
}

static void	fill_pattern(char *buf, int seed)
{
	int	i;

	i = 0;
	while (i < BUF_SIZE)
	{
		buf[i] = (char)(seed ^ (i * 7));
		i++;
	}
}

/* Ecrit une chaine de len caracteres non nuls suivie de '\0'. */
static void	make_string(char *s, size_t len)
{
	size_t	i;

	i = 0;
	while (i < len)
	{
		s[i] = (char)('!' + (i % 90));
		i++;
	}
	s[len] = '\0';
}

/* Tous les offsets src / dst, toutes les longueurs, toutes les tailles. */
/* On compare le buffer destination ENTIER : ca verifie la copie, le '\0', */
/* et qu'aucun octet n'est ecrit apres (pas de remplissage facon strncpy). */
Test(strlcpy, offsets_longueurs_et_tailles)
{
	char	src[BUF_SIZE];
	char	src_copy[BUF_SIZE];
	char	a[BUF_SIZE];
	char	b[BUF_SIZE];
	size_t	len;
	size_t	size;
	size_t	ret;
	int		so;
	int		d_o;

	for (so = 0; so < MAX_OFFSET; so++)
	{
		for (d_o = 0; d_o < MAX_OFFSET; d_o++)
		{
			for (len = 0; len < MAX_LEN; len++)
			{
				for (size = 0; size < MAX_SIZE; size++)
				{
					fill_pattern(src, 0xAA);
					make_string(src + so, len);
					memcpy(src_copy, src, BUF_SIZE);
					fill_pattern(a, 0x55);
					fill_pattern(b, 0x55);
					ret = ft_strlcpy(a + d_o, src + so, size);
					ref_strlcpy(b + d_o, src + so, size);
					cr_assert(ret == len,
						"retour %zu au lieu de %zu (so=%d do=%d size=%zu)",
						ret, len, so, d_o, size);
					cr_assert(memcmp(a, b, BUF_SIZE) == 0,
						"destination differente (so=%d do=%d len=%zu size=%zu)",
						so, d_o, len, size);
					cr_assert(memcmp(src, src_copy, BUF_SIZE) == 0,
						"source modifiee (so=%d do=%d len=%zu size=%zu)",
						so, d_o, len, size);
				}
			}
		}
	}
}

/* Les 255 valeurs d'octet non nulles (dont les valeurs > 127). */
Test(strlcpy, toutes_les_valeurs)
{
	char	src[256];
	char	a[272];
	char	b[272];
	int		i;

	for (i = 0; i < 255; i++)
		src[i] = (char)(i + 1);
	src[255] = '\0';
	memset(a, 0x11, sizeof(a));
	memset(b, 0x11, sizeof(b));
	cr_assert(ft_strlcpy(a, src, sizeof(a)) == 255);
	ref_strlcpy(b, src, sizeof(b));
	cr_assert(memcmp(a, b, sizeof(a)) == 0, "valeurs d'octets incorrectes");
}

/* La copie doit s'arreter au premier '\0' de src. */
Test(strlcpy, arret_au_premier_nul)
{
	char	dst[16];

	memset(dst, 'X', sizeof(dst));
	cr_assert(ft_strlcpy(dst, "abc\0def", sizeof(dst)) == 3);
	cr_assert(memcmp(dst, "abc\0XXXXXXXXXXXX", sizeof(dst)) == 0);
}

/* size == 0 : rien n'est ecrit, mais on retourne strlen(src). */
Test(strlcpy, size_nulle)
{
	char	dst[16];
	char	ref[16];

	memset(dst, 0x42, sizeof(dst));
	memcpy(ref, dst, sizeof(dst));
	cr_assert(ft_strlcpy(dst, "bonjour", 0) == 7);
	cr_assert(memcmp(dst, ref, sizeof(dst)) == 0, "dst modifie avec size = 0");
	cr_assert(ft_strlcpy(NULL, "bonjour", 0) == 7);
}

/* Buffers alloues a la taille exacte : a lancer sous ASan ou Valgrind. */
/* dst fait exactement size octets, src exactement len + 1. */
Test(strlcpy, aucun_acces_hors_buffer)
{
	char	*src;
	char	*dst;
	size_t	len;
	size_t	size;
	size_t	n;

	for (len = 0; len < MAX_LEN; len++)
	{
		for (size = 1; size < MAX_SIZE; size++)
		{
			src = malloc(len + 1);
			dst = malloc(size);
			cr_assert_not_null(src);
			cr_assert_not_null(dst);
			make_string(src, len);
			n = len < size - 1 ? len : size - 1;
			cr_assert(ft_strlcpy(dst, src, size) == len,
				"retour incorrect (len=%zu size=%zu)", len, size);
			cr_assert(memcmp(dst, src, n) == 0,
				"copie incorrecte (len=%zu size=%zu)", len, size);
			cr_assert(dst[n] == '\0',
				"'\\0' manquant (len=%zu size=%zu)", len, size);
			free(src);
			free(dst);
		}
	}
}

Test(strlcpy, grosse_chaine)
{
	size_t	len = 1 << 20;
	char	*src = malloc(len + 1);
	char	*dst = malloc(len + 1);

	cr_assert_not_null(src);
	cr_assert_not_null(dst);
	make_string(src, len);
	cr_expect(ft_strlcpy(dst, src, len + 1) == len);
	cr_expect(strcmp(dst, src) == 0, "grosse chaine differente");
	cr_expect(ft_strlcpy(dst, src, 100) == len, "retour si tronque");
	cr_expect(strlen(dst) == 99, "troncature incorrecte");
	free(src);
	free(dst);
}

static double	bench(size_t (*volatile f)(char *, const char *, size_t),
					char *dst, const char *src, size_t size)
{
	struct timespec	t0;
	struct timespec	t1;
	int				i;

	clock_gettime(CLOCK_MONOTONIC, &t0);
	i = 0;
	while (i < 500)
	{
		f(dst, src, size);
		i++;
	}
	clock_gettime(CLOCK_MONOTONIC, &t1);
	return ((t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9);
}

/* A titre indicatif : aucune assertion sur les temps. */
Test(strlcpy, vitesse, .timeout = 120)
{
	size_t	len = 1 << 20;
	char	*src = malloc(len + 1);
	char	*dst = malloc(len + 1);

	cr_assert_not_null(src);
	cr_assert_not_null(dst);
	make_string(src, len);
	cr_log_info("Vitesse (500 x %zu octets)", len);
	cr_log_info("    ft_strlcpy : %.3f s", bench(ft_strlcpy, dst, src, len + 1));
	cr_log_info("    reference  : %.3f s", bench(ref_strlcpy, dst, src, len + 1));
	free(src);
	free(dst);
}