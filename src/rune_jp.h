#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "minhook/include/MinHook.h"
typedef struct { uint16_t *data; int num, max; } fstr_t;      /* FString（num は終わりの 0 を含む） */
extern wchar_t g_dir[MAX_PATH];
extern HMODULE g_core, g_eng;
#ifdef RUNEJP_TEST
void dbg(const char *fmt, ...);
void test_text(const char *kind, void *font, const uint16_t *s);
void test_init(void);
#else
#define dbg(...) ((void)0)
#define test_text(...) ((void)0)
#endif
/* rune_jp.c */
void *exp_code(HMODULE m, const char *name);
int hook(void *at, void *to, void **orig);
uint8_t *sig_find(HMODULE m, const char *sig);
/* text.c */
int text_load(const uint8_t *b, uint32_t len);
void text_hook(void);
void text_reload_classes(void);
const uint16_t *draw_sub(const uint16_t *t);
const uint16_t *key_text(const char *key);
/* font.c */
void font_hook(void);
void font_data(const uint8_t *z, uint32_t zlen, uint32_t raw, uint32_t crc);
void *gm_malloc(DWORD n);
void *gm_realloc(void *p, DWORD n);
const wchar_t *obj_name(void *o);
extern void *(__cdecl *e_findobj)(void*, void*, const wchar_t*, int);
/* voice.c */
void voice_hook(void);
void voice_late(void);
long zinflate(const uint8_t *in, size_t inlen, uint8_t *out, size_t outlen);
uint32_t crc32b(const uint8_t *p, uint32_t n);
#define IDR_PATCH 101
