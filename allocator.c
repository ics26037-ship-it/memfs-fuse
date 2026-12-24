#include <stddef.h>
#define NUM_CLASSES N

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


static size_t get_class(size_t size){
     
}  
