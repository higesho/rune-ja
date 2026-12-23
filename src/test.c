/* 試験版だけ: 記録、窓の名前、外からの命令（RNJP_TEST のフォルダの cmd.txt を 1 行ずつゲームのコンソール命令として実行） */
#include "rune_jp.h"
#ifdef RUNEJP_TEST
static wchar_t t_dir[MAX_PATH]; static FILE *g_log; static CRITICAL_SECTION cs;
void dbg(const char *fmt, ...)
{
    va_list ap; char b[4096]; wchar_t w[4096]; char u[8192]; int n;
    if (!t_dir[0]) return;
    EnterCriticalSection(&cs);
    if (!g_log) { wchar_t p[MAX_PATH]; wsprintfW(p, L"%s\\jp.log", t_dir); g_log = _wfopen(p, L"wb"); }
    (void)b; { wchar_t wf[512]; MultiByteToWideChar(CP_UTF8, 0, fmt, -1, wf, 512);
      { wchar_t *q = wf; while ((q = wcsstr(q, L"%s")) != NULL) { memmove(q + 3, q + 2, (wcslen(q + 2) + 1) * 2); q[1] = L'h'; q[2] = L's'; q += 3; } }
      va_start(ap, fmt); _vsnwprintf(w, 4095, wf, ap); va_end(ap); w[4095] = 0; }
    n = WideCharToMultiByte(CP_UTF8, 0, w, -1, u, sizeof u, NULL, NULL);
    if (g_log && n > 0) { fwrite(u, 1, n - 1, g_log); fflush(g_log); }
    LeaveCriticalSection(&cs);
}
int g_trace = 0;
static uint64_t seen[8192];
void test_text(const char *kind, void *font, const uint16_t *s)
{
    uint64_t h = 1469598103934665603ull ^ (uintptr_t)font; const uint16_t *p; int i;
    if (!s || !*s) return;
    for (p = s; *p; p++) h = (h ^ *p) * 1099511628211ull;
    for (i = 0; i < 16; i++) { uint64_t *q = &seen[(h + i) & 8191]; if (*q == h) return; if (!*q) { *q = h; break; } }
    dbg("%s\t%ls\t%ls\n", kind, obj_name(font), s);
}
typedef void (__fastcall *tick_t)(void*, void*); static tick_t o_tick;
static BOOL CALLBACK ew(HWND h, LPARAM l)
{
    DWORD p; wchar_t t[64], c[64];
    GetWindowThreadProcessId(h, &p);
    if (p == GetCurrentProcessId() && IsWindowVisible(h) && !GetWindow(h, GW_OWNER)) {
        wsprintfW(t, L"RUNEJP-TEST %u", p); GetWindowTextW(h, c, 64);
        if (lstrcmpW(t, c)) SetWindowTextW(h, t);
    }
    return TRUE;
}
static void __fastcall my_tick(uint8_t *client, void *edx)
{
    static DWORD last; wchar_t p[MAX_PATH]; FILE *f;
    o_tick(client, edx);
    if (GetTickCount() - last < 100) return;
    last = GetTickCount();
    EnumWindows(ew, 0);
    wsprintfW(p, L"%s\\cmd.txt", t_dir);
    if (GetFileAttributesW(p) != INVALID_FILE_ATTRIBUTES && (f = _wfopen(p, L"rb")) != NULL) {
        char l[1024]; HMODULE wd = GetModuleHandleW(L"WinDrv.dll"); void *vt = (void*)GetProcAddress(wd, "??_7UWindowsViewport@@6BFExec@@@");
        void **glog = (void**)GetProcAddress(g_core, "?GLog@@3PAVFOutputDevice@@A");
        char all[8][1024]; int n = 0, i, k;
        while (n < 8 && fgets(l, 1024, f)) { l[strcspn(l, "\r\n")] = 0; strcpy(all[n++], l); }
        fclose(f); DeleteFileW(p);
        for (i = 0; i < n; i++) if (!strncmp(all[i], "jp ", 3)) {
            extern void voice_test(const wchar_t*); wchar_t w[1024]; MultiByteToWideChar(CP_UTF8, 0, all[i] + 3, -1, w, 1024); if (!lstrcmpW(w, L"trace")) g_trace = 1; else voice_test(w);
        } else for (k = 0x28; k < 0x60; k += 4) {       /* client->Viewports(0) */
            struct { uint8_t **d; int n, m; } *vp = (void*)(client + k);
            int o;
            if (IsBadReadPtr(vp->d, 4) || vp->n != 1 || IsBadReadPtr(vp->d[0], 0x200)) continue;
            for (o = 0; o < 0x100; o += 4) if (*(void**)(vp->d[0] + o) == vt) {
                wchar_t w[512]; void *fx = vp->d[0] + o; int r;
                MultiByteToWideChar(CP_UTF8, 0, all[i], -1, w, 512);
                r = ((int(__fastcall*)(void*, void*, const wchar_t*, void*))(*(void***)fx)[0])(fx, NULL, w, *glog);
                dbg("EXEC %ls -> %d\n", w, r); k = 0x1000; break;
            }
        }
    }
}
void test_init(void)
{
    InitializeCriticalSection(&cs);
    GetEnvironmentVariableW(L"RNJP_TEST", t_dir, MAX_PATH);
}
void test_late(void)
{
    static int done; HMODULE wd = GetModuleHandleW(L"WinDrv.dll");
    if (done || !wd) return;
    done = 1;
    hook(exp_code(wd, "?Tick@UWindowsClient@@UAEXXZ"), my_tick, (void**)&o_tick);
}
#endif
