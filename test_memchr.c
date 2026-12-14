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
#define MAX_N 70

/* Remplit buf avec un motif, sans jamais produire l'octet (unsigned char)c. */
static void	fill_pattern(unsigned char *buf, int c)
{
	unsigned char	target;
	int				i;

	target = (unsigned char)c;
	i = 0;
	while (i < BUF_SIZE)
	{
		buf[i] = (unsigned char)(0xAA ^ (i * 7));
		if (buf[i] == target)
			buf[i] = target ^ 0x01;
		i++;
	}
}

/* Tous les decalages, toutes les tailles, toutes les positions de c. */
/* pos = -1 : c absent. pos >= n : c present mais hors de la zone. */
/* Un second c est place apres le premier : il faut renvoyer le premier. */
/* Le test s'arrete au premier echec et affiche off, n, pos et c. */
Test(memchr, offsets_tailles_et_positions)
{
	int				values[] = {0, 0x41, 0xFF, 0x80, 0x1FF, -1, 0x142, 256};
	unsigned char	a[BUF_SIZE];
	void			*mine;
	void			*ref;
	size_t			v;
	size_t			n;
	int				off;
	int				pos;

	for (v = 0; v < sizeof(values) / sizeof(values[0]); v++)
	{
		for (off = 0; off < MAX_OFFSET; off++)
		{
			for (n = 0; n < MAX_N; n++)
			{
				for (pos = -1; pos < (int)n + 3; pos++)
				{
					fill_pattern(a, values[v]);
					if (pos >= 0)
					{
						a[off + pos] = (unsigned char)values[v];
						a[off + pos + 5] = (unsigned char)values[v];
					}
					mine = ft_memchr(a + off, values[v], n);
					ref = memchr(a + off, values[v], n);
					cr_assert(mine == ref,
						"retour different de memchr (off=%d n=%zu pos=%d c=%d)",
						off, n, pos, values[v]);
				}
			}
		}
	}
}

Test(memchr, n_nul)
{
	unsigned char	a[8];

	memset(a, 'x', sizeof(a));
	cr_expect(ft_memchr(a, 'x', 0) == NULL, "n = 0 doit renvoyer NULL");
	cr_expect(ft_memchr(NULL, 'x', 0) == NULL, "n = 0 ne doit pas lire le pointeur");
}

/* Le premier octet et le dernier octet de la zone sont bien testes. */
Test(memchr, premier_et_dernier_octet)
{
	unsigned char	a[BUF_SIZE];
	size_t			n;

	for (n = 1; n < MAX_N; n++)
	{
		fill_pattern(a, 'Z');
		a[0] = 'Z';
		cr_assert(ft_memchr(a, 'Z', n) == a, "premier octet rate (n=%zu)", n);
		a[0] = 'Y';
		a[n - 1] = 'Z';
		cr_assert(ft_memchr(a, 'Z', n) == a + n - 1,
			"dernier octet rate (n=%zu)", n);
	}
}

/* Les octets >= 0x80 ne doivent pas etre traites comme des char signes. */
Test(memchr, octets_non_signes)
{
	unsigned char	a[] = {0x01, 0x7F, 0x80, 0xFE, 0xFF, 0x00, 0x80};

	cr_expect(ft_memchr(a, 0x80, sizeof(a)) == a + 2, "0x80");
	cr_expect(ft_memchr(a, 0xFF, sizeof(a)) == a + 4, "0xFF");
	cr_expect(ft_memchr(a, -1, sizeof(a)) == a + 4, "-1 doit valoir 0xFF");
	cr_expect(ft_memchr(a, 0x180, sizeof(a)) == a + 2, "0x180 doit valoir 0x80");
	cr_expect(ft_memchr(a, 256, sizeof(a)) == a + 5, "256 doit valoir 0");
}

/* Les octets nuls ne terminent pas la recherche (contrairement a strchr). */
Test(memchr, octets_nuls_au_milieu)
{
	unsigned char	a[] = {'a', 0, 'b', 0, 'c'};

	cr_expect(ft_memchr(a, 'c', sizeof(a)) == a + 4, "doit depasser les \\0");
	cr_expect(ft_memchr(a, 0, sizeof(a)) == a + 1, "doit trouver le premier \\0");
}

/* Ne doit jamais lire au-dela de n : la zone finit juste avant une page */
/* interdite, une lecture trop loin provoque un SIGSEGV. */
Test(memchr, pas_de_lecture_au_dela_de_n)
{
	size_t			page = (size_t)sysconf(_SC_PAGESIZE);
	unsigned char	*m;
	unsigned char	*data;
	size_t			len;

	m = mmap(NULL, 2 * page, PROT_READ | PROT_WRITE,
			MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	cr_assert(m != MAP_FAILED);
	cr_assert(mprotect(m + page, page, PROT_NONE) == 0);
	for (len = 1; len <= 64; len++)
	{
		data = m + page - len;
		memset(data, 'a', len);
		cr_assert(ft_memchr(data, 'b', len) == NULL,
			"absent : doit renvoyer NULL (len=%zu)", len);
		data[len - 1] = 'b';
		cr_assert(ft_memchr(data, 'b', len) == data + len - 1,
			"dernier octet (len=%zu)", len);
	}
	munmap(m, 2 * page);
}

Test(memchr, gros_buffer)
{
	size_t			size = (1 << 20) + 64;
	unsigned char	*a = malloc(size);

	cr_assert_not_null(a);
	memset(a, 0xAA, size);
	cr_expect(ft_memchr(a + 3, 0x5A, 1 << 20) == NULL, "absent : NULL attendu");
	a[3 + (1 << 20) - 1] = 0x5A;
	cr_expect(ft_memchr(a + 3, 0x5A, 1 << 20) == a + 3 + (1 << 20) - 1,
		"present en toute fin : mauvais retour");
	a[3 + (1 << 20)] = 0x5A;
	a[3 + (1 << 20) - 1] = 0xAA;
	cr_expect(ft_memchr(a + 3, 0x5A, 1 << 20) == NULL,
		"c juste apres la zone : NULL attendu");
	free(a);
}

static double	bench(void *(*volatile f)(const void *, int, size_t),
					unsigned char *p, size_t n)
{
	struct timespec	t0;
	struct timespec	t1;
	int				i;

	clock_gettime(CLOCK_MONOTONIC, &t0);
	i = 0;
	while (i < 2000)
	{
		f(p, 0x5A, n);
		i++;
	}
	clock_gettime(CLOCK_MONOTONIC, &t1);
	return ((t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9);
}

/* A titre indicatif : ne fait jamais echouer les tests. */
/* Pire cas : c est absent, il faut parcourir tout le buffer. */
Test(memchr, vitesse, .timeout = 60)
{
	size_t			n = 1 << 20;
	unsigned char	*p = malloc(n + 16);
	void			*(*volatile mine)(const void *, int, size_t) = ft_memchr;
	void			*(*volatile libc)(const void *, int, size_t) = memchr;

	cr_assert_not_null(p);
	memset(p, 0xAA, n + 16);
	cr_log_info("Vitesse (2000 x %zu octets, c absent)", n);
	cr_log_info("  ft_memchr : %.3f s", bench(mine, p + 1, n));
	cr_log_info("  memchr    : %.3f s", bench(libc, p + 1, n));
	free(p);
}