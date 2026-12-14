#define _POSIX_C_SOURCE 200809L

#include <criterion/criterion.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "../include/libft.h"

Test(strlen, cas_simples)
{
	cr_expect_eq(ft_strlen(""), 0);
	cr_expect_eq(ft_strlen("a"), 1);
	cr_expect_eq(ft_strlen("hello world"), 11);
	cr_expect_eq(ft_strlen("abc\0def"), 3);
	cr_expect_eq(ft_strlen("\xff\xfe"), 2);
}

Test(strlen, offsets_et_longueurs)
{
	char	buf[160];
	size_t	off;
	size_t	len;

	for (off = 0; off < 16; off++)
	{
		for (len = 0; len <= 70; len++)
		{
			memset(buf, 'x', sizeof(buf));
			buf[off + len] = '\0';
			cr_assert_eq(ft_strlen(buf + off), len,
				"off=%zu len=%zu", off, len);
		}
	}
}

Test(strlen, grande_chaine)
{
	size_t	size = 1 << 20;
	char	*s = malloc(size + 1);

	cr_assert_not_null(s);
	memset(s, 'a', size);
	s[size] = '\0';
	cr_expect_eq(ft_strlen(s), size);
	free(s);
}

static double	bench(size_t	(*f)(const char *str),
					char *p)
{
	struct timespec	t0;
	struct timespec	t1;
	int				i;

	clock_gettime(CLOCK_MONOTONIC, &t0);
	i = 0;
	while (i < 2000)
	{
		f(p);
		i++;
	}
	clock_gettime(CLOCK_MONOTONIC, &t1);
	return ((t1.tv_sec - t0.tv_sec) + (t1.tv_nsec - t0.tv_nsec) / 1e9);
}

/* A titre indicatif : ne fait jamais echouer les tests. */
Test(memset, vitesse, .timeout = 60)
{
	size_t			n = 1 << 20;
	char	*p = malloc(n + 16);
	size_t	(*mine)(const char *str) = ft_strlen;
	size_t	(*libc)(const char *str) = strlen;

	cr_assert_not_null(p);
	memset(p, 0, n + 16);
	memset(p, 'a', n);
	cr_log_info("Vitesse (2000 x %zu octets)", n);
	cr_log_info("  ft_strlen : %.3f s", bench(mine, p));
	cr_log_info("  strlen    : %.3f s", bench(libc, p));
	free(p);
}