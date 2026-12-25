/* What bignum_alt.blood takes from C, checked by the compiler that builds IDF. */
#include "mpi_layout.h"
#include "../sha/clock_layout.h"

IS(MPI_PARAM_X, 0); IS(MPI_PARAM_Z, 2); IS(MPI_PARAM_M, 3); IS(MPI_MULT, 0);
#ifndef ESP_MPI_USE_MONT_EXP
#error "bignum_alt.blood has Montgomery's way only"
#endif
