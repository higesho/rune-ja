/*
 * Rune Classic 日本語化パッチ（実行時部分）
 * System フォルダに置く wsock32.dll（本物の wsock32.dll へ中継する。IpDrv.dll が読み込む。winmm は Steam が先に本物を読むので使えない）。ゲームのファイルは書き換えない。
 *  - 文章: Core.dll の Localize（翻訳ファイルの引き当て）を差し替え、「パッケージ|節|キー」の表から日本語を返す。
 *    マップの中の字幕（SpecialEventRune の Msg など）も同じ仕組みで訳される（text.c）。
 *  - 字: 日本語の字の絵のパッケージ RNJP.u を読み込み、ゲームの各フォントに足す（font.c）。
 *  - 番地は決め打ちしない: 書き出された名前と、伏せ字つきのバイト列で探す（Engine / Engine101 / Engine107 のどれでも動く）。
 */
#include "rune_jp.h"
void proxy_init(void);
wchar_t g_dir[MAX_PATH];
HMODULE g_core, g_eng;

uint32_t crc32b(const uint8_t *p, uint32_t n)
{
    uint32_t c = 0xffffffffu, k;
    while (n--) { c ^= *p++; for (k = 0; k < 8; k++) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1))); }
    return ~c;
}
void *exp_code(HMODULE m, const char *name)
{
    uint8_t *p = m ? (uint8_t*)GetProcAddress(m, name) : NULL;
    while (p && p[0] == 0xe9) p += 5 + *(int32_t*)(p + 1);
    if (!p) dbg("no export %s\n", name);
    return p;
}
int hook(void *at, void *to, void **orig)
{
    int r;
    if (!at) return 0;
    r = MH_CreateHook(at, to, orig);
    if (r == MH_OK) r = MH_EnableHook(at);
    dbg("hook %p -> %d\n", at, r);
    return r == MH_OK;
}
/* 実行できる節の中で、伏せ字（??）つきのバイト列が 1 か所だけに当たる所 */
uint8_t *sig_find(HMODULE m, const char *sig)
{
    uint8_t v[64], k[64], *hit = NULL, *b = (uint8_t*)m;
    int n = 0, i, hits = 0;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew);
    IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt);
    while (*sig && n < 64) {
        while (*sig == ' ') sig++;
        if (!*sig) break;
        if (sig[0] == '?') k[n] = 0, v[n] = 0; else { char t[3] = {sig[0], sig[1], 0}; k[n] = 1; v[n] = (uint8_t)strtoul(t, NULL, 16); }
        n++; sig += 2;
    }
    for (i = 0; i < nt->FileHeader.NumberOfSections; i++) if (s[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) {
        uint8_t *p = b + s[i].VirtualAddress, *e = p + s[i].Misc.VirtualSize - n;
        for (; p < e; p++) {
            int j;
            if (*p != v[0]) continue;
            for (j = 1; j < n; j++) if (k[j] && p[j] != v[j]) break;
            if (j == n) { hit = p; hits++; }
        }
    }
    if (hits != 1) { dbg("sig hits %d\n", hits); return NULL; }
    return hit;
}
static HMODULE find_mod(const wchar_t *base)
{
    static const wchar_t *v[] = {L"", L"101", L"107"};
    int i;
    for (i = 0; i < 3; i++) { wchar_t n[32]; HMODULE m; wsprintfW(n, L"%s%s.dll", base, v[i]); m = GetModuleHandleW(n); if (m) return m; }
    return NULL;
}
static void init(HMODULE self)
{
    HRSRC r = FindResourceA(self, MAKEINTRESOURCEA(IDR_PATCH), (LPCSTR)RT_RCDATA);
    const uint8_t *b;
    uint32_t len;
    g_core = find_mod(L"Core"); g_eng = find_mod(L"Engine");
    if (!r || !g_core || !g_eng) return;                 /* エディタや設定ツールなど、ゲーム以外では何もしない */
    if (!GetEnvironmentVariableW(L"LOCALAPPDATA", g_dir, MAX_PATH - 20)) return;
    lstrcatW(g_dir, L"\\RUNE_JP");
    CreateDirectoryW(g_dir, NULL);
#ifdef RUNEJP_TEST
    test_init();
    if (GetEnvironmentVariableW(L"RNJP_EN", NULL, 0)) { MH_Initialize(); return; }
#endif
    b = (const uint8_t*)LockResource(LoadResource(self, r)); len = SizeofResource(self, r);
    if (len < 32 || memcmp(b, "RNJ1", 4)) { dbg("no patch data\n"); return; }
    if (MH_Initialize() != MH_OK) return;
    text_load(b, len);
    text_hook();
    font_hook();
    voice_hook();
    text_reload_classes();                               /* この DLL より先に読み込まれたクラスの既定値 */
}
BOOL WINAPI DllMain(HINSTANCE h, DWORD reason, LPVOID r)
{
    (void)r;
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(h);
        proxy_init();
        init(h);
    }
    return TRUE;
}
