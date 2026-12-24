/* The registers gpio_periph.blood spells out, checked by the compiler that builds IDF. */
#include "soc/gpio_periph.h"

#define REG(pad, value) _Static_assert(IO_MUX_GPIO##pad##_REG == (value), "pad " #pad)
REG(0, 0x3ff49044); REG(1, 0x3ff49088); REG(2, 0x3ff49040); REG(3, 0x3ff49084);
REG(4, 0x3ff49048); REG(5, 0x3ff4906c); REG(6, 0x3ff49060); REG(7, 0x3ff49064);
REG(8, 0x3ff49068); REG(9, 0x3ff49054); REG(10, 0x3ff49058); REG(11, 0x3ff4905c);
REG(12, 0x3ff49034); REG(13, 0x3ff49038); REG(14, 0x3ff49030); REG(15, 0x3ff4903c);
REG(16, 0x3ff4904c); REG(17, 0x3ff49050); REG(18, 0x3ff49070); REG(19, 0x3ff49074);
REG(20, 0x3ff49078); REG(21, 0x3ff4907c); REG(22, 0x3ff49080); REG(23, 0x3ff4908c);
REG(25, 0x3ff49024); REG(26, 0x3ff49028); REG(27, 0x3ff4902c); REG(32, 0x3ff4901c);
REG(33, 0x3ff49020); REG(34, 0x3ff49014); REG(35, 0x3ff49018); REG(36, 0x3ff49004);
REG(37, 0x3ff49008); REG(38, 0x3ff4900c); REG(39, 0x3ff49010);
_Static_assert(DR_REG_IO_MUX_BASE == 0x3ff49000 && SOC_GPIO_PIN_COUNT == 40, "pads");
