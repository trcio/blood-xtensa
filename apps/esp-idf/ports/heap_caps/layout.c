/* The C types and constants heap_caps.blood spells out, checked by the compiler that builds IDF. */
#include <stddef.h>
#include "esp_heap_caps.h"
#include "heap_private.h"

_Static_assert(sizeof(((heap_t *)0)->caps) == 12 && offsetof(heap_t, start) == 12 && offsetof(heap_t, end) == 16, "heap_t");
_Static_assert(offsetof(heap_t, heap) == 28 && offsetof(heap_t, next) == 32 && HEAP_SIZE_MAX == 0x400000, "its list");
_Static_assert(MALLOC_CAP_SPIRAM == 0x400 && MALLOC_CAP_INTERNAL == 0x800 && MALLOC_CAP_DEFAULT == 0x1000, "capabilities");
_Static_assert((uint32_t)MALLOC_CAP_INVALID == 0x80000000, "every heap");
_Static_assert(sizeof(multi_heap_info_t) == 28, "multi_heap_info_t");
_Static_assert(offsetof(multi_heap_info_t, total_free_bytes) == 0 && offsetof(multi_heap_info_t, total_allocated_bytes) == 4, "bytes");
_Static_assert(offsetof(multi_heap_info_t, largest_free_block) == 8 && offsetof(multi_heap_info_t, minimum_free_bytes) == 12, "sizes");
_Static_assert(offsetof(multi_heap_info_t, allocated_blocks) == 16 && offsetof(multi_heap_info_t, free_blocks) == 20, "blocks");
_Static_assert(offsetof(multi_heap_info_t, total_blocks) == 24, "all blocks");
_Static_assert(sizeof(walker_heap_into_t) == 8 && offsetof(walker_heap_into_t, end) == 4, "what a walker hears of the heap");
_Static_assert(sizeof(walker_block_info_t) == 12 && offsetof(walker_block_info_t, size) == 4 && offsetof(walker_block_info_t, used) == 8, "and of a block");
_Static_assert(sizeof(((walker_block_info_t *)0)->used) == 1, "used");
