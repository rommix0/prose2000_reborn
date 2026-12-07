/* The speech library as WebAssembly (build.sh, index.html): the C library calls it needs, stubs for prose_sys.c (no
 * threads or sound device: the page plays the audio), and the calls the page makes. */
#include "prose.h"
#include "prose_sys.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define EXPORT(name) __attribute__((export_name(#name)))

/* ---- memory: power-of-two blocks, one free list per size, so freed blocks are reused and never split ---- */

extern unsigned char __heap_base;
static uintptr_t heap_top = (uintptr_t)&__heap_base;
static void *free_list[32];

void *malloc(size_t n)
{
	if (n > (1u << 30))
		return NULL;
	unsigned c = 4;
	while (((size_t)1 << c) < n + 8)
		c++;
	size_t *b = free_list[c];
	if (b)
		free_list[c] = *(void **)b;
	else {
		uintptr_t a = (heap_top + 7) & ~(uintptr_t)7, end = a + ((size_t)1 << c);
		size_t have = __builtin_wasm_memory_size(0) * 65536;
		if (end > have && __builtin_wasm_memory_grow(0, (end - have + 65535) / 65536) == (size_t)-1)
			return NULL;
		heap_top = end;
		b = (size_t *)a;
	}
	b[0] = c; /* 8 bytes of header keep the block 8-aligned */
	return b + 2;
}

void free(void *p)
{
	if (!p)
		return;
	size_t *b = (size_t *)p - 2;
	unsigned c = b[0];
	*(void **)b = free_list[c];
	free_list[c] = b;
}

void *calloc(size_t n, size_t size)
{
	if (size && n > (size_t)-1 / size)
		return NULL;
	void *p = malloc(n * size);
	if (p)
		memset(p, 0, n * size);
	return p;
}

void *realloc(void *p, size_t n)
{
	if (!p)
		return malloc(n);
	size_t old = ((size_t)1 << ((size_t *)p)[-2]) - 8;
	if (n <= old)
		return p;
	void *q = malloc(n);
	if (q) {
		memcpy(q, p, old);
		free(p);
	}
	return q;
}

_Noreturn void abort(void) { __builtin_trap(); }

/* ---- strings and the stdio the library touches ---- */

int memcmp(const void *a, const void *b, size_t n)
{
	const unsigned char *x = a, *y = b;
	for (; n; n--, x++, y++)
		if (*x != *y)
			return *x - *y;
	return 0;
}

size_t strlen(const char *s)
{
	const char *e = s;
	while (*e)
		e++;
	return e - s;
}

int strcmp(const char *a, const char *b)
{
	while (*a && *a == *b)
		a++, b++;
	return (unsigned char)*a - (unsigned char)*b;
}

int snprintf(char *s, size_t n, const char *fmt, ...)
{
	char tmp[16];
	size_t len = 0;
	va_list ap;
	va_start(ap, fmt);
	for (; *fmt; fmt++) {
		const char *put = fmt;
		size_t k = 1;
		if (*fmt == '%' && fmt[1] == 'd') {
			int v = va_arg(ap, int);
			unsigned u = v < 0 ? 0u - v : (unsigned)v;
			char *e = tmp + sizeof tmp;
			do
				*--e = '0' + u % 10;
			while (u /= 10);
			if (v < 0)
				*--e = '-';
			put = e, k = tmp + sizeof tmp - e, fmt++;
		} else if (*fmt == '%' && fmt[1] == 's')
			put = va_arg(ap, const char *), k = strlen(put), fmt++;
		for (size_t i = 0; i < k; i++, len++)
			if (len + 1 < n)
				s[len] = put[i];
	}
	va_end(ap);
	if (n)
		s[len < n ? len : n - 1] = 0;
	return (int)len;
}

FILE *fopen(const char *path, const char *mode) { (void)path, (void)mode; return NULL; }
int fclose(FILE *f) { (void)f; return EOF; }
size_t fread(void *p, size_t size, size_t n, FILE *f) { (void)p, (void)size, (void)n, (void)f; return 0; }
size_t fwrite(const void *p, size_t size, size_t n, FILE *f) { (void)p, (void)size, (void)n, (void)f; return 0; }
int fseek(FILE *f, long off, int whence) { (void)f, (void)off, (void)whence; return -1; }
long ftell(FILE *f) { (void)f; return -1; }

/* ---- prose_sys.h: one thread, no sound device (prose_speak returns PROSE_ERR_AUDIO_OPEN) ---- */

void sys_mutex_init(sys_mutex *m) { (void)m; }
void sys_mutex_destroy(sys_mutex *m) { (void)m; }
void sys_lock(sys_mutex *m) { (void)m; }
void sys_unlock(sys_mutex *m) { (void)m; }
void sys_cond_init(sys_cond *c) { (void)c; }
void sys_cond_destroy(sys_cond *c) { (void)c; }
void sys_cond_wait(sys_cond *c, sys_mutex *m) { (void)c, (void)m; }
void sys_cond_timed_wait(sys_cond *c, sys_mutex *m, int ms) { (void)c, (void)m, (void)ms; }
void sys_cond_broadcast(sys_cond *c) { (void)c; }
int sys_thread_start(sys_thread *t, void (*fn)(void *), void *arg) { (void)t, (void)fn, (void)arg; return -1; }
void sys_thread_join(sys_thread t) { (void)t; }
sys_thread_id sys_thread_self(void) { return 0; }
int sys_thread_equal(sys_thread_id a, sys_thread_id b) { return a == b; }
void sys_sleep_ms(int ms) { (void)ms; }
sys_mutex *sys_global_mutex(void) { static sys_mutex m; return &m; }
sys_audio *sys_audio_open(void) { return NULL; }
int sys_audio_write(sys_audio *a, const int16_t *pcm, size_t count) { (void)a, (void)pcm, (void)count; return -1; }
uint32_t sys_audio_played(sys_audio *a) { (void)a; return 0; }
uint32_t sys_audio_queued(sys_audio *a) { (void)a; return 0; }
void sys_audio_pause(sys_audio *a, int on) { (void)a, (void)on; }
void sys_audio_drop(sys_audio *a) { (void)a; }
void sys_audio_close(sys_audio *a) { (void)a; }

/* ---- the page's calls: one handle; speech goes into one growing buffer that the page reads ---- */

static prose_h handle;
static int16_t *pcm;
static size_t pcm_len, pcm_cap;

static int on_audio(prose_h h, const int16_t *p, size_t n, uint32_t pos, void *user)
{
	(void)h, (void)pos, (void)user;
	if (pcm_len + n > pcm_cap) {
		size_t cap = pcm_cap ? pcm_cap * 2 : 1 << 16;
		while (cap < pcm_len + n)
			cap *= 2;
		int16_t *q = realloc(pcm, cap * sizeof *q);
		if (!q)
			return 1;
		pcm = q, pcm_cap = cap;
	}
	memcpy(pcm + pcm_len, p, n * sizeof *p);
	pcm_len += n;
	return 0;
}

/* opens the firmware PROSE_V341 or PROSE_V11 (closing the one before); 0 or an error */
EXPORT(web_open) int web_open(int version)
{
	prose_close(handle);
	handle = NULL;
	return prose_open(&handle, version);
}

EXPORT(web_handle) prose_h web_handle(void) { return handle; }

/* speaks text (in memory from web_alloc) into the buffer: the number of samples, or an error */
EXPORT(web_speak) int32_t web_speak(const char *text)
{
	pcm_len = 0;
	return prose_speak_to_buffer(handle, text, NULL, 0, on_audio, NULL);
}

EXPORT(web_pcm) int16_t *web_pcm(void) { return pcm; }
EXPORT(web_alloc) void *web_alloc(size_t n) { return malloc(n); }
EXPORT(web_free) void web_free(void *p) { free(p); }
