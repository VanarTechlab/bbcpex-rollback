// CPEX Rollback: rollback para BlazBlue Chronophantasma Extend (Steam). GPL-3.0, ver LICENSE.
// Utilidades: registro, lectura segura de memoria, enganches y titulo de la ventana.
#pragma once

typedef unsigned char u8;
typedef DWORD u32;
typedef unsigned long long u64;

static FILE* g_log;
static HMODULE g_self;
static CRITICAL_SECTION g_cs;
static void Log(const char* f, ...) {
    if (!g_log) return;
    EnterCriticalSection(&g_cs);
    SYSTEMTIME t;
    GetLocalTime(&t);
    fprintf(g_log, "[%02d:%02d:%02d.%03d] ", t.wHour, t.wMinute, t.wSecond, t.wMilliseconds);
    va_list a;
    va_start(a, f);
    vfprintf(g_log, f, a);
    va_end(a);
    fputc('\n', g_log);
    fflush(g_log);
    LeaveCriticalSection(&g_cs);
}

static u8* g_text;
static u32 g_textN;
static bool InText(u32 a) { return a >= (u32)g_text && a < (u32)g_text + g_textN; }
static u32 FnLen(u32 fn, u32 cap) {
    const u8* f = (const u8*)fn;
    for (u32 n = 1; n < cap && InText(fn + n + 1); ++n)
        if ((f[n - 1] == 0xC3 || (n > 2 && f[n - 3] == 0xC2 && f[n - 1] == 0 && !(f[n - 2] & 3) && f[n - 2] < 0x40)) &&
            f[n] == 0xCC)
            return n;
    return cap;
}

static u32 g_dataA, g_dataN;
static u32 Rd(u32 a) { return IsBadReadPtr((void*)a, 4) ? 0xFFFFFFFF : *(u32*)a; }
static bool Ok(u32 a, u32 n) {
    MEMORY_BASIC_INFORMATION m;
    u32 e = a + n;
    if (e < a) return false;
    while (a < e) {
        if (!VirtualQuery((void*)a, &m, sizeof m) || m.State != MEM_COMMIT || (m.Protect & (PAGE_GUARD | PAGE_NOACCESS)) ||
            !(m.Protect & (PAGE_READWRITE | PAGE_WRITECOPY | PAGE_EXECUTE_READWRITE)))
            return false;
        a = (u32)m.BaseAddress + m.RegionSize;
    }
    return true;
}
static double Ms() {
    static LARGE_INTEGER f;
    LARGE_INTEGER c;
    if (!f.QuadPart) QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return c.QuadPart * 1000.0 / f.QuadPart;
}
static bool HookCall(const char* nm, u32 site, u32 target, u32 fn) {
    u8* p = (u8*)site;
    DWORD old;
    if (!site || !InText(site) || *p != 0xE8 || site + 5 + *(u32*)(p + 1) != target) {
        Log("GANCHO %s: la llamada en %08lX no coincide", nm, site);
        return false;
    }
    if (!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old)) return false;
    *(u32*)(p + 1) = fn - (site + 5);
    VirtualProtect(p, 5, old, &old);
    FlushInstructionCache(GetCurrentProcess(), p, 5);
    Log("GANCHO %s: ok", nm);
    return true;
}
static bool Room() {
    MEMORYSTATUSEX m;
    m.dwLength = sizeof m;
    GlobalMemoryStatusEx(&m);
    Log("memoria libre para el juego: %lu MB", (u32)(m.ullAvailVirtual >> 20));
    return (m.ullAvailVirtual >> 20) > 300;
}
static void Title(const char* f, ...) {
    static HWND w;
    static char base[128];
    if (!w) {
        w = GetForegroundWindow();
        DWORD pid = 0;
        GetWindowThreadProcessId(w, &pid);
        if (pid != GetCurrentProcessId()) {
            w = nullptr;
            return;
        }
        GetWindowTextA(w, base, sizeof base);
    }
    if (!f) {
        SetWindowTextA(w, base);
        return;
    }
    char b[256];
    va_list a;
    va_start(a, f);
    vsnprintf(b, sizeof b, f, a);
    va_end(a);
    SetWindowTextA(w, b);
}
