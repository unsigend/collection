/* Tests for skiplist (ordered skip list). */

#include <errno.h>
#include <skiplist.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <utest.h>


static void *ip(intptr_t x) { return (void *)x; }

static int intptr_cmp(const void *a, const void *b)
{
    uintptr_t x = (uintptr_t)a;
    uintptr_t y = (uintptr_t)b;

    return (x > y) - (x < y);
}

static struct skiplist_fns intptr_fns(void)
{
    struct skiplist_fns fns;

    memset(&fns, 0, sizeof(fns));
    fns.cmp = intptr_cmp;
    return fns;
}

static int str_cmp(const void *a, const void *b) { return strcmp(a, b); }

static void *str_dup(const void *key) { return strdup(key); }

static void str_free(void *p) { free(p); }

static void *int_dup(const void *val)
{
    int *n = malloc(sizeof(*n));

    if (n)
        *n = *(const int *)val;
    return n;
}

static void int_free(void *p) { free(p); }

static struct skiplist_fns str_int_fns(void)
{
    struct skiplist_fns fns;

    memset(&fns, 0, sizeof(fns));
    fns.cmp     = str_cmp;
    fns.keydup  = str_dup;
    fns.keyfree = str_free;
    fns.valdup  = (void *(*)(const void *))int_dup;
    fns.valfree = int_free;
    return fns;
}

static char *kdup(const char *s) { return strdup(s); }

static int *vdup(int x)
{
    int *p = malloc(sizeof(*p));

    if (p)
        *p = x;
    return p;
}


UTEST_CASE(skiplist_len)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_UINT(skiplist_len(&s), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(10)), 0);
    EXPECT_EQ_UINT(skiplist_len(&s), 1);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(2), ip(20)), 0);
    EXPECT_EQ_UINT(skiplist_len(&s), 2);
    EXPECT_EQ_INT(skiplist_del(&s, ip(1)), 0);
    EXPECT_EQ_UINT(skiplist_len(&s), 1);
    skiplist_free(&s);
}

UTEST_CASE(skiplist_empty)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_TRUE(skiplist_empty(&s));
    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(1)), 0);
    EXPECT_FALSE(skiplist_empty(&s));
    EXPECT_EQ_INT(skiplist_del(&s, ip(1)), 0);
    EXPECT_TRUE(skiplist_empty(&s));
    skiplist_free(&s);
}

UTEST_CASE(skiplist_free_null)
{
    struct skiplist *p = NULL;

    skiplist_free(p);
    EXPECT_NULL(p);
}

UTEST_CASE(skiplist_clear)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(1)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(2), ip(2)), 0);
    skiplist_clear(&s);
    EXPECT_TRUE(skiplist_empty(&s));
    EXPECT_FALSE(skiplist_has(&s, ip(1)));
    EXPECT_EQ_INT(skiplist_ins(&s, ip(3), ip(3)), 0);
    EXPECT_EQ_UINT(skiplist_len(&s), 1);
    skiplist_free(&s);
}

UTEST_CASE(skiplist_init_null_fns)
{
    struct skiplist s;

    EXPECT_EQ_INT(skiplist_init(&s, NULL), 0);
    skiplist_setcmp(&s, intptr_cmp);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(2)), 0);
    EXPECT_TRUE(skiplist_has(&s, ip(1)));
    skiplist_free(&s);
}


UTEST_CASE(skiplist_has_get)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;
    void *val = NULL;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_FALSE(skiplist_has(&s, ip(1)));
    EXPECT_EQ_INT(skiplist_get(&s, ip(1), &val), -ENOENT);

    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(100)), 0);
    EXPECT_TRUE(skiplist_has(&s, ip(1)));
    EXPECT_EQ_INT(skiplist_get(&s, ip(1), &val), 0);
    EXPECT_EQ_PTR(val, ip(100));
    EXPECT_FALSE(skiplist_has(&s, ip(2)));
    skiplist_free(&s);
}

UTEST_CASE(skiplist_getn)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;
    struct skiplist_node *node = NULL;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_getn(&s, ip(1), &node), -ENOENT);
    EXPECT_NULL(node);

    EXPECT_EQ_INT(skiplist_ins(&s, ip(7), ip(70)), 0);
    EXPECT_EQ_INT(skiplist_getn(&s, ip(7), &node), 0);
    EXPECT_NOTNULL(node);
    EXPECT_EQ_PTR(skiplist_key(node), ip(7));
    EXPECT_EQ_PTR(skiplist_val(node), ip(70));
    skiplist_free(&s);
}


UTEST_CASE(skiplist_ins_overwrite)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;
    void *val = NULL;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(10)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(99)), 0);
    EXPECT_EQ_UINT(skiplist_len(&s), 1);
    EXPECT_EQ_INT(skiplist_get(&s, ip(1), &val), 0);
    EXPECT_EQ_PTR(val, ip(99));
    skiplist_free(&s);
}

UTEST_CASE(skiplist_ins_sorted_order)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;
    struct skiplist_iter it;
    intptr_t prev, cur;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    /* insert out of order */
    EXPECT_EQ_INT(skiplist_ins(&s, ip(5), ip(0)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(0)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(3), ip(0)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(4), ip(0)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(2), ip(0)), 0);

    prev = 0;
    for (skiplist_iter_init(&it, &s); !skiplist_iter_done(&it);
         skiplist_iter_next(&it)) {
        cur = (intptr_t)skiplist_key(skiplist_iter_node(&it));
        EXPECT_GT_INT((int)cur, (int)prev);
        prev = cur;
    }
    EXPECT_EQ_UINT(skiplist_len(&s), 5);
    skiplist_free(&s);
}


UTEST_CASE(skiplist_del)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_del(&s, ip(1)), -ENOENT);

    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(10)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(2), ip(20)), 0);
    EXPECT_EQ_INT(skiplist_del(&s, ip(1)), 0);
    EXPECT_FALSE(skiplist_has(&s, ip(1)));
    EXPECT_TRUE(skiplist_has(&s, ip(2)));
    EXPECT_EQ_UINT(skiplist_len(&s), 1);

    EXPECT_EQ_INT(skiplist_del(&s, ip(2)), 0);
    EXPECT_TRUE(skiplist_empty(&s));
    skiplist_free(&s);
}

UTEST_CASE(skiplist_deln)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;
    struct skiplist_node *node = NULL;
    struct skiplist_pair pair;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(10)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(2), ip(20)), 0);
    EXPECT_EQ_INT(skiplist_getn(&s, ip(1), &node), 0);

    memset(&pair, 0, sizeof(pair));
    EXPECT_EQ_INT(skiplist_deln(&s, node, &pair), 0);
    EXPECT_EQ_PTR(pair.key, ip(1));
    EXPECT_EQ_PTR(pair.val, ip(10));
    EXPECT_FALSE(skiplist_has(&s, ip(1)));
    EXPECT_TRUE(skiplist_has(&s, ip(2)));
    EXPECT_EQ_UINT(skiplist_len(&s), 1);

    EXPECT_EQ_INT(skiplist_getn(&s, ip(2), &node), 0);
    EXPECT_EQ_INT(skiplist_deln(&s, node, NULL), 0);
    EXPECT_TRUE(skiplist_empty(&s));
    skiplist_free(&s);
}

UTEST_CASE(skiplist_deln_missing)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;
    struct skiplist_node orphan;

    memset(&orphan, 0, sizeof(orphan));
    skiplist_key(&orphan) = ip(99);
    skiplist_val(&orphan) = ip(1);

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(10)), 0);
    EXPECT_EQ_INT(skiplist_deln(&s, &orphan, NULL), -ENOENT);
    EXPECT_TRUE(skiplist_has(&s, ip(1)));
    skiplist_free(&s);
}


UTEST_CASE(skiplist_iter_empty)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;
    struct skiplist_iter it;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    skiplist_iter_init(&it, &s);
    EXPECT_TRUE(skiplist_iter_done(&it));
    EXPECT_NULL(skiplist_iter_node(&it));
    EXPECT_NULL(skiplist_iter_get(&it));
    skiplist_iter_next(&it);
    EXPECT_TRUE(skiplist_iter_done(&it));
    skiplist_free(&s);
}

UTEST_CASE(skiplist_iter_visit_all)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;
    struct skiplist_iter it;
    int seen[32];
    int n = 0;
    intptr_t i;

    memset(seen, 0, sizeof(seen));
    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    for (i = 0; i < 32; i++)
        EXPECT_EQ_INT(skiplist_ins(&s, ip(i), ip(i + 100)), 0);

    for (skiplist_iter_init(&it, &s); !skiplist_iter_done(&it);
         skiplist_iter_next(&it)) {
        struct skiplist_pair *p = skiplist_iter_get(&it);
        intptr_t k;

        EXPECT_NOTNULL(p);
        EXPECT_EQ_PTR(skiplist_iter_node(&it)->pair.key, p->key);
        k = (intptr_t)p->key;
        EXPECT_GE_INT((int)k, 0);
        EXPECT_LT_INT((int)k, 32);
        EXPECT_EQ_PTR(p->val, ip(k + 100));
        seen[k]++;
        n++;
    }
    EXPECT_EQ_INT(n, 32);
    for (i = 0; i < 32; i++)
        EXPECT_EQ_INT(seen[i], 1);
    skiplist_free(&s);
}

UTEST_CASE(skiplist_iter_sorted)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;
    struct skiplist_iter it;
    intptr_t prev = -1, cur;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(3), ip(0)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(0)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(4), ip(0)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(2), ip(0)), 0);

    for (skiplist_iter_init(&it, &s); !skiplist_iter_done(&it);
         skiplist_iter_next(&it)) {
        cur = (intptr_t)skiplist_key(skiplist_iter_node(&it));
        EXPECT_GT_INT((int)cur, (int)prev);
        prev = cur;
    }
    skiplist_free(&s);
}

UTEST_CASE(skiplist_iter_deln)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;
    struct skiplist_iter it;
    struct skiplist_node *node;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(10)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(2), ip(20)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(3), ip(30)), 0);

    skiplist_iter_init(&it, &s);
    while (!skiplist_iter_done(&it)) {
        node = skiplist_iter_node(&it);
        skiplist_iter_next(&it);
        if ((intptr_t)skiplist_key(node) == 2)
            EXPECT_EQ_INT(skiplist_deln(&s, node, NULL), 0);
    }
    EXPECT_EQ_UINT(skiplist_len(&s), 2);
    EXPECT_FALSE(skiplist_has(&s, ip(2)));
    EXPECT_TRUE(skiplist_has(&s, ip(1)));
    EXPECT_TRUE(skiplist_has(&s, ip(3)));
    skiplist_free(&s);
}


UTEST_CASE(skiplist_dup_intptr)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s, copy;
    void *val = NULL;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(10)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(2), ip(20)), 0);

    EXPECT_EQ_INT(skiplist_dup(&s, &s), -EINVAL);
    EXPECT_EQ_INT(skiplist_dup(&s, &copy), 0);
    EXPECT_EQ_UINT(skiplist_len(&copy), 2);
    EXPECT_EQ_INT(skiplist_get(&copy, ip(1), &val), 0);
    EXPECT_EQ_PTR(val, ip(10));
    EXPECT_EQ_INT(skiplist_get(&copy, ip(2), &val), 0);
    EXPECT_EQ_PTR(val, ip(20));

    /* independent */
    EXPECT_EQ_INT(skiplist_ins(&copy, ip(3), ip(30)), 0);
    EXPECT_FALSE(skiplist_has(&s, ip(3)));
    EXPECT_TRUE(skiplist_has(&copy, ip(3)));

    skiplist_free(&copy);
    skiplist_free(&s);
}

UTEST_CASE(skiplist_dup_sorted)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s, copy;
    struct skiplist_iter it;
    intptr_t prev = -1, cur;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(4), ip(0)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(2), ip(0)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(5), ip(0)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(1), ip(0)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(3), ip(0)), 0);

    EXPECT_EQ_INT(skiplist_dup(&s, &copy), 0);
    EXPECT_EQ_UINT(skiplist_len(&copy), 5);

    for (skiplist_iter_init(&it, &copy); !skiplist_iter_done(&it);
         skiplist_iter_next(&it)) {
        cur = (intptr_t)skiplist_key(skiplist_iter_node(&it));
        EXPECT_GT_INT((int)cur, (int)prev);
        prev = cur;
    }
    skiplist_free(&copy);
    skiplist_free(&s);
}


UTEST_CASE(skiplist_heap_ins_get)
{
    struct skiplist_fns fns = str_int_fns();
    struct skiplist s;
    void *val = NULL;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, kdup("alpha"), vdup(1)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, kdup("beta"), vdup(2)), 0);

    EXPECT_TRUE(skiplist_has(&s, "alpha"));
    EXPECT_TRUE(skiplist_has(&s, "beta"));
    EXPECT_FALSE(skiplist_has(&s, "gamma"));

    EXPECT_EQ_INT(skiplist_get(&s, "alpha", &val), 0);
    EXPECT_EQ_INT(*(int *)val, 1);
    EXPECT_EQ_INT(skiplist_get(&s, "beta", &val), 0);
    EXPECT_EQ_INT(*(int *)val, 2);
    EXPECT_EQ_INT(skiplist_get(&s, "gamma", &val), -ENOENT);
    skiplist_free(&s);
}

UTEST_CASE(skiplist_heap_overwrite)
{
    struct skiplist_fns fns = str_int_fns();
    struct skiplist s;
    void *val = NULL;
    char *key;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    key = kdup("k");
    EXPECT_EQ_INT(skiplist_ins(&s, key, vdup(1)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, key, vdup(2)), 0);
    EXPECT_EQ_UINT(skiplist_len(&s), 1);
    EXPECT_EQ_INT(skiplist_get(&s, "k", &val), 0);
    EXPECT_EQ_INT(*(int *)val, 2);
    skiplist_free(&s);
}

UTEST_CASE(skiplist_heap_del)
{
    struct skiplist_fns fns = str_int_fns();
    struct skiplist s;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, kdup("x"), vdup(5)), 0);
    EXPECT_EQ_INT(skiplist_del(&s, "x"), 0);
    EXPECT_TRUE(skiplist_empty(&s));
    EXPECT_EQ_INT(skiplist_del(&s, "x"), -ENOENT);
    skiplist_free(&s);
}

UTEST_CASE(skiplist_heap_clear)
{
    struct skiplist_fns fns = str_int_fns();
    struct skiplist s;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, kdup("a"), vdup(1)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, kdup("b"), vdup(2)), 0);
    skiplist_clear(&s);
    EXPECT_TRUE(skiplist_empty(&s));
    EXPECT_EQ_INT(skiplist_ins(&s, kdup("c"), vdup(3)), 0);
    skiplist_free(&s);
}

UTEST_CASE(skiplist_heap_dup)
{
    struct skiplist_fns fns = str_int_fns();
    struct skiplist s, copy;
    void *val = NULL;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, kdup("one"), vdup(1)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, kdup("two"), vdup(2)), 0);

    EXPECT_EQ_INT(skiplist_dup(&s, &copy), 0);
    EXPECT_EQ_UINT(skiplist_len(&copy), 2);
    EXPECT_EQ_INT(skiplist_get(&copy, "one", &val), 0);
    EXPECT_EQ_INT(*(int *)val, 1);
    EXPECT_EQ_INT(skiplist_get(&copy, "two", &val), 0);
    EXPECT_EQ_INT(*(int *)val, 2);

    /* independent ownership */
    EXPECT_EQ_INT(skiplist_del(&copy, "one"), 0);
    EXPECT_TRUE(skiplist_has(&s, "one"));
    EXPECT_FALSE(skiplist_has(&copy, "one"));

    skiplist_free(&copy);
    skiplist_free(&s);
}

UTEST_CASE(skiplist_heap_iter)
{
    struct skiplist_fns fns = str_int_fns();
    struct skiplist s;
    struct skiplist_iter it;
    int n = 0;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, kdup("a"), vdup(1)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, kdup("b"), vdup(2)), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, kdup("c"), vdup(3)), 0);

    for (skiplist_iter_init(&it, &s); !skiplist_iter_done(&it);
         skiplist_iter_next(&it)) {
        EXPECT_NOTNULL(skiplist_iter_get(&it));
        EXPECT_NOTNULL(skiplist_key(skiplist_iter_node(&it)));
        n++;
    }
    EXPECT_EQ_INT(n, 3);
    skiplist_free(&s);
}


UTEST_CASE(skiplist_grow)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;
    struct skiplist_iter it;
    intptr_t prev = -1, cur;
    intptr_t i;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    for (i = 0; i < 128; i++)
        EXPECT_EQ_INT(skiplist_ins(&s, ip(i), ip(i * 2)), 0);
    EXPECT_EQ_UINT(skiplist_len(&s), 128);

    for (skiplist_iter_init(&it, &s); !skiplist_iter_done(&it);
         skiplist_iter_next(&it)) {
        cur = (intptr_t)skiplist_key(skiplist_iter_node(&it));
        EXPECT_GT_INT((int)cur, (int)prev);
        prev = cur;
    }

    for (i = 0; i < 128; i++) {
        void *val;

        EXPECT_EQ_INT(skiplist_get(&s, ip(i), &val), 0);
        EXPECT_EQ_PTR(val, ip(i * 2));
    }
    skiplist_free(&s);
}

UTEST_CASE(skiplist_pair_macros)
{
    struct skiplist_fns fns = intptr_fns();
    struct skiplist s;
    struct skiplist_node *node = NULL;

    EXPECT_EQ_INT(skiplist_init(&s, &fns), 0);
    EXPECT_EQ_INT(skiplist_ins(&s, ip(5), ip(50)), 0);
    EXPECT_EQ_INT(skiplist_getn(&s, ip(5), &node), 0);
    EXPECT_EQ_PTR(skiplist_key(node), ip(5));
    EXPECT_EQ_PTR(skiplist_val(node), ip(50));
    EXPECT_EQ_PTR(skiplist_pair(node).key, ip(5));
    EXPECT_EQ_PTR(skiplist_pair(node).val, ip(50));
    skiplist_free(&s);
}


UTEST_SUITE(skiplist)
{
    UTEST_RUNCASE(skiplist_len);
    UTEST_RUNCASE(skiplist_empty);
    UTEST_RUNCASE(skiplist_free_null);
    UTEST_RUNCASE(skiplist_clear);
    UTEST_RUNCASE(skiplist_init_null_fns);

    UTEST_RUNCASE(skiplist_has_get);
    UTEST_RUNCASE(skiplist_getn);
    UTEST_RUNCASE(skiplist_ins_overwrite);
    UTEST_RUNCASE(skiplist_ins_sorted_order);

    UTEST_RUNCASE(skiplist_del);
    UTEST_RUNCASE(skiplist_deln);
    UTEST_RUNCASE(skiplist_deln_missing);

    UTEST_RUNCASE(skiplist_iter_empty);
    UTEST_RUNCASE(skiplist_iter_visit_all);
    UTEST_RUNCASE(skiplist_iter_sorted);
    UTEST_RUNCASE(skiplist_iter_deln);

    UTEST_RUNCASE(skiplist_dup_intptr);
    UTEST_RUNCASE(skiplist_dup_sorted);

    UTEST_RUNCASE(skiplist_heap_ins_get);
    UTEST_RUNCASE(skiplist_heap_overwrite);
    UTEST_RUNCASE(skiplist_heap_del);
    UTEST_RUNCASE(skiplist_heap_clear);
    UTEST_RUNCASE(skiplist_heap_dup);
    UTEST_RUNCASE(skiplist_heap_iter);

    UTEST_RUNCASE(skiplist_grow);
    UTEST_RUNCASE(skiplist_pair_macros);
}
