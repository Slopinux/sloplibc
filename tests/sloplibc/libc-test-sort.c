/* qsort, bsearch, rand and srand (sloplibc-005). Work is counted in comparisons, not timed. */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libc-test.h"

#define MOST 20000

struct item {
    int key;
    int number; /* where it was before sorting */
};

static struct item items[MOST + 2];
static unsigned char seen[MOST];
static unsigned long comparisons;

static int by_key(const void *a, const void *b)
{
    const struct item *x = a;
    const struct item *y = b;

    comparisons++;
    return (x->key > y->key) - (x->key < y->key);
}

static int pattern(int kind, int i, int n)
{
    switch (kind) {
    case 0: return i;
    case 1: return n - i;
    case 2: return 7;
    case 3: return i % 2;
    case 4: return i < n / 2 ? i : n - i;
    case 5: return i % 17;
    case 6: return i == n - 1 ? -1 : i;
    default: return rand() % (kind == 7 ? 10 : RAND_MAX);
    }
}

/* n log2 n rounded up, and 2n for building the heap. */
static unsigned long allowed(size_t n)
{
    unsigned long bits = 0;

    while (n >> bits)
        bits++;
    return n * bits + 2 * n;
}

static int sorts(int kind, int n)
{
    items[0] = items[n + 1] = (struct item){-12345, -12345};
    for (int i = 0; i < n; i++)
        items[i + 1] = (struct item){pattern(kind, i, n), i};
    int before[2] = {items[1].key, items[n].key};
    comparisons = 0;
    qsort(items + 1, (size_t)n, sizeof items[0], by_key);
    if (comparisons > allowed((size_t)n) || items[0].key != -12345 || items[n + 1].number != -12345)
        return 0;
    memset(seen, 0, sizeof seen);
    for (int i = 1; i <= n; i++) {
        int number = items[i].number;

        if (number < 0 || number >= n || seen[number]++ || (i > 1 && items[i - 1].key > items[i].key))
            return 0;
        if ((number == 0 && items[i].key != before[0]) ||
            (number == n - 1 && items[i].key != before[1]))
            return 0;
    }
    return 1;
}

static size_t text_size;

static int by_bytes(const void *a, const void *b)
{
    return memcmp(a, b, text_size);
}

static int nonsense(const void *a, const void *b)
{
    comparisons++;
    return a < b || comparisons % 3 == 0 ? 1 : -1;
}

/* M. D. McIlroy, "A killer adversary for quicksort" (1999): decides the order of the elements
 * only when they are compared, always so that the comparison tells as little as possible. */
static int value[MOST], solid, candidate;

static int adversary(const void *a, const void *b)
{
    int x = *(const int *)a;
    int y = *(const int *)b;

    comparisons++;
    if (value[x] == MOST && value[y] == MOST)
        value[x == candidate ? x : y] = solid++;
    if (value[x] == MOST)
        candidate = x;
    else if (value[y] == MOST)
        candidate = y;
    return value[x] - value[y];
}

static void test_sort(void)
{
    static unsigned char bytes[100 * 101];
    static int numbers[MOST];
    int good = 1;

    for (int kind = 0; kind < 9; kind++) {
        for (int n = 0; n < 130; n++)
            good &= sorts(kind, n);
        expect(good && sorts(kind, MOST) && sorts(kind, MOST - 1),
               "qsort sorts with few comparisons and keeps each element");
    }
    for (text_size = 1; text_size <= 101; text_size += text_size < 20 ? 1 : 27) {
        size_t n = sizeof bytes / text_size < 100 ? sizeof bytes / text_size : 100;
        unsigned long sum = 0;

        for (size_t i = 0; i < n * text_size; i++) {
            bytes[i] = (unsigned char)(rand() % 3 + (i % text_size == 0 ? 0 : 100));
            sum += bytes[i];
        }
        qsort(bytes, n, text_size, by_bytes);
        good = 1;
        for (size_t i = 0; i < n * text_size; i++) {
            sum -= bytes[i];
            good &= (bytes[i] < 100) == (i % text_size == 0);
        }
        for (size_t i = 1; i < n; i++)
            good &= memcmp(bytes + (i - 1) * text_size, bytes + i * text_size, text_size) <= 0;
        expect(good && sum == 0, "qsort of elements of every size");
    }
    for (int i = 0; i < MOST; i++) {
        numbers[i] = i;
        value[i] = MOST;
    }
    comparisons = 0;
    qsort(numbers, MOST, sizeof numbers[0], adversary);
    expect(comparisons <= allowed(MOST), "qsort is not slow for the worst comparison function");

    items[0].number = items[101].number = -1;
    for (int i = 1; i <= 100; i++)
        items[i] = (struct item){i, i};
    qsort(items + 1, 100, sizeof items[0], nonsense);
    expect(items[0].number == -1 && items[101].number == -1,
           "a comparison function without an order does not lead qsort out of the array");
}

static void test_search(void)
{
    int good = 1;

    for (int n = 0; n < 70; n++) {
        for (int i = 0; i < n; i++)
            items[i] = (struct item){2 * i + 1, i};
        for (int key = 0; key <= 2 * n + 1; key++) {
            struct item want = {key, 0};
            const struct item *found = bsearch(&want, items, (size_t)n, sizeof items[0], by_key);

            good &= key % 2 == 1 && key < 2 * n ? found == items + key / 2 : found == NULL;
        }
    }
    comparisons = 0;
    expect(good && bsearch(items + 1, items, 70, sizeof items[0], by_key) != NULL && comparisons <= 7,
           "bsearch finds each element and nothing else");
}

static void test_random(void)
{
    unsigned int counts[16] = {0};
    int first[4];
    int good = 1;

    srand(1);
    /* SplitMix64 of the seed, calculated in Python. */
    expect(rand() == 1216681718 && rand() == 1601554128 && rand() == 2085212535, "rand after srand(1)");
    srand(1234567);
    expect(rand() == 751790091 && rand() == 372897858, "rand after another seed");
    srand(4294967295U);
    for (int i = 0; i < 4; i++)
        first[i] = rand();
    srand(4294967295U);
    for (int i = 0; i < 4; i++)
        good &= rand() == first[i];
    for (int i = 0; i < 160000; i++) {
        int x = rand();

        good &= x >= 0;
        counts[i % 2 ? x >> 27 : x & 15]++;
    }
    /* Ten standard deviations around 10000. */
    for (int i = 0; i < 16; i++)
        good &= counts[i] > 9000 && counts[i] < 11000;
    expect(good, "srand repeats the numbers, and they are spread evenly");
}

void test_sorting(void)
{
    test_sort();
    test_search();
    test_random();
}
