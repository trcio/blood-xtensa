/* The register hw_random.blood spells out, checked by the compiler that builds IDF. */
#include "soc/wdev_reg.h"
#include "soc/soc_caps.h"

_Static_assert(WDEV_RND_REG == 0x60035144, "the random number register");
#if SOC_LP_TIMER_SUPPORTED || SOC_RNG_CLOCK_IS_INDEPENDENT
#error "hw_random.blood leaves out what the ESP32 lacks"
#endif
