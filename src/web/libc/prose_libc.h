/* The little of the C library that the speech library uses, for a freestanding wasm32 build (../build.sh). Every
 * header of this folder includes this one. Files cannot be opened in the browser: fopen returns NULL. */
#ifndef PROSE_LIBC_H
#define PROSE_LIBC_H

#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>

/* stdlib.h */
void *malloc(size_t n);
void *calloc(size_t n, size_t size);
void *realloc(void *p, size_t n);
void free(void *p);
_Noreturn void abort(void);

/* string.h: memory.copy / memory.fill with -mbulk-memory */
#define memcpy(d, s, n) __builtin_memcpy(d, s, n)
#define memmove(d, s, n) __builtin_memmove(d, s, n)
#define memset(d, c, n) __builtin_memset(d, c, n)
int memcmp(const void *a, const void *b, size_t n);
size_t strlen(const char *s);
int strcmp(const char *a, const char *b);

/* ctype.h, ASCII */
#define isdigit(c) ((unsigned)(c) - '0' < 10)
#define isspace(c) ((c) == ' ' || (unsigned)(c) - '\t' < 5)
#define toupper(c) ((unsigned)(c) - 'a' < 26 ? (c) - 32 : (c))
#define tolower(c) ((unsigned)(c) - 'A' < 26 ? (c) + 32 : (c))

/* math.h: JavaScript's Math */
__attribute__((import_module("Math"), import_name("exp"))) double exp(double x);
__attribute__((import_module("Math"), import_name("log"))) double log(double x);
__attribute__((import_module("Math"), import_name("cos"))) double cos(double x);

/* stdio.h */
typedef struct FILE FILE;
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#define EOF (-1)
FILE *fopen(const char *path, const char *mode);
int fclose(FILE *f);
size_t fread(void *p, size_t size, size_t n, FILE *f);
size_t fwrite(const void *p, size_t size, size_t n, FILE *f);
int fseek(FILE *f, long off, int whence);
long ftell(FILE *f);
int snprintf(char *s, size_t n, const char *fmt, ...); /* %d and %s only */

/* setjmp.h: no wasm exceptions here, so a firmware fatal error (longjmp) traps, and the page restarts the module */
typedef int jmp_buf[1];
#define setjmp(b) ((void)(b), 0)
#define longjmp(b, v) ((void)(b), (void)(v), __builtin_trap())

/* pthread.h: types only (prose_sys.h); the functions are prose_web.c's sys_* stubs */
typedef int pthread_mutex_t, pthread_cond_t, pthread_t;

#endif
