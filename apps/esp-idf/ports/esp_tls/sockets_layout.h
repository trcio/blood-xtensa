/* What sockets.blood takes from C, for each port that has a copy of it. */
#pragma once
#include <stddef.h>
#include <sys/socket.h>
#include <sys/time.h>
#ifndef IS
#define IS(name, value) _Static_assert((name) == (value), #name)
#define AT(type, field, offset) _Static_assert(offsetof(type, field) == (offset), #type "." #field)
#endif
IS(SOL_SOCKET, 0xFFF); IS(SO_ERROR, 0x1007);
IS(sizeof(((struct timeval *)0)->tv_sec), 8); AT(struct timeval, tv_usec, 8); IS(sizeof(((struct timeval *)0)->tv_usec), 4);
IS(sizeof(struct timeval), 16);
IS(sizeof(fd_set), 8); IS(FD_SETSIZE, 64); _Static_assert((-1) / (int)_NFDBITS == 0 && (_NFDBITS) == 32, "FD_SET(-1)");
