/* What mpi.blood takes from C, for each port that has a copy of it. */
#pragma once
#include <stddef.h>
#include "bignum_impl.h"
#include "hal/mpi_types.h"
#include "mbedtls/bignum.h"
#ifndef IS
#define IS(name, value) _Static_assert((name) == (value), #name)
#endif
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
AT(mbedtls_mpi, MBEDTLS_PRIVATE(p), 0); AT(mbedtls_mpi, MBEDTLS_PRIVATE(s), 4); AT(mbedtls_mpi, MBEDTLS_PRIVATE(n), 6); IS(sizeof(mbedtls_mpi), 8);
IS(sizeof(mbedtls_mpi_uint), 4);
