/* The C types list.blood addresses by offset, checked by the compiler that builds IDF. */
#include "freertos/FreeRTOS.h"
#include "freertos/list.h"
#include "kernel_layout.h"

_Static_assert(offsetof(List_t, pxIndex) == 4 * GUARDS + 4, "pxIndex");
_Static_assert(offsetof(ListItem_t, pvOwner) == 4 * GUARDS + 12, "pvOwner");
#if GUARDS
_Static_assert(offsetof(List_t, xListIntegrityValue1) == 0 && offsetof(List_t, xListIntegrityValue2) == 28, "a list's guards");
_Static_assert(offsetof(ListItem_t, xListItemIntegrityValue1) == 0 && offsetof(ListItem_t, xListItemIntegrityValue2) == 24, "an item's guards");
_Static_assert(offsetof(MiniListItem_t, xListItemIntegrityValue1) == 0, "the end marker's guard");
_Static_assert(pdINTEGRITY_CHECK_VALUE == 0x5a5a5a5aUL, "pdINTEGRITY_CHECK_VALUE");
#endif
