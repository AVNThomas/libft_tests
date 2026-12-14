#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE
#include <criterion/criterion.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/mman.h>
#include "../include/libft.h"

#define BUF_SIZE 160
#define MAX_OFFSET 16
#define MAX_LEN 70

/* Remplit buf avec un motif d'octets non nuls, sans jamais produire */
/* l'octet (unsigned char)c. Le terminateur est pose par l'appelant. */
static void	fill_pattern(unsigned char *buf, int c)
{
	unsigned char	target;
	unsigned char	other;
	int				i;

	target = (unsigned char)c;
	other = 0x33;
	if (target == other)
		other = 0x34;
	i = 0;
	while (i < BUF_SIZE)
	{
		buf[i] = (unsigned char)(0xAA ^ (i * 7));
		if (buf[i] == target || buf[i] == 0)
			buf[i] = other;
		i++;
	}
}

/* Tous les decalages, toutes les longueurs, toutes les positions de c. */
/* La chaine fait len octets, le '\0' est a l'indice off + len. */
/* pos = -1 : c absent. pos >= len : c apres le terminateur, donc invisible. */
/* Un second c est place 5 octets apres le premier : il faut renvoyer le premier. */
/* Quand c vaut 0 (ou 256), on doit renvoyer le premier octet nul. */
/* Le test s'arrete au premier echec et affiche off, len, pos et c. */
Test(strchr, offsets_longueurs_et_positions)
{
	int				values[] = {0, 0x41, 0xFF, 0x80, 0x1FF, -1, 0x142, 256, 0x7F, 0x01};
	unsigned char	a[BUF_SIZE];
	char			*mine;
	char			*ref;
	size_t			v;
	size_t			len;
	int				off;
	int				pos;

	for (v = 0; v < sizeof(values) / sizeof(values[0]); v++)
	{
		for (off = 0; off < MAX_OFFSET; off++)
		{
			for (len = 0; len < MAX_LEN; len++)
			{
				for (pos = -1; pos < (int)len + 3; pos++)
				{
					fill_pattern(a, values[v]);
					if (pos >= 0)
					{
						a[off + pos] = (unsigned char)values[v];
						a[off + pos + 5] = (unsigned char)values[v];
					}
					a[off + len] = '\0';
					mine = ft_strchr((char *)a + off, values[v]);
					ref = strchr((char *)a + off, values[v]);
					cr_assert(mine == ref,
						"retour different de strchr (off=%d len=%zu pos=%d c=%d)",
						off, len, pos, values[v]);
				}
			}
		}
	}
}

/* Chaine vide, a tous les alignements. */
Test(strchr, chaine_vide)
{
	unsigned char	a[32];
	int				off;

	memset(a, 'x', sizeof(a));
	for (off = 0; off < 16; off++)
	{
		a[off] = '\0';
		cr_expect(ft_strchr((char *)a + off, 'x') == NULL,
			"chaine vide : NULL attendu (off=%d)", off);
		cr_expect(ft_strchr((char *)a + off, 0) == (char *)a + off,
			"chaine vide : le terminateur est en s (off=%d)", off);
		a[off] = 'x';
	}
}

/* strchr(s, 0) renvoie un pointeur sur le '\0', pas NULL. */
/* 256 doit se comporter comme 0 : c est converti en char. */
Test(strchr, recherche_du_terminateur)
{
	unsigned char	a[BUF_SIZE];
	size_t			len;
	int				off;

	for (off = 0; off < MAX_OFFSET; off++)
	{
		for (len = 0; len < MAX_LEN; len++)
		{
			fill_pattern(a, 0);
			a[off + len] = '\0';
			cr_assert(ft_strchr((char *)a + off, 0) == (char *)a + off + len,
				"c = 0 doit renvoyer le terminateur (off=%d len=%zu)", off, len);
			cr_assert(ft_strchr((char *)a + off, 256) == (char *)a + off + len,
				"c = 256 doit valoir 0 (off=%d len=%zu)", off, len);
		}
	}
}

/* Le premier octet et le dernier octet avant le '\0' sont bien testes. */
Test(strchr, premier_et_dernier_octet)
{
	unsigned char	a[BUF_SIZE];
	size_t			len;

	for (len = 1; len < MAX_LEN; len++)
	{
		fill_pattern(a, 'Z');
		a[len] = '\0';
		a[0] = 'Z';
		cr_assert(ft_strchr((char *)a, 'Z') == (char *)a,
			"premier octet rate (len=%zu)", len);
		a[0] = 'Y';
		a[len - 1] = 'Z';
		cr_assert(ft_strchr((char *)a, 'Z') == (char *)a + len - 1,
			"dernier octet rate (len=%zu)", len);
	}
}

/* La recherche s'arrete au '\0' : un c situe apres ne doit jamais etre */
/* renvoye, meme s'il est dans le meme mot de 8 octets que le terminateur. */
/* Et un c juste avant le '\0' doit etre trouve (c et '\0' dans le meme mot). */
Test(strchr, arret_au_terminateur)
{
	unsigned char	a[BUF_SIZE];
	size_t			len;
	int				off;

	for (off = 0; off < MAX_OFFSET; off++)
	{
		for (len = 0; len < MAX_LEN; len++)
		{
			fill_pattern(a, 'Q');
			a[off + len] = '\0';
			a[off + len + 1] = 'Q';
			a[off + len + 9] = 'Q';
			cr_assert(ft_strchr((char *)a + off, 'Q') == NULL,
				"c trouve apres le \\0 (off=%d len=%zu)", off, len);
			if (len == 0)
				continue ;
			a[off + len - 1] = 'Q';
			cr_assert(ft_strchr((char *)a + off, 'Q') == (char *)a + off + len - 1,
				"c juste avant le \\0 rate (off=%d len=%zu)", off, len);
		}
	}
}

/* Les octets >= 0x80 ne doivent pas etre traites comme des char signes. */
Test(strchr, octets_non_signes)
{
	unsigned char	a[] = {0x01, 0x7F, 0x80, 0xFE, 0xFF, 0x81, 0x00};
	char			*s;

	s = (char *)a;
	cr_expect(ft_strchr(s, 0x80) == s + 2, "0x80");
	cr_expect(ft_strchr(s, 0xFF) == s + 4, "0xFF");
	cr_expect(ft_strchr(s, -1) == s + 4, "-1 doit valoir 0xFF");
	cr_expect(ft_strchr(s, 0x180) == s + 2, "0x180 doit valoir 0x80");
	cr_expect(ft_strchr(s, 0x81) == s + 5, "0x81");
	cr_expect(ft_strchr(s, 256) == s + 6, "256 doit valoir 0 : le terminateur");
	cr_expect(ft_strchr(s, 0x82) == NULL, "0x82 absent : NULL attendu");
}

/* Ne doit jamais lire au-dela du '\0' : la chaine finit juste avant une page */
/* interdite, une lecture trop loin provoque un SIGSEGV. */
Test(strchr, pas_de_lecture_au_dela_du_terminateur)
{
	size_t			page = (size_t)sysconf(_SC_PAGESIZE);
	unsigned char	*m;
	char			*data;
	size_t			len;

	m = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE,
			MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	cr_assert(m != MAP_FAILED);
	cr_assert(mprotect(m + page, page, PROT_NONE) == 0);
	for (len = 1; len <= 64; len++)
	{
		data = (char *)m + page - len;
		memset(data, 'a', len - 1);
		data[len - 1] = '\0';
		cr_assert(ft_strchr(data, 'b') == NULL,
			"absent : doit renvoyer NULL (len=%zu)", len);
		cr_assert(ft_strchr(data, 0) == data + len - 1,
			"terminateur (len=%zu)", len);
		if (len < 2)
			continue ;
		data[len - 2] = 'b';
		cr_assert(ft_strchr(data, 'b') == data + len - 2,
			"dernier octet (len=%zu)", len);
	}
	munmap(m, 2 * page);
}

Test(strchr, gros_buffer)
{
	size_t			size = (1 << 20) + 64;
	unsigned char	*a = malloc(size);
	char			*s;

	cr_assert_not_null(a);
	memset(a, 0xAA, size);
	s = (char *)a + 3;
	s[1 << 20] = '\0';
	cr_expect(ft_strchr(s, 0x5A) == NULL, "absent : NULL attendu");
	cr_expect(ft_strchr(s, 0) == s + (1 << 20), "terminateur : mauvais retour");
	s[(1 << 20) - 1] = 0x5A;
	cr_expect(ft_strchr(s, 0x5A) == s + (1 << 20) - 1,
		"present en toute fin : mauvais retour");
	s[(1 << 20) + 1] = 0x5A;
	s[(1 << 20) - 1] = (char)0xAA;
	cr_expect(ft_strchr(s, 0x5A) == NULL,
		"c apres le terminateur : NULL attendu");
	free(a);
}

static double	bench(char *(*volatile f)(const char *, int), char *s)
{
	struct timespec	t0;
	struct timespec	t1;
	int				i;

	clock_gettime(CLOCK_MONOTONIC, &t0);
	i = 0;
	while (i < 2000)
	{
		f(s, 0x5A);
		i++;
	}
	clock_gettime(CLOCK_MONOTONIC, &t1);
	return ((t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9);
}

/* A titre indicatif : ne fait jamais echouer les tests. */
/* Pire cas : c est absent, il faut parcourir toute la chaine. */
Test(strchr, vitesse, .timeout = 60)
{
	size_t			n = 1 << 20;
	char			*p = malloc(n + 16);
	char			*(*volatile mine)(const char *, int) = ft_strchr;
	char			*(*volatile libc)(const char *, int) = strchr;

	cr_assert_not_null(p);
	memset(p, 0xAA, n + 16);
	p[n + 1] = '\0';
	cr_log_info("Vitesse (2000 x %zu octets, c absent)", n);
	cr_log_info("  ft_strchr : %.3f s", bench(mine, p + 1));
	cr_log_info("  strchr    : %.3f s", bench(libc, p + 1));
	free(p);
}