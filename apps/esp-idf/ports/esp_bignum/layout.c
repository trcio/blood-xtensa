/* What esp_bignum.blood takes from C, checked by the compiler that builds IDF. */
#include "../bignum_alt/mpi_layout.h"
#include "soc/soc_caps.h"

IS(SOC_RSA_MAX_BIT_LEN, 128 * 32); IS(MBEDTLS_ERR_MPI_BAD_INPUT_DATA, -0x4); IS(MBEDTLS_ERR_MPI_NOT_ACCEPTABLE, -0xE);
#if !defined(ESP_MPI_USE_MONT_EXP) || !defined(MBEDTLS_MPI_MUL_MPI_ALT)
#error "esp_bignum.blood has Montgomery's way only, and mbedTLS's multiplication"
#endif
#if defined(MBEDTLS_MPI_EXP_MOD_ALT_FALLBACK) != defined(CONFIG_MBEDTLS_LARGE_KEY_SOFTWARE_MPI)
#error "CONFIG_MBEDTLS_LARGE_KEY_SOFTWARE_MPI is not what says whether there is software to fall back on"
#endif
