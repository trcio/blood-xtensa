/* What crypto_clock.blood takes from C, for each port that has a copy of it. */
#pragma once
#include "soc/dport_reg.h"
#ifndef IS
#define IS(name, value) _Static_assert((name) == (value), #name)
#endif
IS(DPORT_PERI_CLK_EN_REG, 0x3FF0001C); IS(DPORT_PERI_RST_EN_REG, 0x3FF00020); IS(DPORT_PERI_EN_AES, 1); IS(DPORT_PERI_EN_SHA, 2);
IS(DPORT_PERI_EN_RSA, 4); IS(DPORT_PERI_EN_SECUREBOOT, 8); IS(DPORT_PERI_EN_DIGITAL_SIGNATURE, 16);
