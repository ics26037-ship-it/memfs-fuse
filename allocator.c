#define _GNU_SOURCE
#include "allocator.h"

#include <pthread.h>
#include <stdint.h>
#include <sys/mman.h>
#include <unistd.h>

#define ALIGNMENT 16u

typedef struct block_hdr {
    size_t size;             
    int is_free;
    struct block_hdr *next;
    struct block_hdr *prev;
} block_hdr_t;

static pthread_mutex_t heap_mutex = PTHREAD_MUTEX_INITIALIZER;
static block_hdr_t *free_head = NULL;
static int is_initialized = 0;

static size_t align_up(size_t n) {
    return (n + (ALIGNMENT - 1u)) & ~(size_t)(ALIGNMENT - 1u);
}

static void *request_from_os(size_t bytes) {
    void *mem = mmap(NULL, bytes, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (mem == MAP_FAILED) {
        return NULL;
    }
    return mem;
}

static block_hdr_t *find_free_block(size_t size) {
    (void)size;
    return NULL;
}

static void split_block(block_hdr_t *blk, size_t needed) {
    (void)blk;
    (void)needed;
}

static void coalesce_blocks(block_hdr_t *blk) {
    (void)blk;
}

static void init_locked(void) {
    if (is_initialized) {
        return;
    }
    free_head = NULL;
    is_initialized = 1;
}

void pm_init(void) {
    pthread_mutex_lock(&heap_mutex);
    init_locked();
    pthread_mutex_unlock(&heap_mutex);
}

void *pm_malloc(size_t size) {
    if (size == 0) {
        return NULL;
    }

    size_t aligned = align_up(size);

    pthread_mutex_lock(&heap_mutex);
    if (!is_initialized) {
        init_locked();
    }

    block_hdr_t *blk = find_free_block(aligned);
    if (blk != NULL) {
        blk->is_free = 0;
        split_block(blk, aligned);
        pthread_mutex_unlock(&heap_mutex);
        return (void *)(blk + 1);
    }

    size_t total = align_up(sizeof(block_hdr_t)) + aligned;
    block_hdr_t *fresh = (block_hdr_t *)request_from_os(total);
    if (fresh == NULL) {
        pthread_mutex_unlock(&heap_mutex);
        return NULL;
    }
    fresh->size = aligned;
    fresh->is_free = 0;
    fresh->next = NULL;
    fresh->prev = NULL;

    pthread_mutex_unlock(&heap_mutex);
    return (void *)(fresh + 1);
}

void pm_free(void *ptr) {
    if (ptr == NULL) {
        return;
    }

    pthread_mutex_lock(&heap_mutex);
    block_hdr_t *blk = ((block_hdr_t *)ptr) - 1;
    blk->is_free = 1;
    coalesce_blocks(blk);
    pthread_mutex_unlock(&heap_mutex);
}
