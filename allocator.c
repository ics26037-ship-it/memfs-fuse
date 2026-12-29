#include <stddef.h>
#define NUM_CLASSES N
#define CHUNK_SIZE 16384u

static size_t get_class(size_t size);
static header_t *free_lists[NUM_CLASSES];

typedef union header {
struct {
size_t size;
unsigned is_free;
union header *next;
} s;
char stub[16] __attribute__((aligned(16)));
} header_t;


static const size_t class_sizes[NUM_CLASSES] = {32, 64, 128, 256};
static header_t *free_lists[NUM_CLASSES];
static pthread_mutex_t locks[NUM_CLASSES];

static size_t get_class(size_t size)
{
    for (size_t i = 0; i < NUM_CLASSES; i++)
        if (size <= class_sizes[i])
            return i;
    return NUM_CLASSES;
}

static void push_block(size_t idx, header_t *b)
{
    b->s.next = free_lists[idx];
    free_lists[idx] = b;
}

static header_t *pop_block(size_t idx)
{
    header_t *b = free_lists[idx];
    if (b != NULL)
        free_lists[idx] = b->s.next;
    return b;
}

static void *map_memory(size_t length)
{
    void *memory = mmap(NULL, length, PROT_READ | PROT_WRITE,
                        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    return memory == MAP_FAILED ? NULL : memory;
}


static size_t get_class(size_t size){
     for (size_t i=0; i<size; i++){
       if (size<= class_size[i])
         return i;
     }
  return NUM_CLASSES;
}  


void pm_init(void)
{
    for (size_t i = 0; i < NUM_CLASSES; i++) {
        free_lists[i] = NULL;
        pthread_mutex_init(&locks[i], NULL);
    }
}



void *pm_malloc(size_t size)
{
    if (size == 0)
        return NULL;

    size_t idx = get_class(size);
    if (idx == NUM_CLASSES)
        return large_alloc(size);

    header_t *b = NULL;
    pthread_mutex_lock(&locks[idx]);
    if (free_lists[idx] != NULL || refill_class(idx) == 0)
        b = pop_block(idx);
    pthread_mutex_unlock(&locks[idx]);

    return b ? b + 1 : NULL;
}



void pm_free(void *ptr)
{
    if (ptr == NULL)
        return;

    header_t *b = (header_t *)ptr - 1;
    size_t idx = b->class_idx;

    if (idx == NUM_CLASSES) {
        mmaps(b, b->u.map_size);
        return;
    }

    pthread_mutex_lock(&locks[idx]);
    push_block(idx, b);
    pthread_mutex_unlock(&locks[idx]);
}



void pm_init(void)
{
    for (size_t i = 0; i < NUM_CLASSES; i++) {
        free_lists[i] = NULL;
        pthread_mutex_init(&locks[i], NULL);
    }
}



void mmaps(size_t length){
      void *memory = mmap(NULL, length, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    return memory == MAP_FAILED ? NULL : memory;
}


static int refill(size_t){
   size_t block_size = sizeof(header_t) + class_sizes[i];   
    size_t count = CHUNK_SIZE / block_size;                  

    char *chunk = map_memory(CHUNK_SIZE);                    
    if (chunk == NULL)
        return 0;

    for (size_t k = 0; k < count; k++) {                     
        header_t *h = (header_t *)(chunk + k * block_size);
        h->s.next = free_lists[i];
        free_lists[i] = h;
    }
    return 1;
}
  
