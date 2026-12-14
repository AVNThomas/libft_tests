#include <criterion/criterion.h>
#include <ctype.h>
#include "../include/libft.h"

/* On compare avec la libc de EOF (-1) a 255. */

#define TEST_IS(name, ref) \
	Test(name, toutes_les_valeurs) \
	{ \
		for (int c = -1; c <= 255; c++) \
			cr_expect_eq(!!ft_##name(c), !!(ref), "c = %d", c); \
	}

TEST_IS(isalpha, isalpha(c))
TEST_IS(isdigit, isdigit(c))
TEST_IS(isalnum, isalnum(c))
TEST_IS(isascii, c >= 0 && c <= 127)
TEST_IS(isprint, isprint(c))