/* The C type poisoning.blood addresses by offset, checked by the compiler that builds IDF.
   The poison itself is private to multi_heap_poisoning.c. */
#include <stddef.h>
#include "multi_heap.h"

#if CONFIG_HEAP_TLSF_USE_ROM_IMPL
#error "the ESP32 has no heap in its ROM, and poisoning.blood no code for one"
#endif
_Static_assert(offsetof(multi_heap_info_t, total_free_bytes) == 0 && offsetof(multi_heap_info_t, total_allocated_bytes) == 4, "bytes");
_Static_assert(offsetof(multi_heap_info_t, largest_free_block) == 8 && offsetof(multi_heap_info_t, minimum_free_bytes) == 12, "sizes");
_Static_assert(offsetof(multi_heap_info_t, allocated_blocks) == 16, "blocks");
