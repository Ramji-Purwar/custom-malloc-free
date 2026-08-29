#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

/*
 * Implement my_malloc() and my_free() with the same behaviour as C
 * stdlib's malloc() and free().
 */

/*
 * Your implementation should hand out storage from the array buffer.
 */

#define HEAP_SIZE (1024)

/*
 * Learn about alignment of types.
 */

_Alignas(_Alignof(max_align_t)) uint8_t buffer[HEAP_SIZE];

typedef struct {
    int size_and_free;
    max_align_t alignment;
} Header;

#define FREE_MASK ((int)1)
#define SIZE_MASK (~FREE_MASK)

static int get_size(Header *h) {
    return h->size_and_free & SIZE_MASK;
}

static int is_free(Header *h) {
    return (h->size_and_free & FREE_MASK) != 0;
}

static void set_free(Header *h, int free) {
    int size = get_size(h);

    if (free)
        h->size_and_free = size | FREE_MASK;
    else
        h->size_and_free = size;
}

static int align_size(int n) {
    int alignment = _Alignof(max_align_t);
    if (n > SIZE_MAX - (alignment - 1))
        return 0;
    return (n + alignment - 1) & ~(alignment - 1);
}

static int initialized = 0;

static void init_heap(void) {
    Header *first = (Header *)buffer;
    first->size_and_free = (HEAP_SIZE - sizeof(Header)) | FREE_MASK;
    initialized = 1;
}

static Header *next_block(Header *h) {
    uint8_t *next = (uint8_t *)h + sizeof(Header) + get_size(h);

    if (next >= buffer + HEAP_SIZE)
        return NULL;

    return (Header *)next;
}

static void split_block(Header *h, int requested_size) {
    int old_size = get_size(h);
    if (old_size < requested_size + sizeof(Header) + _Alignof(max_align_t))
        return;

    Header *new_block = (Header *)((uint8_t *)h + sizeof(Header) + requested_size);
    int new_size = old_size - requested_size - sizeof(Header);
    new_block->size_and_free = new_size | FREE_MASK;
    h->size_and_free = requested_size;
}

static void coalesce(void) {
    Header *current = (Header *)buffer;

    while (current != NULL) {
        Header *next = next_block(current);

        if (next != NULL && is_free(current) && is_free(next)) {
            int new_size = get_size(current) + sizeof(Header) + get_size(next);
            current->size_and_free = new_size | FREE_MASK;
        }
        else {
            current = next;
        }
    }
}

void *my_malloc(int n) {
    if (n == 0)
        return NULL;

    if (!initialized)
        init_heap();

    n = align_size(n);

    if (n == 0)
        return NULL;

    Header *current = (Header *)buffer;

    while (current != NULL) {
        if (is_free(current) && get_size(current) >= n) {
            split_block(current, n);
            set_free(current, 0);
            return (void *)((uint8_t *)current + sizeof(Header));
        }
        current = next_block(current);
    }

    return NULL;
}

void my_free(void *p) {
    if (p == NULL)
        return;

    Header *h = (Header *)((uint8_t *)p - sizeof(Header));
    set_free(h, 1);
    coalesce();
}

/*
 * Write appropriate tests to test your implementation.
 *
 * You should at least test:
 *
 *   - Separate allocations do not overlap.
 *   - Storage is reused after my_free().
 *   - Storage can be my_free()ed in any order, independent of
 *     allocation order.
 */

int main()
{
    /*
     * Test 1:
     * Separate allocations should not overlap.
     */
    int *a = my_malloc(10 * sizeof(int));
    int *b = my_malloc(10 * sizeof(int));

    assert(a != NULL);
    assert(b != NULL);

    assert((uint8_t *)a + 10 * sizeof(int) <= (uint8_t *)b ||
           (uint8_t *)b + 10 * sizeof(int) <= (uint8_t *)a);

    /*
     * Write to both allocations to make sure they are usable.
     */
    for (int i = 0; i < 10; i++) {
        a[i] = i;
        b[i] = i + 100;
    }

    for (int i = 0; i < 10; i++) {
        assert(a[i] == i);
        assert(b[i] == i + 100);
    }

    /*
     * Test 2:
     * Storage should be reused after free().
     */
    my_free(a);

    int *c = my_malloc(10 * sizeof(int));

    assert(c != NULL);

    /*
     * Since a was the first suitable free block, the allocator
     * should reuse that block.
     */
    assert(c == a);

    /*
     * Test 3:
     * Blocks can be freed in any order.
     */
    int *x = my_malloc(100);
    int *y = my_malloc(100);
    int *z = my_malloc(100);

    assert(x != NULL);
    assert(y != NULL);
    assert(z != NULL);

    my_free(y);
    my_free(x);
    my_free(z);

    /*
     * After freeing everything, the blocks should coalesce into
     * one large free block.
     */
    int *large = my_malloc(500);

    assert(large != NULL);

    my_free(large);

    /*
     * Test malloc(0).
     */
    assert(my_malloc(0) == NULL);

    /*
     * Test free(NULL).
     */
    my_free(NULL);

    printf("All tests passed!\n");

    return 0;
}
