/* 字幕のない音声に字幕を足す
 * 音を鳴らす関数（ALAudio.dll の PlaySound）で音の名前を見て、表に「voice|音の名前」があれば、
 * ゲームの字幕と同じ HUD.Message(…, 'Subtitle') を呼ぶ。字幕の入り切りの設定にもそのまま従う。
 * 「voice|音の名前@マップ」が空の文なら、そのマップではゲームが自分で字幕を出すので何もしない。
 * オブジェクトの中の位置は決め打ちせず、変数の名前から求める。
 */
#include "rune_jp.h"
typedef int (__fastcall *play_t)(void*, void*, void*, int, void*, float, float, float, float, float, float, int);
static play_t o_play;
static void *(__fastcall *e_func)(void*, void*, int, int);
static void (__fastcall *e_proc)(void*, void*, void*, void*, void*);
static int *(__fastcall *e_name)(int*, void*, const wchar_t*, int);
static void *(__cdecl *e_canvas)(void);
static int g_poff;                         /* UProperty の中の、変数の位置を持つ所 */

static int fname(const wchar_t *s) { int n = 0; e_name(&n, NULL, s, 1); return n; }
/* 変数の一覧をたどる: UStruct +0x28 親, +0x38 初めの変数, UField +0x2c 次 */
static uint8_t *find_prop(uint8_t *o, const wchar_t *s)
{
    int n = fname(s); uint8_t *c, *f;
    for (c = *(uint8_t**)(o + 0x24); c; c = *(uint8_t**)(c + 0x28))
        for (f = *(uint8_t**)(c + 0x38); f; f = *(uint8_t**)(f + 0x2c)) if (*(int*)(f + 0x20) == n) return f;
    return NULL;
}
static int prop_at(uint8_t *o, const wchar_t *s)
{
    uint8_t *p = find_prop(o, s);
    return p && g_poff ? *(int*)(p + g_poff) : -1;
}
static void *prop_ptr(uint8_t *o, const wchar_t *s)
{
    int k = o ? prop_at(o, s) : -1;
    return k > 0 && k < 0x2000 ? *(void**)(o + k) : NULL;
}
static int calibrate(uint8_t *o)
{
    uint8_t *a = find_prop(o, L"Outer"), *b = find_prop(o, L"Name"), *c = find_prop(o, L"Class");
    int k;
    if (!a || !b || !c) return 0;
    for (k = 0x28; k < 0x80; k += 4) if (*(int*)(a + k) == 0x18 && *(int*)(b + k) == 0x20 && *(int*)(c + k) == 0x24) { g_poff = k; return 1; }
    return 0;
}
static uint8_t *find_hud(void)
{
    struct { uint8_t **data; int num, max; } *objs = (void*)GetProcAddress(g_core, "?GObjObjects@UObject@@0V?$TArray@PAVUObject@@@@A");
    void *cc = e_canvas(); int i;
    for (i = 0; objs && i < objs->num; i++) {
        uint8_t *o = objs->data[i], *v, *p;
        if (!o || *(void**)(o + 0x24) != cc) continue;
        if (!g_poff && !calibrate(o)) { dbg("VOICE calibrate failed\n"); return NULL; }
        v = (uint8_t*)prop_ptr(o, L"Viewport"); dbg("VOICE canvas %ls viewport at %d = %p\n", obj_name(o), prop_at(o, L"Viewport"), v); if (!v) continue;
        p = (uint8_t*)prop_ptr(v, L"Actor"); dbg("VOICE actor at %d = %p\n", prop_at(v, L"Actor"), p); if (!p) continue;
        return (uint8_t*)prop_ptr(p, L"myHUD");
    }
    return NULL;
}
static void subtitle(const wchar_t *snd)
{
    char key[96]; const uint16_t *t; uint8_t *hud, *o; void *f; int i, n;
    static wchar_t buf[512];
    struct { void *pri; fstr_t s; int type; int pad[8]; } a;
    for (i = 0; snd[i] && i < 40; i++) key[6 + i] = (char)snd[i];
    memcpy(key, "voice|", 6); n = i + 6; key[n] = 0;
    t = key_text(key);
    if (!t || !*t) return;
    hud = find_hud();
    if (!hud) { dbg("VOICE no hud %ls\n", snd); return; }
    for (o = hud; *(uint8_t**)(o + 0x18); o = *(uint8_t**)(o + 0x18));
    { const wchar_t *m = obj_name(o); const uint16_t *u; key[n++] = '@'; for (i = 0; m[i] && n < 94; i++) key[n++] = (char)m[i]; key[n] = 0; u = key_text(key); if (u && !*u) return; }
    f = e_func(hud, NULL, fname(L"Message"), 0);
    if (!f) return;
    lstrcpynW(buf, (const wchar_t*)t, 512);
    memset(&a, 0, sizeof a);
    a.s.data = (uint16_t*)buf; a.s.num = a.s.max = lstrlenW(buf) + 1; a.type = fname(L"Subtitle");
    dbg("VOICE %s %ls\n", key, buf);
    e_proc(hud, NULL, f, &a, NULL);
}
static int __fastcall my_play(void *self, void *edx, void *actor, int id, void *snd, float x, float y, float z, float vol, float rad, float pitch, int h)
{
    int r = o_play(self, edx, actor, id, snd, x, y, z, vol, rad, pitch, h);
#ifdef RUNEJP_TEST
    if (snd) test_text("S", NULL, (const uint16_t*)obj_name(snd));
#endif
    if (snd) subtitle(obj_name(snd));
    return r;
}
void voice_hook(void)
{
    e_func = (void*)GetProcAddress(g_core, "?FindFunction@UObject@@QAEPAVUFunction@@VFName@@H@Z");
    e_proc = (void*)GetProcAddress(g_core, "?ProcessEvent@UObject@@UAEXPAVUFunction@@PAX1@Z");
    e_name = (void*)GetProcAddress(g_core, "??0FName@@QAE@PB_WW4EFindName@@@Z");
    e_canvas = (void*)GetProcAddress(g_eng, "?StaticClass@UCanvas@@SAPAVUClass@@XZ");
    dbg("voice: %p %p %p %p\n", e_func, e_proc, e_name, e_canvas);
}
/* 音の DLL はこの DLL より後に読み込まれるので、Localize が呼ばれたときに見に来る */
void voice_late(void)
{
    static int done; HMODULE m;
    if (done || !e_func || !e_proc || !e_name || !e_canvas || !(m = GetModuleHandleW(L"ALAudio.dll"))) return;
    done = 1;
    hook(exp_code(m, "?PlaySound@UALAudioSubsystem@@UAEHPAVAActor@@HPAVUSound@@VFVector@@MMMH@Z"), my_play, (void**)&o_play);
}
#ifdef RUNEJP_TEST
void voice_test(const wchar_t *w)      /* 音の名前、または「=文」 */
{
    if (*w != '=') { subtitle(w); return; }
    { static wchar_t b[1024]; uint8_t *hud = find_hud(); void *f = hud ? e_func(hud, NULL, fname(L"Message"), 0) : NULL;
      struct { void *pri; fstr_t s; int type; int pad[8]; } a; memset(&a, 0, sizeof a);
      if (!f) return;
      lstrcpynW(b, w + 1, 1024); a.s.data = (uint16_t*)b; a.s.num = a.s.max = lstrlenW(b) + 1; a.type = fname(L"Subtitle"); e_proc(hud, NULL, f, &a, NULL); }
}
#endif
