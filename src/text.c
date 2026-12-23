/* 文章: Localize の差し替えと、描くときの置き換え
 * patch.bin: 'RNJ1', u32 訳の数, u32 描く文の数, u32 文字の絵の位置, u32 同 圧縮後の大きさ, u32 同 元の大きさ,
 *   {u64 キーのハッシュ, u32 文の位置, u32 0} × 訳（昇順）, 同 × 描く文（昇順）, 文（UTF-16, 0 終わり）…
 *   キー = 小文字の「パッケージ|節|キー」。描く文のキーは英文そのもの（英文は入れずにハッシュだけを持つ）。
 */
#include "rune_jp.h"
typedef struct { uint64_t h; uint32_t off, pad; } ent_t;
static const uint8_t *g_b; static const ent_t *g_loc, *g_drw; static uint32_t g_nloc, g_ndrw;

#define FNV0 0xcbf29ce484222325ull
static uint64_t fnv(uint64_t h, const uint16_t *s, int lower)
{
    for (; *s; s++) {
        uint16_t c = *s;
        if (lower && c >= 'A' && c <= 'Z') c += 32;
        h = (h ^ (c & 0xff)) * 0x100000001b3ull; h = (h ^ (c >> 8)) * 0x100000001b3ull;
    }
    return h;
}
static const uint16_t *look(const ent_t *t, uint32_t n, uint64_t h)
{
    uint32_t a = 0, b = n;
    while (a < b) { uint32_t m = (a + b) / 2; if (t[m].h < h) a = m + 1; else b = m; }
    return a < n && t[a].h == h ? (const uint16_t*)(g_b + t[a].off) : NULL;
}
static const uint16_t *loc_text(const uint16_t *pkg, const uint16_t *sec, const uint16_t *key)
{
    static const uint16_t bar[2] = {'|', 0};
    return look(g_loc, g_nloc, fnv(fnv(fnv(fnv(fnv(FNV0, pkg, 1), bar, 0), sec, 1), bar, 0), key, 1));
}
const uint16_t *key_text(const char *key)
{
    uint16_t w[64]; int i;
    for (i = 0; key[i] && i < 63; i++) w[i] = (uint8_t)key[i];
    w[i] = 0;
    return look(g_loc, g_nloc, fnv(FNV0, w, 1));
}
int text_load(const uint8_t *b, uint32_t len)
{
    const uint32_t *h = (const uint32_t*)b;
    g_b = b; g_nloc = h[1]; g_ndrw = h[2];
    g_loc = (const ent_t*)(b + 24); g_drw = g_loc + g_nloc;
    font_data(b + h[3], h[4], h[5], crc32b(b + h[3], h[4]));
    dbg("patch: %u loc, %u draw, %u bytes\n", g_nloc, g_ndrw, len);
    return 1;
}

typedef const uint16_t *(__cdecl *loc_t)(const uint16_t*, const uint16_t*, const uint16_t*, const uint16_t*, int);
static loc_t o_loc;
/* 入れ直しの途中だけ使う。先に読み込まれたクラスは、親から受け継いだ文を英語のまま写し持っている。
   自分の項目が無く、中身が親の英語と同じときだけ、親の訳を返す */
static uint8_t *g_recls;
static int has_str(uint8_t *c, const wchar_t *e)
{
    uint8_t *d = *(uint8_t**)(c + 0x4d4); int n = *(int*)(c + 0x4d8), i, l = lstrlenW(e) + 1;
    for (i = 0x28; i + 12 <= n; i += 4) {
        fstr_t *f = (fstr_t*)(d + i);
        if (f->num == l && f->max >= l && f->data && !IsBadReadPtr(f->data, l * 2) && !memcmp(f->data, e, l * 2)) return 1;
    }
    return 0;
}
static const uint16_t *inherited(const uint16_t *key, const uint16_t *lang)
{
    uint8_t *c; const uint16_t *t, *e; wchar_t sec[64], pkg[64];
    for (c = *(uint8_t**)(g_recls + 0x28); c; c = *(uint8_t**)(c + 0x28)) {
        uint8_t *o = *(uint8_t**)(c + 0x18);
        if (!o) return NULL;
        lstrcpynW(sec, obj_name(c), 64); lstrcpynW(pkg, obj_name(o), 64);
        t = loc_text((uint16_t*)pkg, (uint16_t*)sec, key); e = o_loc((uint16_t*)sec, key, (uint16_t*)pkg, lang, 1);
        if (!e || !*e) { if (t) return NULL; continue; }
        if (!t || !has_str(g_recls, (wchar_t*)e)) return NULL;
        dbg("INHERIT %ls.%ls <- %ls\n", obj_name(g_recls), key, sec);
        return t;
    }
    return NULL;
}
static const uint16_t *__cdecl my_loc(const uint16_t *sec, const uint16_t *key, const uint16_t *pkg, const uint16_t *lang, int opt)
{
    voice_late();
#ifdef RUNEJP_TEST
    { extern void test_late(void); test_late(); }
#endif
    if (sec && key && pkg) {
        const uint16_t *t = loc_text(pkg, sec, key);
        if (t) return t;
        if (g_recls) {
            const uint16_t *own = o_loc(sec, key, pkg, lang, 1);
            if ((!own || !*own) && (t = inherited(key, lang)) != NULL) return t;
        }
#ifdef RUNEJP_TEST
        t = o_loc(sec, key, pkg, lang, opt);
        if (t && *t && t[0] != '<') dbg("NOLOC\t%ls\t%ls\t%ls\t%ls\n", pkg, sec, key, t);
        return t;
#endif
    }
    return o_loc(sec, key, pkg, lang, opt);
}

/* セーブの名前「題 12:05 December 24」（ゲームが英語のまま保存する）を描くときだけ日本語にする */
static const uint16_t *save_name(const uint16_t *t)
{
    static uint16_t out[8][256]; static int turn;
    static const char *mon[12] = {"January","February","March","April","May","June","July","August","September","October","November","December"};
    uint16_t title[128], *o; const uint16_t *e, *p, *day, *month, *tm, *j; int n = lstrlenW((const wchar_t*)t), m, k, net = 0;
    if (n < 10 || n > 120) return NULL;
    e = t + n;
    for (p = e; p > t && p[-1] >= '0' && p[-1] <= '9'; p--);
    day = p; if (p == e || p <= t + 1 || p[-1] != ' ') return NULL;
    for (p -= 1; p > t && p[-1] != ' '; p--);
    month = p;
    for (m = 0; m < 12; m++) { k = (int)strlen(mon[m]); if (day - 1 - month == k) { int i; for (i = 0; i < k && month[i] == (uint8_t)mon[m][i]; i++); if (i == k) break; } }
    if (m == 12 || p <= t + 1) return NULL;
    for (p -= 1; p > t && p[-1] != ' '; p--);
    tm = p; if (p <= t || *p < '0' || *p > '9') return NULL;
    if (!memcmp(t, L"Net:", 8)) { t += 4; net = 1; }
    n = (int)(tm - 1 - t); if (n <= 0 || n > 127) return NULL;
    memcpy(title, t, n * 2); title[n] = 0;
    j = look(g_drw, g_ndrw, fnv(FNV0, title, 0)); if (!j) j = title;
    o = out[turn++ & 7];
    {   /* 時刻は「12:05」、月日は「12月24日」 */
        wchar_t tbuf[16]; int h = 0, mi = 0;
        for (p = tm; *p >= '0' && *p <= '9'; p++) h = h * 10 + *p - '0';
        while (*p && (*p < '0' || *p > '9')) p++;
        for (; *p >= '0' && *p <= '9'; p++) mi = mi * 10 + *p - '0';
        wsprintfW(tbuf, L"%d:%02d", h, mi);
        wsprintfW((wchar_t*)o, L"%s%s  %d月%.2s日  %s", net ? L"Net:" : L"", (const wchar_t*)j, m + 1, (const wchar_t*)day, tbuf);
    }
    return o;
}
/* 「あと 5 個」のように数が入る文: 初めの数を %i に戻して引き、訳の %i に数を入れる */
static const uint16_t *num_text(const uint16_t *t)
{
    static uint16_t out[4][256]; static int turn;
    uint16_t k[128], num[12], *o; const uint16_t *j, *p, *q; int a, n, i;
    for (p = t; *p && (*p < '0' || *p > '9'); p++);
    for (q = p; *q >= '0' && *q <= '9'; q++);
    a = (int)(p - t); n = (int)(q - p);
    if (!n) {   /* Counter は 1〜6 を英単語で入れる */
        static const wchar_t *const w[6] = { L"one", L"two", L"three", L"four", L"five", L"six" };
        for (p = t; *p && !n; p++) {
            if (p > t && ((p[-1] | 32) >= 'a' && (p[-1] | 32) <= 'z')) continue;
            for (i = 0; i < 6; i++) {
                int l = lstrlenW(w[i]);
                if (!memcmp(p, w[i], 2) && lstrlenW((const wchar_t*)p) >= l && !memcmp(p, w[i], l * 2) && !((p[l] | 32) >= 'a' && (p[l] | 32) <= 'z')) { n = 1; q = p + l; a = (int)(p - t); num[0] = (uint16_t)('1' + i); break; }
            }
        }
        if (!n || a > 60 || lstrlenW((const wchar_t*)q) > 60) return NULL;
        num[1] = 0;
        goto have;
    }
    if (n > 10 || a > 60 || lstrlenW((const wchar_t*)q) > 60) return NULL;
    memcpy(num, p, n * 2); num[n] = 0;
have:
    memcpy(k, t, a * 2); k[a] = '%'; k[a + 1] = 'i'; lstrcpyW((wchar_t*)k + a + 2, (const wchar_t*)q);
    j = look(g_drw, g_ndrw, fnv(FNV0, k, 0));
    if (!j || lstrlenW((const wchar_t*)j) > 200) return NULL;
    o = out[turn++ & 3];
    for (i = 0; *j; ) {
        if (j[0] == '%' && j[1] == 'i') { lstrcpyW((wchar_t*)o + i, (wchar_t*)num); i += n; j += 2; }
        else o[i++] = *j++;
    }
    o[i] = 0;
    return o;
}
const uint16_t *draw_sub(const uint16_t *t)
{
    const uint16_t *j;
    if (!t || !*t || !g_ndrw) return t;
    j = look(g_drw, g_ndrw, fnv(FNV0, t, 0));
    if (!j) j = save_name(t);
    if (!j) j = num_text(t);
    if (!j && !memcmp(t, L"Author: ", 4) && !wcsncmp((const wchar_t*)t, L"Author: ", 8)) {
        static uint16_t au[200];
        lstrcpyW((wchar_t*)au, L"\u4f5c\u8005\uff1a"); lstrcpynW((wchar_t*)au + 3, (const wchar_t*)t + 8, 190); j = au;
    }
    if (!j && t[0] > 0xFF) {     /* 「見出し：英語名」。見出しの字の間には折り返し用の空白が入っている */
        static uint16_t rs[4][256]; static int turn; const uint16_t *m = t, *q; int c = 0, n = 0;
        for (; *m && *m != 0xFF1A && c < 40; m++, c++);
        if (*m == 0xFF1A) {
            for (q = m + 1; *q == ' '; q++);
            q = *q ? look(g_drw, g_ndrw, fnv(FNV0, q, 0)) : NULL;
            if (q) {
                uint16_t *o = rs[turn++ & 3];
                for (c = 0; t + c <= m; c++) if (t[c] != ' ') o[n++] = t[c];
                lstrcpynW((wchar_t*)o + n, (const wchar_t*)q, 200); j = o;
            }
        }
    }
    return j ? j : t;
}

/* ゲームは文字列を使い回しの領域（appStaticString1024、数本を順番に使う）で受け渡しする。
 * ゲームの処理の途中（この DLL の読み込み中）に翻訳の読み直しをすると、使っている最中の文字列を上書きしてしまうので、中身と順番を元に戻す */
typedef wchar_t *(__cdecl *sstr_t)(void);
static wchar_t *g_ring[257], *g_ringsave; static int g_nring;
static void ring_save(sstr_t f)
{
    int i;
    for (g_nring = 0; g_nring < 257; g_nring++) {
        wchar_t *p = f();
        if (g_nring && p == g_ring[0]) break;
        g_ring[g_nring] = p;
    }
    if (g_nring == 257) { g_nring = 0; return; }
    g_ringsave = (wchar_t*)VirtualAlloc(NULL, g_nring * 2048, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (g_ringsave) for (i = 0; i < g_nring; i++) memcpy(g_ringsave + i * 1024, g_ring[i], 2048);
    dbg("static strings: %d\n", g_nring);
}
static void ring_restore(sstr_t f)
{
    int i;
    if (!g_nring || !g_ringsave) return;
    for (i = 0; i < 600 && f() != g_ring[g_nring - 1]; i++);
    for (i = 0; i < g_nring; i++) memcpy(g_ring[i], g_ringsave + i * 1024, 2048);
    VirtualFree(g_ringsave, 0, MEM_RELEASE);
}

/* この DLL より先に読み込まれたクラス（Engine.u など）の既定値に、訳を入れ直す */
void text_reload_classes(void)
{
    struct { uint8_t **data; int num, max; } *objs = (void*)GetProcAddress(g_core, "?GObjObjects@UObject@@0V?$TArray@PAVUObject@@@@A");
    void *(__cdecl *cc)(void) = (void*)GetProcAddress(g_core, "?StaticClass@UClass@@SAPAV1@XZ");
    void (__fastcall *ll)(void*, void*, int, void*) = (void*)GetProcAddress(g_core, "?LoadLocalized@UObject@@QAEXHPAVUClass@@@Z");
    sstr_t ss = (sstr_t)GetProcAddress(g_core, "?appStaticString1024@@YAPA_WXZ");
    void *uclass; int i, n = 0;
    if (!objs || !cc || !ll || !ss) return;
    ring_save(ss);
    uclass = cc();
    for (i = 0; i < objs->num; i++) {
        uint8_t *c = objs->data[i];
        if (!c || *(void**)(c + 0x24) != uclass || !(c[0x484] & 0x20)) continue;
        if (*(int*)(c + 0x4d8) < 0x28 || !*(void**)(c + 0x4d4)) continue;
        g_recls = c; ll(*(void**)(c + 0x4d4), NULL, 0, c); g_recls = NULL;
        n++;
    }
    ring_restore(ss);
    dbg("reloaded %d classes of %d objects\n", n, objs->num);
}
void text_hook(void)
{
    hook(exp_code(g_core, "?Localize@@YAPB_WPB_W000H@Z"), my_loc, (void**)&o_loc);
}
