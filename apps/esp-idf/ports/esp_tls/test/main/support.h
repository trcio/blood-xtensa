#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* Everything one case does is printed as `case: ...` lines, and compared between two builds. */
void say(const char *format, ...) __attribute__((format(printf, 1, 2)));
/* The same for what depends on the build or the time: the comparison leaves these lines out. */
#define NOTE(format, ...) printf("# " format "\n", ##__VA_ARGS__)

uint32_t crc(const void *data, size_t bytes);

/* Calls of the task under test that pass through here, and which one of them fails. */
enum call { NONE, ALLOCATION, RANDOM, SOCKET, CONNECT, SET_OPTION, GET_OPTION, SELECT, CONTROL };
struct fault { enum call call; int at; int error; int mode; };
/* mode of SELECT: -1 fails, 0 answers 0 at once, 1 has the error set only, 2 both sets. mode of GET_OPTION: -1 fails, 1 finds `error` pending. */
void watch(struct fault fault, bool traces); /* this task from now on */
int unwatch(void);                           /* how many calls of the fault's kind there were */

/* Runs f(argument) in a task of its own, with `watch`ing left to it, and answers how much stack it took. */
unsigned run(void (*f)(void *), void *argument, unsigned stack);
size_t heap_now(void);

/* A server in raw mbedTLS, or in none, on 127.0.0.1. */
enum after { ECHO_NOTIFY, ECHO_DROP, SILENT, TALK };
struct wire { enum { INTACT, FLIP, CUT, STALL, GARBAGE, HANG_UP } kind; int at; };
struct job { bool plain; const char *cert, *key, *ca, *alpn, *psk; int version; struct wire wire; enum after after; };
#define PORT 4433
void server_start(void);
void serve(const struct job *job); /* one connection, in the background */
int handshake_bytes(void);         /* how many of them were the handshake's */
int served(int *sent);             /* waits for its end: its handshake's answer, and how many bytes it sent */

#define PEM(name) ({ extern const char pem_##name[] asm("_binary_" #name "_pem_start"); pem_##name; })
#define PEM_BYTES(name) (strlen(PEM(name)) + 1)

void test_tls(void);
void test_transport(void);
void test_ws(void);
