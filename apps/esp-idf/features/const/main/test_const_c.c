/* C's own definition of a constant Blood defines too. Blood's is weak, so this one is linked. It sits 4 bytes past a
 * multiple of 8, which C may do with 32-bit words, though Blood would have put its own on one. */
#include <stdint.h>

const uint32_t const_replaced_from[3] __attribute__((aligned(8))) = { 1, 100, 200 };
__asm__(".global const_replaced\n.set const_replaced, const_replaced_from + 4");
int const_c_data = 7;
void const_c_hook(void) { const_c_data++; }
