/* 日本語の字
 * UFont（Engine.dll, Unicode 版）: +0x28 CharactersPerPage, +0x2c Pages (TArray<FFontPage>), +0x38 CharRemap (TMap<WORD,WORD>:
 *   +0x38 対の配列 {次, 字, 番号}, +0x44 ハッシュの表, +0x48 同 大きさ), +0x4c IsRemapped。
 *   FFontPage = {UTexture*, TArray<{StartU, StartV, USize, VSize}>} 16 バイト。
 * ゲームは字を描く関数の中に対応表の検索を展開しているので、検索の関数を差し替えるだけでは足りない。
 * そこで、日本語を描こうとしたフォントに、日本語のページと本物の対応表を足す。
 * 折り返し: ゲームは空白でしか折り返さないので、訳文の日本語の字の間には空白が入れてある。
 *   幅を測るときは「日本語の字のすぐ後の空白」を幅 0 の字にし、描くときは文字列から取り除く。
 */
#include "rune_jp.h"
typedef uint16_t *(__fastcall *find_t)(void*, void*, const uint16_t*);
typedef void (__cdecl *wprint_t)(void*, int, int*, int*, uint8_t*, int, const uint16_t*);
typedef int (__cdecl *dstr_t)(DWORD, void*, uint8_t*, int, int, const uint16_t*, DWORD, DWORD, DWORD, DWORD, int, int);
static find_t o_find; static wprint_t o_wprint; static dstr_t o_dstr;
static void ***e_gmalloc; static void *(__cdecl *e_loadpkg)(void*, const wchar_t*, DWORD); void *(__cdecl *e_findobj)(void*, void*, const wchar_t*, int);
static void *(__cdecl *e_fontclass)(void); static void (__fastcall *e_addroot)(void*, void*);
static struct { uint8_t **data; int num, max; } *e_names;

#define FT_CPP(f)   (*(int*)((f) + 0x28))
#define FT_PAGES(f) (*(uint8_t**)((f) + 0x2c))
#define FT_NPAGE(f) (*(int*)((f) + 0x30))
#define FT_MAXP(f)  (*(int*)((f) + 0x34))
#define FT_REMAP(f) (*(int*)((f) + 0x4c))
typedef struct { int next; uint16_t key, val; } pair_t;
typedef struct { pair_t *pair; int num, max; int *hash; int nhash; } tmap_t;
#define FT_MAP(f)   ((tmap_t*)((f) + 0x38))

void *gm_malloc(DWORD n) { void *m = *e_gmalloc; return ((void*(__fastcall*)(void*, void*, DWORD, const wchar_t*))(*(void***)m)[0])(m, NULL, n, L"RNJP"); }
void *gm_realloc(void *p, DWORD n) { void *m = *e_gmalloc; return ((void*(__fastcall*)(void*, void*, void*, DWORD, const wchar_t*))(*(void***)m)[1])(m, NULL, p, n, L"RNJP"); }
const wchar_t *obj_name(void *o)
{
    int i = o ? *(int*)((uint8_t*)o + 0x20) : -1;
    return e_names && i >= 0 && i < e_names->num && e_names->data[i] ? (const wchar_t*)(e_names->data[i] + 0xc) : L"?";
}

/* 日本語のフォント（書体 G = ゴシック, S = 明朝。数字は字の高さ） */
typedef struct { wchar_t kind; int h; uint8_t *f; } jf_t;
static jf_t g_jf[] = {{L'G',12},{L'G',17},{L'G',24},{L'G',36},{L'G',50},{L'S',18},{L'S',21},{L'S',26},{L'S',29},{L'S',36},{L'S',52}};
#define NJF (sizeof g_jf / sizeof g_jf[0])
static int g_loaded; static wchar_t g_upath[MAX_PATH];
static const uint8_t *g_z; static uint32_t g_zlen, g_raw, g_zcrc;
void font_data(const uint8_t *z, uint32_t zlen, uint32_t raw, uint32_t crc) { g_z = z; g_zlen = zlen; g_raw = raw; g_zcrc = crc; }

/* 字の絵のパッケージを %LOCALAPPDATA%\RUNE_JP に書き出す（あって大きさが合えばそのまま使う） */
static int extract_u(void)
{
    WIN32_FILE_ATTRIBUTE_DATA a; wchar_t tmp[MAX_PATH]; uint8_t *b; HANDLE h; DWORD w = 0;
    wsprintfW(g_upath, L"%s\\RNJP_%08X.u", g_dir, g_zcrc);
    if (GetFileAttributesExW(g_upath, GetFileExInfoStandard, &a) && a.nFileSizeLow == g_raw) return 1;
    b = (uint8_t*)VirtualAlloc(NULL, g_raw, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!b) return 0;
    if (zinflate(g_z, g_zlen, b, g_raw) != (long)g_raw) { VirtualFree(b, 0, MEM_RELEASE); return 0; }
    wsprintfW(tmp, L"%s\\RNJP_%u.tmp", g_dir, GetCurrentProcessId());
    h = CreateFileW(tmp, GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, 0, NULL);
    if (h != INVALID_HANDLE_VALUE) { WriteFile(h, b, g_raw, &w, NULL); CloseHandle(h); }
    VirtualFree(b, 0, MEM_RELEASE);
    if (w != g_raw) { DeleteFileW(tmp); return 0; }
    if (!MoveFileExW(tmp, g_upath, MOVEFILE_REPLACE_EXISTING)) { DeleteFileW(tmp); return 0; }
    return 1;
}
static int load_fonts(void)
{
    void *pkg, *fc; unsigned i; int n = 0;
    if (g_loaded) return g_loaded > 0;
    g_loaded = -1;
    if (!extract_u()) { dbg("cannot write font package\n"); return 0; }
    pkg = e_loadpkg(NULL, g_upath, 0); fc = e_fontclass();
    dbg("font package %p %ls\n", pkg, g_upath);
    if (!pkg) return 0;
    for (i = 0; i < NJF; i++) {
        wchar_t nm[16]; wsprintfW(nm, L"J%c%d", g_jf[i].kind, g_jf[i].h);
        g_jf[i].f = (uint8_t*)e_findobj(fc, pkg, nm, 0);
        if (g_jf[i].f) { e_addroot(g_jf[i].f, NULL); n++; dbg("  %ls %p pages %d cpp %d map %d\n", nm, g_jf[i].f, FT_NPAGE(g_jf[i].f), FT_CPP(g_jf[i].f), FT_MAP(g_jf[i].f)->num); }
    }
    if (n) g_loaded = 1;
    return n > 0;
}

/* 日本語を足したフォントの記録 */
typedef struct { uint8_t *font, *pages; int total; uint16_t zero; } merged_t;
static merged_t g_mf[64]; static int g_nmf; static uint8_t *g_skip[64]; static int g_nskip;
static merged_t *find_merged(uint8_t *f)
{
    int i;
    for (i = 0; i < g_nmf; i++) if (g_mf[i].font == f) {
        if (FT_PAGES(f) == g_mf[i].pages && FT_NPAGE(f) == g_mf[i].total) return &g_mf[i];
        g_mf[i] = g_mf[--g_nmf];             /* 同じ場所に別のフォントが読み込まれた: 足し直す */
        return NULL;
    }
    return NULL;
}
static int font_height(uint8_t *f)
{
    int h = 0, p, c;
    for (p = 0; p < FT_NPAGE(f) && p < 16; p++) {
        uint8_t *pg = FT_PAGES(f) + p * 16; int nc = *(int*)(pg + 8), *ch = *(int**)(pg + 4);
        for (c = 0; c < nc; c++) if (ch[c * 4 + 3] > h) h = ch[c * 4 + 3];
    }
    return h;
}
static int has_glyph(uint8_t *f, int idx)
{
    int p = idx / FT_CPP(f), c = idx % FT_CPP(f);
    return p < FT_NPAGE(f) && c < *(int*)(FT_PAGES(f) + p * 16 + 8);
}
static jf_t *pick(uint8_t *f, int h)
{
    const wchar_t *n = obj_name(f); wchar_t kind = !wcsncmp(n, L"Rune", 4) ? L'S' : L'G';
    unsigned i; jf_t *b = NULL;
    for (i = 0; i < NJF; i++) if (g_jf[i].f && g_jf[i].kind == kind && (!b || abs(g_jf[i].h - h) < abs(b->h - h))) b = &g_jf[i];
    return b;
}
static void map_put(tmap_t *m, uint16_t k, uint16_t v)
{
    int b = k & (m->nhash - 1), i;
    for (i = m->hash[b]; i != -1; i = m->pair[i].next) if (m->pair[i].key == k) return;      /* もとからある対応を残す */
    m->pair[m->num].key = k; m->pair[m->num].val = v; m->pair[m->num].next = m->hash[b]; m->hash[b] = m->num++;
}
static merged_t *merge_font(uint8_t *f)
{
    merged_t *m; jf_t *j; uint8_t *jf, *data; tmap_t nm, *om, *jm; int i, k, h, n, cpp, jcpp, sub, total, keep;
    if (!f) return NULL;
    if ((m = find_merged(f)) != NULL) return m;
    for (i = 0; i < g_nskip; i++) if (g_skip[i] == f) return NULL;
    if (g_nmf >= 64 || !load_fonts()) return NULL;
    for (i = 0; i < (int)NJF; i++) if (g_jf[i].f == f) return NULL;
    cpp = FT_CPP(f); n = FT_NPAGE(f);
    if (cpp <= 0 || n <= 0) goto skip;
    h = font_height(f); j = pick(f, h);
    if (!j) goto skip;
    jf = j->f; jcpp = FT_CPP(jf); jm = FT_MAP(jf); om = FT_MAP(f);
    sub = (jcpp + cpp - 1) / cpp;            /* 日本語の 1 ページを、このフォントのページの大きさに合わせて分ける */
    total = n + FT_NPAGE(jf) * sub + 1;
    if ((long long)total * cpp > 65535) { dbg("too many pages\n"); goto skip; }
    data = (uint8_t*)gm_realloc(FT_PAGES(f), total * 16);
    if (!data) return NULL;
    memset(data + n * 16, 0, (total - n) * 16);
    for (i = 0; i < FT_NPAGE(jf); i++) {
        uint8_t *src = FT_PAGES(jf) + i * 16; int nc = *(int*)(src + 8);
        for (k = 0; k < sub; k++) {
            uint8_t *dst = data + (n + i * sub + k) * 16; int c = nc - k * cpp;
            if (c > cpp) c = cpp;
            *(void**)dst = *(void**)src;
            if (c <= 0) continue;
            *(void**)(dst + 4) = gm_malloc(c * 16); memcpy(*(void**)(dst + 4), *(uint8_t**)(src + 4) + k * cpp * 16, c * 16);
            *(int*)(dst + 8) = *(int*)(dst + 12) = c;
        }
    }
    {   /* 幅 0 の字が 1 つだけのページ */
        uint8_t *dst = data + (total - 1) * 16;
        *(void**)dst = *(void**)FT_PAGES(jf);
        *(void**)(dst + 4) = gm_malloc(16); memset(*(void**)(dst + 4), 0, 16);
        *(int*)(dst + 8) = *(int*)(dst + 12) = 1;
    }
    keep = FT_REMAP(f);                      /* もとの対応表が使われていたか */
    nm.max = jm->num + om->num + 256; nm.num = 0; nm.nhash = 4096;
    nm.pair = (pair_t*)gm_malloc(nm.max * sizeof(pair_t)); nm.hash = (int*)gm_malloc(nm.nhash * 4);
    memset(nm.hash, 0xff, nm.nhash * 4);
    if (keep) for (i = 0; i < om->num; i++) map_put(&nm, om->pair[i].key, om->pair[i].val);
    else for (i = 1; i < 256; i++) if (has_glyph(f, i)) map_put(&nm, (uint16_t)i, (uint16_t)i);
    for (i = 0; i < jm->num; i++) {
        int v = jm->pair[i].val, pg = v / jcpp, c = v % jcpp;
        map_put(&nm, jm->pair[i].key, (uint16_t)((n + pg * sub + c / cpp) * cpp + c % cpp));
    }
    FT_PAGES(f) = data; FT_NPAGE(f) = FT_MAXP(f) = total;
    *om = nm;
    FT_REMAP(f) = 1;
    m = &g_mf[g_nmf++];
    m->font = f; m->pages = data; m->total = total; m->zero = (uint16_t)((total - 1) * cpp);
    dbg("merged %ls (h %d, %d pages, cpp %d, remap %d) with J%c%d, map %d\n", obj_name(f), h, n, cpp, keep, j->kind, j->h, nm.num);
    return m;
skip:
    if (g_nskip < 64) g_skip[g_nskip++] = f;
    return NULL;
}

static int is_wide(uint16_t c) { return c >= 0x2010; }
static uint16_t g_prev;
static uint16_t *__fastcall my_find(void *map, void *edx, const uint16_t *key)
{
    if (*key == ' ' && is_wide(g_prev)) {
        merged_t *m = find_merged((uint8_t*)map - 0x38);
        g_prev = ' ';
        if (m) return &m->zero;
    }
    g_prev = *key;
    return o_find(map, edx, key);
}
static int has_wide(const uint16_t *s) { if (s) for (; *s; s++) if (*s >= 0x100) return 1; return 0; }
static void __cdecl my_wprint(void *cv, int style, int *xl, int *yl, uint8_t *font, int center, const uint16_t *text)
{
    text = draw_sub(text);
    if (has_wide(text)) merge_font(font);
    if (style) test_text("W", font, text);
    g_prev = 0;
    o_wprint(cv, style, xl, yl, font, center, text);
}
static int __cdecl my_dstr(DWORD fl, void *cv, uint8_t *font, int x, int y, const uint16_t *text, DWORD a, DWORD b, DWORD c, DWORD d, int clip, int amp)
{
    uint16_t buf[1024], *o = buf; const uint16_t *s; int i;
    text = draw_sub(text);
    if (!has_wide(text)) { test_text("D", font, text); return o_dstr(fl, cv, font, x, y, text, a, b, c, d, clip, amp); }
    merge_font(font);
    fl &= ~0x1000u;     /* PF_AlphaBlend: HUD の薄れの値が残り、プレイ中の字幕が透明になる（原作の不具合） */
    for (s = text, i = 0; *s && i < 1023; s++) {
        if (*s == ' ' && s > text && is_wide(s[-1])) continue;      /* 折り返しのための空白 */
        o[i++] = *s;
    }
    o[i] = 0;
    test_text("D", font, buf);
#ifdef RUNEJP_TEST
    { static DWORD t0; extern int g_trace; if (g_trace && GetTickCount() - t0 > 300) { t0 = GetTickCount(); dbg("AT %d,%d flags %X color %.2f %.2f %.2f %.2f len %d\n", x, y, fl, *(float*)&a, *(float*)&b, *(float*)&c, *(float*)&d, i); } }
#endif
    return o_dstr(fl, cv, font, x, y, buf, a, b, c, d, clip, amp);
}
/* execTextSize の、字の幅を足していく繰り返しの直前（xor esi,esi / lea ecx,[ecx] の 5 バイト）に割り込む。[ebp-0x48] が文字列 */
static void __cdecl on_textsize(fstr_t *s, uint8_t *canvas)
{
    const uint16_t *t;
    g_prev = 0;
    if (!s || !s->data || s->num < 2) return;
    t = draw_sub(s->data);
    if (t != s->data) {
        int n = lstrlenW((const wchar_t*)t) + 1; uint16_t *d = (uint16_t*)gm_realloc(s->data, n * 2);
        if (!d) return;
        memcpy(d, t, n * 2); s->data = d; s->num = s->max = n;
    }
    if (has_wide(s->data)) merge_font(*(uint8_t**)(canvas + 0x28));
}
static void __declspec(naked) ts_stub(void)
{
    __asm {
        pushad
        push edi
        lea eax, [ebp - 0x48]
        push eax
        call on_textsize
        add esp, 8
        popad
        xor esi, esi
        ret
    }
}
void font_hook(void)
{
    uint8_t *p; DWORD old;
    e_gmalloc = (void***)GetProcAddress(g_core, "?GMalloc@@3PAVFMalloc@@A");
    e_loadpkg = (void*)GetProcAddress(g_core, "?LoadPackage@UObject@@SAPAV1@PAV1@PB_WK@Z");
    e_findobj = (void*)GetProcAddress(g_core, "?StaticFindObject@UObject@@SAPAV1@PAVUClass@@PAV1@PB_WH@Z");
    e_addroot = (void*)GetProcAddress(g_core, "?AddToRoot@UObject@@QAEXXZ");
    e_names = (void*)GetProcAddress(g_core, "?Names@FName@@0V?$TArray@PAUFNameEntry@@@@A");
    e_fontclass = (void*)GetProcAddress(g_eng, "?StaticClass@UFont@@SAPAVUClass@@XZ");
    if (!e_gmalloc || !e_loadpkg || !e_findobj || !e_addroot || !e_fontclass) return;
    hook(sig_find(g_eng, "8B 44 24 04 0F B7 10 8B 41 10 56 0F B7 F2"), my_find, (void**)&o_find);
    hook(exp_code(g_eng, "?WrappedPrint@UCanvas@@AAAXW4ERenderStyle@@AAH1PAVUFont@@HPB_W@Z"), my_wprint, (void**)&o_wprint);
    hook(sig_find(g_eng, "81 EC B4 02 00 00 33 C0 53 55 8B AC 24 D4 02 00 00 56 57"), my_dstr, (void**)&o_dstr);
    p = sig_find(g_eng, "33 F6 8D 49 00 8D 4D B8 FF 15 ?? ?? ?? ?? 66 83 3C 70 00 74 ??");
    if (p && VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old)) {
        p[0] = 0xe8; *(int32_t*)(p + 1) = (int32_t)((uint8_t*)ts_stub - (p + 5));
        VirtualProtect(p, 5, old, &old); FlushInstructionCache(GetCurrentProcess(), p, 5);
    }
    dbg("textsize at %p\n", p);
}
