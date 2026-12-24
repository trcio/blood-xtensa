/* The C types multi_heap.blood addresses by offset, checked by the compiler that builds IDF. The heap's
   own struct is private to multi_heap.c, so nothing else reads it. */
#include <stddef.h>
#include "multi_heap.h"
#include "multi_heap_platform.h"
#include "tlsf.h"
#include "tlsf_block_functions.h"

#if CONFIG_HEAP_TLSF_USE_ROM_IMPL
#error "the ESP32 has no heap in its ROM, and multi_heap.blood no code for one"
#endif
_Static_assert(sizeof(multi_heap_info_t) == 28, "multi_heap_info_t");
_Static_assert(offsetof(multi_heap_info_t, total_free_bytes) == 0 && offsetof(multi_heap_info_t, total_allocated_bytes) == 4, "bytes");
_Static_assert(offsetof(multi_heap_info_t, largest_free_block) == 8 && offsetof(multi_heap_info_t, minimum_free_bytes) == 12, "sizes");
_Static_assert(offsetof(multi_heap_info_t, allocated_blocks) == 16 && offsetof(multi_heap_info_t, free_blocks) == 20, "blocks");
_Static_assert(offsetof(multi_heap_info_t, total_blocks) == 24, "all blocks");
_Static_assert(offsetof(block_header_t, size) == 4 && block_start_offset == 8 && block_header_overhead == 4, "block_header_t");
_Static_assert(block_header_free_bit == 1 && block_header_prev_free_bit == 2, "a block's flags");
