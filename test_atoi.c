#define _POSIX_C_SOURCE 200809L
#include <criterion/criterion.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int ft_atoi(const char *str);

/* cr_expect continue apres un echec et affiche la chaine fautive */
#define CHECK(s) do { \
	int got = ft_atoi(s); \
	int want = atoi(s); \
	cr_expect_eq(got, want, "\"%s\" : ft_atoi=%d, atoi=%d", s, got, want); \
} while (0)

/* BASIC */

Test(ft_atoi, positive)
{
	CHECK("42");
	CHECK("123456");
	CHECK("+42");
}

Test(ft_atoi, negative)
{
	CHECK("-42");
	CHECK("-123456");
	CHECK("-1");
}

Test(ft_atoi, zero)
{
	CHECK("0");
	CHECK("-0");
	CHECK("+0");
}

/* WHITESPACES */

Test(ft_atoi, whitespaces)
{
	CHECK(" 42");
	CHECK("   -42");
	CHECK("\t42");
	CHECK("\n42");
	CHECK("\v42");
	CHECK("\f42");
	CHECK("\r42");
}

Test(ft_atoi, whitespaces_combined)
{
	CHECK(" \t\n\v\f\r42");
	CHECK(" \t\n\v\f\r-42");
	CHECK("   ");
	CHECK("\t\n\v\f\r");
}

/* Ne sont PAS des espaces pour atoi */
Test(ft_atoi, not_whitespaces)
{
	CHECK("\a42");
	CHECK("\b42");
	CHECK("\01642");
	CHECK("\03342");
	CHECK("\17742");
	CHECK("\20042");
	CHECK("\24042");
}

/* SIGNS */

Test(ft_atoi, signs)
{
	CHECK("++42");
	CHECK("--42");
	CHECK("+-42");
	CHECK("-+42");
	CHECK("+");
	CHECK("-");
}

Test(ft_atoi, sign_then_garbage)
{
	CHECK("+ 42");
	CHECK("-\t42");
	CHECK("-\n42");
	CHECK("+abc");
	CHECK("-abc");
	CHECK("  +");
	CHECK("  -");
	CHECK("42-");
	CHECK("-  0");
}

/* INVALID INPUT */

Test(ft_atoi, invalid_strings)
{
	CHECK("");
	CHECK("abc");
	CHECK("!@#$");
	CHECK("abc42");
	CHECK(".42");
}

/* '/' et ':' encadrent les chiffres dans la table ASCII */
Test(ft_atoi, digit_boundaries)
{
	CHECK("/42");
	CHECK(":42");
	CHECK("42/");
	CHECK("42:");
	CHECK("4/2");
	CHECK("4:2");
}

/* NON NUMERIC AFTER NUMBER */

Test(ft_atoi, trailing_characters)
{
	CHECK("42abc");
	CHECK("-42abc");
	CHECK("+123xyz");
	CHECK("123hello456");
	CHECK("3.14");
	CHECK("1e5");
	CHECK("0x1A");
	CHECK("1,000");
}

Test(ft_atoi, whitespaces_inside)
{
	CHECK("12 34");
	CHECK("12\t34");
	CHECK("12\n34");
}

Test(ft_atoi, mixed_input)
{
	CHECK("  -42abc");
	CHECK("\t+123xyz");
	CHECK("   abc123");
}

/* La lecture doit s'arreter au premier '\\0' */
Test(ft_atoi, embedded_nul)
{
	CHECK("12\000" "34");
	CHECK("\000" "42");
}

/* INT LIMITS */

Test(ft_atoi, int_limits)
{
	CHECK("2147483647");
	CHECK("-2147483648");
	CHECK("2147483646");
	CHECK("-2147483647");
	CHECK("+2147483647");
}

/* LONG NUMBERS */

Test(ft_atoi, long_numbers)
{
	CHECK("00042");
	CHECK("-00042");
	CHECK("999999999");
	CHECK("000000000000000000000000000042");
	CHECK("-000000000000000000000000002147483648");
	CHECK("0000000000000000000000000000");
}

/* OVERFLOW */
/*
 * Overflow is undefined behavior according to the C standard.
 * These tests only compare with the local libc implementation.
 */

Test(ft_atoi, overflow)
{
	CHECK("2147483648");
	CHECK("-2147483649");
	CHECK("999999999999999999");
	CHECK("4294967295");
	CHECK("4294967296");
	CHECK("-4294967296");
	CHECK("9999999999");
}

Test(ft_atoi, long_overflow)
{
	CHECK("9223372036854775806");
	CHECK("9223372036854775807");
	CHECK("9223372036854775808");
	CHECK("-9223372036854775807");
	CHECK("-9223372036854775808");
	CHECK("-9223372036854775809");
	CHECK("18446744073709551616");
	CHECK("9999999999999999999999999999");
	CHECK("-9999999999999999999999999999");
	CHECK("99999999999999999999abc");
}

Test(ft_atoi, special_cases)
{
	CHECK("42 ");
	CHECK("42+10");
	CHECK("42-10");
	CHECK("  - 42");
}

/* FUZZ : chaines aleatoires, graine fixe pour pouvoir reproduire */

Test(ft_atoi, random_strings)
{
	const char	charset[] = " \t\n+-0123456789012345678901234567890123456789a.";
	char		s[32];

	srand(42);
	for (int n = 0; n < 100000; n++)
	{
		int len = rand() % 31;
		for (int i = 0; i < len; i++)
			s[i] = charset[rand() % (sizeof(charset) - 1)];
		s[len] = '\0';
		int got = ft_atoi(s);
		int want = atoi(s);
		cr_assert_eq(got, want, "\"%s\" : ft_atoi=%d, atoi=%d", s, got, want);
	}
}

/* BENCHMARK */

#define ITERATIONS 5000000

/* volatile : empeche le compilateur de supprimer ou deplacer les appels */
static double	bench(int (*volatile f)(const char *), const char *s)
{
	struct timespec	start;
	struct timespec	end;
	volatile int	sink;

	clock_gettime(CLOCK_MONOTONIC, &start);
	for (int i = 0; i < ITERATIONS; i++)
		sink = f(s);
	clock_gettime(CLOCK_MONOTONIC, &end);
	(void)sink;
	return (((end.tv_sec - start.tv_sec) * 1e9
			+ (end.tv_nsec - start.tv_nsec)) / ITERATIONS);
}

Test(ft_atoi, benchmark)
{
	const char	*names[] = {"court", "int max", "negatif", "espaces", "overflow"};
	const char	*inputs[] = {"42", "2147483647", "-2147483648",
		" \t\n\v\f\r   42", "9999999999999999999999999999"};

	fprintf(stderr, "\n%-10s %12s %12s %8s\n", "cas", "ft_atoi", "atoi", "ratio");
	for (int i = 0; i < 5; i++)
	{
		double mine = bench(ft_atoi, inputs[i]);
		double libc = bench(atoi, inputs[i]);
		fprintf(stderr, "%-10s %9.2f ns %9.2f ns %7.2fx\n",
			names[i], mine, libc, mine / libc);
	}
}