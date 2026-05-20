#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

#define HEAP_CAP 640000
#define CHUNK_LIST_CAP 1024

#define UNIMPLEMENTED                                                                              \
    do {                                                                                           \
        fprintf(stderr, "%s:%d: TODO: %s is not implemented yet\n", __FILE__, __LINE__, __func__); \
        abort();                                                                                   \
    } while (0)

typedef struct {
    char *start;
    size_t size;
} Chunk;

typedef struct {
    size_t count;
    Chunk chunks[CHUNK_LIST_CAP];
} Chunk_List;

static char heap[HEAP_CAP] = {0};

static Chunk_List alloced_chunks = {0};

static Chunk_List freed_chunks = {.count  = 1,
                                  .chunks = {[0] = {.start = heap, .size = sizeof(heap)}}};

static Chunk_List tmp_chunks = {0};

static void chunk_list_insert(Chunk_List *list, void *start, size_t size) {
    assert(list->count < CHUNK_LIST_CAP);

    list->chunks[list->count].start = start;
    list->chunks[list->count].size  = size;

    for (size_t i = list->count; i > 0 && list->chunks[i].start < list->chunks[i - 1].start; --i) {
        const Chunk tmp     = list->chunks[i];
        list->chunks[i]     = list->chunks[i - 1];
        list->chunks[i - 1] = tmp;
    }

    list->count += 1;
}

static void chunk_list_remove(Chunk_List *list, size_t index) {
    assert(index < list->count);

    for (size_t i = index; i < list->count - 1; ++i) {
        list->chunks[i] = list->chunks[i + 1];
    }

    list->count -= 1;
}

static int chunk_list_find(const Chunk_List *list, void *ptr) {
    for (size_t i = 0; i < list->count; ++i) {
        if (list->chunks[i].start == ptr) {
            return (int)i;
        }
    }
    return -1;
}

static void chunk_list_merge(Chunk_List *dst, const Chunk_List *src) {
    dst->count = 0;

    for (size_t i = 0; i < src->count; ++i) {
        const Chunk chunk = src->chunks[i];

        if (dst->count > 0) {
            Chunk *top = &dst->chunks[dst->count - 1];

            if (top->start + top->size == chunk.start) {
                top->size += chunk.size;
                continue;
            }
        }

        chunk_list_insert(dst, chunk.start, chunk.size);
    }
}

static void chunk_list_dump(const Chunk_List *list) {
    printf("Chunks (%zu):\n", list->count);

    for (size_t i = 0; i < list->count; ++i) {
        printf("  start: %p, size: %zu\n", list->chunks[i].start, list->chunks[i].size);
    }
}

void *heap_alloc(size_t size) {
    if (size == 0) {
        return NULL;
    }

    chunk_list_merge(&tmp_chunks, &freed_chunks);
    freed_chunks = tmp_chunks;

    for (size_t i = 0; i < freed_chunks.count; ++i) {
        const Chunk chunk = freed_chunks.chunks[i];

        if (chunk.size >= size) {
            chunk_list_remove(&freed_chunks, i);

            const size_t tail_size = chunk.size - size;

            chunk_list_insert(&alloced_chunks, chunk.start, size);

            if (tail_size > 0) {
                chunk_list_insert(&freed_chunks, chunk.start + size, tail_size);
            }

            return chunk.start;
        }
    }

    return NULL;
}

void heap_free(void *ptr) {
    if (ptr == NULL) {
        return;
    }

    const int index = chunk_list_find(&alloced_chunks, ptr);

    assert(index >= 0);

    chunk_list_insert(&freed_chunks, alloced_chunks.chunks[index].start,
                      alloced_chunks.chunks[index].size);

    chunk_list_remove(&alloced_chunks, (size_t)index);
}

void heap_collect(void) {
    UNIMPLEMENTED;
}

#define N 10

int main(void) {
    void *ptrs[N] = {0};

    for (int i = 0; i < N; ++i) {
        ptrs[i] = heap_alloc(i);
    }

    for (int i = 0; i < N; ++i) {
        if (i % 2 == 0) {
            heap_free(ptrs[i]);
        }
    }

    heap_alloc(10);

    chunk_list_dump(&alloced_chunks);
    chunk_list_dump(&freed_chunks);

    return 0;
}