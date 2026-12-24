/* The C types and constants heap.blood spells out, checked by the compiler that builds IDF. */
#include <errno.h>
#include <malloc.h>
#include <stddef.h>

_Static_assert(sizeof(size_t) == 4 && ENOMEM == 12, "size_t");
_Static_assert(sizeof(struct mallinfo) == 40 && offsetof(struct mallinfo, keepcost) == 36, "struct mallinfo");
