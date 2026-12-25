/* What esp_mem.blood takes from C, checked by the compiler that builds IDF. */
#include "esp_heap_caps.h"

#define IS(name, value) _Static_assert((name) == (value), #name)
IS(MALLOC_CAP_8BIT, 1 << 2); IS(MALLOC_CAP_SPIRAM, 1 << 10); IS(MALLOC_CAP_INTERNAL, 1 << 11); IS(MALLOC_CAP_IRAM_8BIT, 1 << 13);
