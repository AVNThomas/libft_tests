#define _POSIX_C_SOURCE 200809L
#define _DEFAULT_SOURCE

#include <criterion/criterion.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <sys/mman.h>
#include "../include/libft.h"

/*
** Compilation (exemple) :
**   gcc -O2 -Wall -Wextra test_strcmp.c ft_strcmp.c -lcriterion -o test_strcmp
**
** Tous les tests de signe comparent ft_strcmp a strcmp de la libc : seul le
** SIGNE est compare (le standard ne garantit pas la valeur exacte).
** Le test "valeur_difference" est facultatif : il verifie la convention 42
** (difference des unsigned char). Supprime-le si ton ft_strcmp ne la suit pas.
*/

#define BUFSZ 160

static char g_a[BUFSZ] __attribute__((aligned(64)));
static char g_b[BUFSZ] __attribute__((aligned(64)));

static int  sign(int v)
{
    return ((v > 0) - (v < 0));
}

/*
** On evite cr_assert_* dans les grosses boucles (chaque assertion reussie
** envoie un message au runner => tres lent). On ne declenche qu'en cas d'echec.
*/
#define CHECK(s1, s2, fmt, ...)                                              \
    do {                                                                     \
        int _got = sign(ft_strcmp((s1), (s2)));                              \
        int _exp = sign(strcmp((s1), (s2)));                                 \
        if (_got != _exp)                                                    \
            cr_assert_fail("got=%d exp=%d | " fmt, _got, _exp, ##__VA_ARGS__);\
    } while (0)

/* Verifie dans les deux sens (a,b) et (b,a). */
#define CHECK2(s1, s2, fmt, ...)                                             \
    do {                                                                     \
        CHECK((s1), (s2), fmt, ##__VA_ARGS__);                               \
        CHECK((s2), (s1), "(inverse) " fmt, ##__VA_ARGS__);                  \
    } while (0)

/* buf = pad partout, puis 'x' * len a partir de off, puis '\0'. */
static void build(char *buf, size_t off, size_t len, char pad)
{
    memset(buf, pad, BUFSZ);
    memset(buf + off, 'x', len);
    buf[off + len] = '\0';
}

/* ------------------------------------------------------------------ */
/*                           CAS SIMPLES                              */
/* ------------------------------------------------------------------ */

Test(ft_strcmp, cas_simples)
{
    cr_expect_eq(sign(ft_strcmp("", "")), 0);
    cr_expect_eq(sign(ft_strcmp("", "a")), -1);
    cr_expect_eq(sign(ft_strcmp("a", "")), 1);
    cr_expect_eq(sign(ft_strcmp("abc", "abc")), 0);
    cr_expect_eq(sign(ft_strcmp("abc", "abd")), -1);
    cr_expect_eq(sign(ft_strcmp("abd", "abc")), 1);
    cr_expect_eq(sign(ft_strcmp("abc", "ab")), 1);
    cr_expect_eq(sign(ft_strcmp("ab", "abc")), -1);
    cr_expect_eq(sign(ft_strcmp("hello world", "hello world")), 0);
    cr_expect_eq(sign(ft_strcmp("hello world", "hello worle")), -1);
}

Test(ft_strcmp, arret_au_nul)
{
    /* Ce qui suit le '\0' ne doit jamais etre compare. */
    cr_expect_eq(sign(ft_strcmp("abc\0def", "abc\0xyz")), 0);
    cr_expect_eq(sign(ft_strcmp("\0abc", "\0xyz")), 0);
    cr_expect_eq(sign(ft_strcmp("abcdefgh\0A", "abcdefgh\0B")), 0);
}

Test(ft_strcmp, unsigned_char)
{
    cr_expect_gt(ft_strcmp("\xff", "\x01"), 0);
    cr_expect_gt(ft_strcmp("\x80", "\x7f"), 0);
    cr_expect_gt(ft_strcmp("\xff", ""), 0);
    cr_expect_lt(ft_strcmp("a", "\xff"), 0);
    cr_expect_lt(ft_strcmp("\x7f", "\x80"), 0);
    cr_expect_gt(ft_strcmp("abcdefgh\xff", "abcdefgh\x01"), 0);
    cr_expect_lt(ft_strcmp("abcdefgh\x01", "abcdefgh\xff"), 0);
    cr_expect_eq(sign(ft_strcmp("\xff\xfe\x80", "\xff\xfe\x80")), 0);
}

/* Facultatif : convention 42 (difference des unsigned char). */
Test(ft_strcmp, valeur_difference)
{
    cr_expect_eq(ft_strcmp("a", "c"), -2);
    cr_expect_eq(ft_strcmp("c", "a"), 2);
    cr_expect_eq(ft_strcmp("abc", "ab"), 'c');
    cr_expect_eq(ft_strcmp("ab", "abc"), -'c');
    cr_expect_eq(ft_strcmp("\xff", "\x01"), 0xff - 0x01);
    cr_expect_eq(ft_strcmp("abcdefgh1", "abcdefgh7"), '1' - '7');
}

Test(ft_strcmp, grande_chaine)
{
    size_t  size = 1 << 20;
    char    *a = malloc(size + 1);
    char    *b = malloc(size + 1);

    cr_assert_not_null(a);
    cr_assert_not_null(b);
    memset(a, 'a', size);
    memset(b, 'a', size);
    a[size] = '\0';
    b[size] = '\0';
    cr_expect_eq(sign(ft_strcmp(a, b)), 0);
    b[size - 1] = 'b';
    cr_expect_eq(sign(ft_strcmp(a, b)), -1);
    cr_expect_eq(sign(ft_strcmp(b, a)), 1);
    b[size - 1] = 'a';
    b[size / 2] = 'b';
    cr_expect_eq(sign(ft_strcmp(a, b)), -1);
    free(a);
    free(b);
}

/* ------------------------------------------------------------------ */
/*                     DECALAGES (OFFSETS / ALIGNEMENT)               */
/* ------------------------------------------------------------------ */

/*
** Toutes les combinaisons d'alignement de s1 (0..15) et de s2 (0..15),
** pour toutes les longueurs 0..70 (traverse plusieurs mots de 8 octets).
** Apres le '\0', le padding est different entre les deux buffers : si
** ft_strcmp ne s'arrete pas au '\0', le test echoue.
*/
Test(ft_strcmp, offsets_chaines_egales, .timeout = 60)
{
    size_t  o1, o2, len;

    for (o1 = 0; o1 < 16; o1++)
        for (o2 = 0; o2 < 16; o2++)
            for (len = 0; len <= 70; len++)
            {
                build(g_a, o1, len, 'A');
                build(g_b, o2, len, 'B');
                CHECK2(g_a + o1, g_b + o2, "o1=%zu o2=%zu len=%zu",
                    o1, o2, len);
            }
}

/*
** Pour chaque (o1, o2, len) et chaque position pos de la difference :
**  - un octet plus grand
**  - un octet plus petit
**  - la chaine s2 tronquee a pos (un '\0' prematuré)
** Dans les deux sens.
*/
Test(ft_strcmp, offsets_difference_a_chaque_position, .timeout = 120)
{
    size_t  o1, o2, len, pos;

    for (o1 = 0; o1 < 16; o1++)
        for (o2 = 0; o2 < 16; o2++)
            for (len = 1; len <= 70; len++)
            {
                build(g_a, o1, len, 'A');
                build(g_b, o2, len, 'B');
                for (pos = 0; pos < len; pos++)
                {
                    g_b[o2 + pos] = 'y';
                    CHECK2(g_a + o1, g_b + o2,
                        "plus grand o1=%zu o2=%zu len=%zu pos=%zu",
                        o1, o2, len, pos);
                    g_b[o2 + pos] = 'w';
                    CHECK2(g_a + o1, g_b + o2,
                        "plus petit o1=%zu o2=%zu len=%zu pos=%zu",
                        o1, o2, len, pos);
                    g_b[o2 + pos] = '\0';
                    CHECK2(g_a + o1, g_b + o2,
                        "tronque o1=%zu o2=%zu len=%zu pos=%zu",
                        o1, o2, len, pos);
                    g_b[o2 + pos] = 'x';
                }
            }
}

/*
** Meme idee avec des octets "a risque" pour le SWAR (bit de poids fort,
** 0x01, 0x7f, 0x80, 0xff...) : faux positifs du haszero, propagation de
** retenue, comparaison signee vs non signee, etc.
*/
Test(ft_strcmp, offsets_octets_speciaux, .timeout = 120)
{
    static const unsigned char  sp[] = {0x01, 0x7f, 0x80, 0x81, 0xfe, 0xff};
    size_t  n = sizeof(sp);
    size_t  o1, o2, len, pos, i, j;

    for (o1 = 0; o1 < 16; o1++)
        for (o2 = 0; o2 < 16; o2 += 3)
            for (len = 1; len <= 40; len++)
                for (pos = 0; pos < len; pos++)
                    for (i = 0; i < n; i++)
                        for (j = 0; j < n; j++)
                        {
                            build(g_a, o1, len, 'A');
                            build(g_b, o2, len, 'B');
                            memset(g_a + o1, sp[i], len);
                            memset(g_b + o2, sp[i], len);
                            g_b[o2 + pos] = (char)sp[j];
                            CHECK2(g_a + o1, g_b + o2,
                                "o1=%zu o2=%zu len=%zu pos=%zu a=%02x b=%02x",
                                o1, o2, len, pos, sp[i], sp[j]);
                        }
}

/*
** Exhaustif : toutes les paires (c1, c2) de 0 a 255 a chaque position
** 0..17 (donc dans tous les octets du 1er, 2e et 3e mot), avec tous les
** alignements 0..7 pour s1 et s2.
*/
Test(ft_strcmp, exhaustif_paires_d_octets, .timeout = 300)
{
    size_t  o1, o2, pos;
    int     c1, c2;

    for (o1 = 0; o1 < 8; o1++)
        for (o2 = 0; o2 < 8; o2++)
            for (pos = 0; pos < 18; pos++)
            {
                memset(g_a, 'Q', BUFSZ);
                memset(g_b, 'R', BUFSZ);
                memset(g_a + o1, 'k', pos);
                memset(g_b + o2, 'k', pos);
                g_a[o1 + pos + 1] = 'z';
                g_a[o1 + pos + 2] = '\0';
                g_b[o2 + pos + 1] = 'z';
                g_b[o2 + pos + 2] = '\0';
                for (c1 = 0; c1 < 256; c1++)
                {
                    g_a[o1 + pos] = (char)c1;
                    for (c2 = 0; c2 < 256; c2++)
                    {
                        g_b[o2 + pos] = (char)c2;
                        CHECK(g_a + o1, g_b + o2,
                            "o1=%zu o2=%zu pos=%zu c1=%02x c2=%02x",
                            o1, o2, pos, c1, c2);
                    }
                }
            }
}

/*
** Fuzz deterministe (graine fixe) : alphabet pieges, longueurs et
** alignements aleatoires, mutation / troncature aleatoire.
*/
Test(ft_strcmp, fuzz_aleatoire, .timeout = 120)
{
    static const unsigned char  alpha[] = {
        0x01, 0x02, 0x7e, 0x7f, 0x80, 0x81, 0xfe, 0xff, 'a', 'b', 'z', ' '};
    size_t  n = sizeof(alpha);
    size_t  it, i, len, o1, o2, m;

    srand(42);
    for (it = 0; it < 500000; it++)
    {
        memset(g_a, 'Q', BUFSZ);
        memset(g_b, 'R', BUFSZ);
        o1 = (size_t)rand() % 16;
        o2 = (size_t)rand() % 16;
        len = (size_t)rand() % 70;
        for (i = 0; i < len; i++)
        {
            g_a[o1 + i] = (char)alpha[(size_t)rand() % n];
            g_b[o2 + i] = g_a[o1 + i];
        }
        g_a[o1 + len] = '\0';
        g_b[o2 + len] = '\0';
        if (rand() % 4 != 0)
        {
            m = (size_t)rand() % (len + 1);
            if (rand() % 3 == 0)
                g_b[o2 + m] = '\0';
            else
                g_b[o2 + m] = (char)alpha[(size_t)rand() % n];
        }
        CHECK2(g_a + o1, g_b + o2, "it=%zu o1=%zu o2=%zu len=%zu",
            it, o1, o2, len);
    }
}

/* ------------------------------------------------------------------ */
/*                  LECTURES HORS DE LA CHAINE (PAGE GUARD)           */
/* ------------------------------------------------------------------ */

/*
** La chaine se termine pile avant une page PROT_NONE. Un SWAR correct qui
** lit des mots ALIGNES ne depasse jamais la page ; un SWAR qui lit 8 octets
** non alignes au-dela du '\0' fait un segfault (Criterion le signale comme
** un crash). Les deux chaines ont la meme longueur donc le meme alignement
** de fin.
*/
Test(ft_strcmp, pas_de_lecture_apres_le_nul, .timeout = 60)
{
    long    pg = sysconf(_SC_PAGESIZE);
    char    *m1;
    char    *m2;
    char    *s1;
    char    *s2;
    size_t  len, pos;

    m1 = mmap(NULL, 2 * pg, PROT_READ | PROT_WRITE,
            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    m2 = mmap(NULL, 2 * pg, PROT_READ | PROT_WRITE,
            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    cr_assert_neq(m1, MAP_FAILED);
    cr_assert_neq(m2, MAP_FAILED);
    cr_assert_eq(mprotect(m1 + pg, pg, PROT_NONE), 0);
    cr_assert_eq(mprotect(m2 + pg, pg, PROT_NONE), 0);
    for (len = 0; len <= 100; len++)
    {
        s1 = m1 + pg - (len + 1);
        s2 = m2 + pg - (len + 1);
        memset(s1, 'x', len);
        memset(s2, 'x', len);
        s1[len] = '\0';
        s2[len] = '\0';
        CHECK2(s1, s2, "egales len=%zu", len);
        for (pos = 0; pos < len; pos++)
        {
            s2[pos] = 'y';
            CHECK2(s1, s2, "plus grand len=%zu pos=%zu", len, pos);
            s2[pos] = 'w';
            CHECK2(s1, s2, "plus petit len=%zu pos=%zu", len, pos);
            s2[pos] = 'x';
        }
    }
    munmap(m1, 2 * pg);
    munmap(m2, 2 * pg);
}

/* ------------------------------------------------------------------ */
/*                              BENCHMARK                             */
/* ------------------------------------------------------------------ */

typedef int (*cmp_fn)(const char *, const char *);

static volatile int g_sink;

static int  naive_strcmp(const char *a, const char *b)
{
    while (*a && *a == *b)
    {
        a++;
        b++;
    }
    return ((unsigned char)*a - (unsigned char)*b);
}

static double   now(void)
{
    struct timespec t;

    clock_gettime(CLOCK_MONOTONIC, &t);
    return ((double)t.tv_sec + (double)t.tv_nsec / 1e9);
}

/* Meilleur temps (en ns par appel) sur `reps` mesures de `iters` appels. */
__attribute__((noinline))
static double   bench_fn(cmp_fn volatile f, const char *a, const char *b,
                    size_t iters, int reps)
{
    double  best = 1e30;
    double  t0;
    double  dt;
    size_t  i;
    int     r;
    int     acc;

    acc = 0;
    for (i = 0; i < 100; i++)
        acc += f(a, b);
    for (r = 0; r < reps; r++)
    {
        t0 = now();
        for (i = 0; i < iters; i++)
            acc += f(a, b);
        dt = now() - t0;
        if (dt < best)
            best = dt;
    }
    g_sink = acc;
    return (best / (double)iters * 1e9);
}

static void run_case(size_t size, size_t o1, size_t o2)
{
    size_t  cap = ((size + 64 + 63) / 64) * 64 + 64;
    char    *ra = NULL;
    char    *rb = NULL;
    size_t  iters = ((size_t)16 << 20) / (size + 1);
    double  t_ft;
    double  t_libc;
    double  t_naive;

    if (iters < 16)
        iters = 16;
    cr_assert_eq(posix_memalign((void **)&ra, 64, cap), 0);
    cr_assert_eq(posix_memalign((void **)&rb, 64, cap), 0);
    memset(ra, 'x', cap);
    memset(rb, 'x', cap);
    ra[o1 + size] = '\0';
    rb[o2 + size] = '\0';
    /* Chaines egales = pire cas (il faut parcourir toute la chaine). */
    t_ft = bench_fn(ft_strcmp, ra + o1, rb + o2, iters, 5);
    t_libc = bench_fn(strcmp, ra + o1, rb + o2, iters, 5);
    t_naive = bench_fn(naive_strcmp, ra + o1, rb + o2, iters, 3);
    cr_log_info("%8zu  %zu/%zu | ft %9.1f ns %6.2f GB/s | libc %9.1f ns "
        "%6.2f GB/s | naive %9.1f ns %5.2f GB/s | libc/ft = %.2f",
        size, o1, o2,
        t_ft, (double)size / t_ft,
        t_libc, (double)size / t_libc,
        t_naive, (double)size / t_naive,
        t_libc / t_ft);
    free(ra);
    free(rb);
}

/*
** A titre indicatif : ne fait jamais echouer le test (sauf crash).
** Colonnes : taille | alignement s1/s2 | temps par appel et debit.
** "libc/ft" > 1 => ton ft_strcmp est plus rapide que la libc.
** Pense a compiler en -O2 pour des resultats representatifs.
*/
Test(ft_strcmp, benchmark, .timeout = 600)
{
    static const size_t sizes[] = {
        1, 7, 8, 15, 16, 31, 64, 255, 1024, 4096, 1 << 16, 1 << 20};
    static const size_t al[][2] = {{0, 0}, {3, 3}, {1, 5}};
    size_t  i, j;

    cr_log_info("Benchmark ft_strcmp (chaines egales = pire cas)");
    cr_log_info("%8s  %3s | %s", "taille", "o/o", "resultats");
    for (i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
        for (j = 0; j < sizeof(al) / sizeof(al[0]); j++)
            run_case(sizes[i], al[j][0], al[j][1]);
}