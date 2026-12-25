/* C functions in front of the gap, for ../../near and ../../far to call. */
#include <stdint.h>
uint32_t calls_c_ram(uint32_t x);
uint32_t calls_c_near(uint32_t x);
uint32_t calls_c_far(uint32_t x);
uint32_t calls_gcc_near(uint32_t x);
void calls_note(uint32_t who, void *back);
__attribute__((noinline)) uint32_t calls_c_near(uint32_t x)
{
    calls_note(1, __builtin_return_address(0));
    return x * 5 + 4;
}

/* What Blood's calls_near does. */
__attribute__((noinline)) uint32_t calls_gcc_near(uint32_t x)
{
    return calls_c_far(calls_c_near(calls_c_ram(x)));
}
