/* port.cmake leaves Blood's export of this name out, as a port does with one its configuration's C lacks. */
#include <stdint.h>
uint32_t sh_left_out(uint32_t x);
uint32_t sh_left_out(uint32_t x)
{
    return x + 1000;
}
