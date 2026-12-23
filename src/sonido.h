// CPEX Rollback: rollback para BlazBlue Chronophantasma Extend (Steam). GPL-3.0, ver LICENSE.
// Sonido: que un rollback no repita lo que ya sono, y que las voces duren lo mismo al rehacer.
#pragma once

// ---- Sonido (XACT). Al jugar se anota lo que pide cada frame; al rehacerlo, lo que ya sono no se repite y se devuelve
// la misma respuesta. Si la correccion pide un sonido nuevo, suena.
static u32 g_sv[23];
static bool SndLive() { return g_snd && g_replay < 0 && g_in && GetCurrentThreadId() == g_tid; }
static Snd* SndFind(char op, u32 bank, u32 key) {
    for (auto& x : *g_snd)
        if (!x.used && x.op == op && x.bank == bank && x.key == key) {
            x.used = true;
            return &x;
        }
    return nullptr;
}
static u32 NameKey(const char* p) {
    u32 h = 2166136261u;
    while (p && *p) h = (h ^ (u8)*p++) * 16777619u;
    return h;
}
static int* SndPlay(char op, int slot, u32 bank, u32 key, int* out, u32 a, u32 b) {
    typedef int*(__fastcall * F)(u32, u32, int*, u32, u32);
    F f = (F)g_sv[slot];
    if (g_replay >= 0 && g_snd) {
        if (Snd* x = SndFind(op, bank, key)) {
            ++g_sndMute;
            *out = x->res;
            return out;
        }
        int* p = f(bank, 0, out, a, b);
        ++g_sndNew;
        g_snd->push_back({op, bank, key, *out, true});
        return p;
    }
    int* p = f(bank, 0, out, a, b);
    if (SndLive()) {
        ++g_sndLive;
        g_snd->push_back({op, bank, key, *out, false});
    }
    return p;
}
static int* __fastcall SndName(u32 bank, u32, int* out, const char* nm, u32 b) {
    return SndPlay('n', 5, bank, NameKey(nm), out, (u32)nm, b);
}
static int* __fastcall SndIndex(u32 bank, u32, int* out, u32 i, u32 b) { return SndPlay('i', 6, bank, i, out, i, b); }
static int SndStop(char op, int slot, u32 bank, u32 key, u32 arg) {
    typedef int(__fastcall * F)(u32, u32, u32);
    F f = (F)g_sv[slot];
    if (g_replay >= 0 && g_snd) {
        if (Snd* x = SndFind(op, bank, key)) return x->res;
        int v = f(bank, 0, arg);
        g_snd->push_back({op, bank, key, v, true});
        return v;
    }
    int v = f(bank, 0, arg);
    if (SndLive()) g_snd->push_back({op, bank, key, v, false});
    return v;
}
static int __fastcall SndStop1(u32 bank, u32, int* h) { return SndStop('s', 7, bank, (u32)*h, (u32)h); }
static int __fastcall SndStopA(u32 bank, u32, u32 a) { return SndStop('a', 8, bank, a & 255, a); }
static int __fastcall SndStopB(u32 bank, u32, u32 a) { return SndStop('b', 9, bank, a & 255, a); }
static int __fastcall SndAny(u32 bank, u32) {
    int v = ((int(__fastcall*)(u32, u32))g_sv[10])(bank, 0);
    if (g_replay >= 0 && g_snd) {
        if (Snd* x = SndFind('q', bank, 0)) return x->res;
        g_snd->push_back({'q', bank, 0, v, true});
    } else if (SndLive())
        g_snd->push_back({'q', bank, 0, v, false});
    return v;
}
static int __fastcall SndIs(u32 bank, u32, int* h, void* o) {
    int v = ((int(__fastcall*)(u32, u32, int*, void*))g_sv[11])(bank, 0, h, o);
    if (g_replay >= 0 && g_snd) {
        if (Snd* x = SndFind('p', bank, (u32)*h)) return x->res;
        g_snd->push_back({'p', bank, (u32)*h, v, true});
    } else if (SndLive())
        g_snd->push_back({'p', bank, (u32)*h, v, false});
    return v;
}
// Voces: el juego lanza la voz, pregunta su duracion al sistema de sonido y la guarda en la pelea (personaje+0x1E824).
// La respuesta no depende solo de la pelea: se anota al jugar y se repite al rehacer.
static int __cdecl HookDur(int* a, int* b) {
    u32 bank = (u32)*a, key = (u32)*b;
    if (g_replay >= 0 && g_snd) {
        if (Snd* x = SndFind('d', bank, key)) return x->res;
    }
    int v = ((int(__cdecl*)(int*, int*))kDurFn)(a, b);
    if (g_snd && (g_replay >= 0 || SndLive())) g_snd->push_back({'d', bank, key, v, g_replay >= 0});
    return v;
}
static void InstallSound() {
    if (!kSoundVt) return;
    u32* v = (u32*)kSoundVt;
    memcpy(g_sv, v, sizeof g_sv);
    static const u32 want[7] = {0x42EE60, 0x42EC70, 0x42D9F0, 0x42E5F0, 0x42E6C0, 0x42DA80, 0x42DA20};
    if (kRealGame && memcmp(v + 5, want, sizeof want)) {
        Log("GANCHO sonido: tabla distinta; no se instala");
        return;
    }
    void* fn[7] = {(void*)SndName,  (void*)SndIndex, (void*)SndStop1, (void*)SndStopA,
                   (void*)SndStopB, (void*)SndAny,   (void*)SndIs};
    DWORD old;
    if (!VirtualProtect(v + 5, 28, PAGE_READWRITE, &old)) {
        Log("GANCHO sonido: VirtualProtect fallo");
        return;
    }
    memcpy(v + 5, fn, sizeof fn);
    VirtualProtect(v + 5, 28, old, &old);
    Log("GANCHO sonido: ok");
}
