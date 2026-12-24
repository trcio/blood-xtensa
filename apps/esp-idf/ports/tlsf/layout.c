/* The C types and constants tlsf.blood spells out, checked by the compiler that builds IDF. The bit
   fields of control_t's fifth word are read by tlsf.c alone, and so by tlsf.blood alone. */
#include <stddef.h>
#include "tlsf.h"
#include "tlsf_block_functions.h"
#include "tlsf_control_functions.h"

_Static_assert(offsetof(block_header_t, prev_phys_block) == 0 && offsetof(block_header_t, size) == 4, "block_header_t");
_Static_assert(offsetof(block_header_t, next_free) == 8 && offsetof(block_header_t, prev_free) == 12, "its links");
_Static_assert(sizeof(block_header_t) == 16 && block_start_offset == 8, "its size");
_Static_assert(block_header_overhead == 4 && block_size_min == 12, "what a block costs");
_Static_assert(block_header_free_bit == 1 && block_header_prev_free_bit == 2, "its flags");
_Static_assert(ALIGN_SIZE == 4 && ALIGN_SIZE_LOG2 == 2, "alignment");
_Static_assert(offsetof(control_t, block_null) == 0 && offsetof(control_t, size) == 20, "control_t");
_Static_assert(offsetof(control_t, fl_bitmap) == 24 && offsetof(control_t, sl_bitmap) == 28, "its bitmaps");
_Static_assert(offsetof(control_t, blocks) == 32 && sizeof(control_t) == 36, "its lists");
_Static_assert(POISONING_AFTER_FREE == 1, "the hook's flag");
