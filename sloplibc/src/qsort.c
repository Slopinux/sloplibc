/*
 * qsort (C17 7.22.5.2) as a heapsort: about n log2 n comparisons and never more than about 1.5
 * times that, for any input and any comparison function, without memory or recursion. A
 * quicksort is faster for most input, but input can be made for which it takes n^2 steps.
 */

#include <stddef.h>
#include <stdlib.h>

static void swap(unsigned char *a, unsigned char *b, size_t size)
{
    for (size_t i = 0; i < size; i++) {
        unsigned char byte = a[i];

        a[i] = b[i];
        b[i] = byte;
    }
}

/*
 * Makes the subtree at root a heap of count elements, if both of its children are heaps. First
 * goes down along the larger children to a leaf, then up to the place of the root element,
 * which is usually near the leaf: about half the comparisons of the direct way.
 */
static void sift(unsigned char *base, size_t root, size_t count, size_t size,
                 int (*compare)(const void *, const void *))
{
    size_t at = root;

    while (at < (count - 1) / 2) {
        at = 2 * at + 1;
        if (compare(base + at * size, base + (at + 1) * size) < 0)
            at++;
    }
    if (count % 2 == 0 && at == count / 2 - 1)
        at = count - 1; /* the last parent has one child */
    while (at > root && compare(base + root * size, base + at * size) > 0)
        at = (at - 1) / 2;
    /* The root element goes there and every element on the way one step up. */
    for (; at > root; at = (at - 1) / 2)
        swap(base + root * size, base + at * size, size);
}

void qsort(void *base, size_t count, size_t size, int (*compare)(const void *, const void *))
{
    if (count < 2 || size == 0)
        return;
    for (size_t root = count / 2; root-- > 0;)
        sift(base, root, count, size, compare);
    while (--count > 0) {
        swap(base, (unsigned char *)base + count * size, size);
        sift(base, 0, count, size, compare);
    }
}
