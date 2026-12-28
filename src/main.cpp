// CPEX Rollback: rollback para BlazBlue Chronophantasma Extend (Steam). GPL-3.0, ver LICENSE.
// Se carga como dinput8.dll: engancha el juego y pasa las llamadas a la DLL original de Windows.
// El modo en linea sigue el planteamiento de bbcse-rollback, de ENVYFGC (GPL-3.0). GGPO: (c) GroundStorm Studios (MIT).
#include <winsock2.h>
#include <windows.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <deque>
#include <map>
#include <string>
#include <vector>

#include "ggponet.h"
struct GgpoTransport {
    void* ctx;
    int (*send)(void* ctx, const char* buf, int len);
    int (*recv)(void* ctx, char* buf, int cap);
};
extern GgpoTransport g_ggpo_next_transport;  // anadido a GGPO: permite enviar por Steam en vez de por UDP

// Todo se compila junto y en este orden.
#include "base.h"
#include "direcciones.h"
#include "estado.h"
#include "juego.h"
#include "simulacion.h"
#include "sonido.h"
#include "firma.h"
#include "red.h"
#include "pantalla.h"
#include "rollback.h"
#include "espectador.h"

// Si algo falla en el juego o en el mod, anotar donde. No cambia lo que pasa despues.
static void CrashNote(EXCEPTION_POINTERS* e) {
    static LONG n;
    u32 ip = e->ContextRecord->Eip;
    HMODULE m = nullptr;
    GetModuleHandleExA(6, (LPCSTR)ip, &m);
    if ((m != g_self && !InText(ip)) || InterlockedIncrement(&n) > 6) return;
    Log("FALLO %08lX en %08lX (%s +0x%lX), dato %08lX, dentro de la pelea: %s", e->ExceptionRecord->ExceptionCode, ip,
        m == g_self ? "mod" : "juego", ip - (u32)m,
        e->ExceptionRecord->NumberParameters > 1 ? (u32)e->ExceptionRecord->ExceptionInformation[1] : 0, g_in ? "si" : "no");
}
static LONG CALLBACK CrashVeh(EXCEPTION_POINTERS* e) {
    DWORD code = e->ExceptionRecord->ExceptionCode;
    if (code == 0xC0000005 || code == 0xC0000374 || code == 0xC000001D || code == 0xC0000094) CrashNote(e);
    return EXCEPTION_CONTINUE_SEARCH;
}

static void __fastcall HookUpdate(void* self, void* edx, int arg) {
    g_tid = GetCurrentThreadId();
    g_in = 1;
    struct Out {
        ~Out() { g_in = 0; }
    } out_;
    if (self != g_scene) {
        RealClose();
        g_tries = 0;
        g_startKey = g_propKey = 0;
        g_ph7 = false;
        Setup(self);
    }
    if (Online()) {
        g_cur = 0;
        if (WatchUpdate(self, edx, arg)) return;
        int rm = g_rm;
        DWORD key = NetKey();
        bool done = RealUpdate(self, edx, arg);
        if (NetSide() < 3) FeedUpdate(rm, key);
        if (done) return;
        g_update(self, edx, arg);
        NetTick(arg);
        return;
    }
    RealClose();
    if (g_net.on) {
        NetSummary("fin de la partida en linea");
        Title(nullptr);
    }
    g_update(self, edx, arg);  // fuera de linea el juego sigue como siempre
}
static void InstallUpdate(u32 mainFn) {
    const u8* f = (const u8*)kUpdate;
    u32 n = FnLen(kUpdate, 0x1000);
    bool ok = !kRealGame || (n < 0x1000 && f[n - 3] == 0xC2 && f[n - 2] == 4 && f[n - 1] == 0);
    if (!ok) {
        Log("SIMULACION: final %02X %02X %02X inesperado; no se engancha", f[n - 3], f[n - 2], f[n - 1]);
        return;
    }
    g_update = (Update_t)kUpdate;
    int k = 0;
    u32 len = FnLen(mainFn, 0x1000);
    for (u32 i = 0; i < len; ++i) {
        u8* p = (u8*)mainFn + i;
        if (*p != 0xE8 || (u32)p + 5 + *(u32*)(p + 1) != kUpdate) continue;
        DWORD old;
        if (!VirtualProtect(p, 5, PAGE_EXECUTE_READWRITE, &old)) {
            Log("SIMULACION: VirtualProtect fallo");
            continue;
        }
        *(u32*)(p + 1) = (u32)HookUpdate - ((u32)p + 5);
        VirtualProtect(p, 5, old, &old);
        FlushInstructionCache(GetCurrentProcess(), p, 5);
        Log("SIMULACION: enganchada en %08lX", (u32)p);
        ++k;
    }
    Log("SIMULACION: %d sitios", k);
}
static DWORD WINAPI Later(void*) {
    Sleep(6000);
    OsdFind();
    return 0;
}  // cuando el juego ya tiene su pantalla

static void Start() {
    static LONG once;
    if (InterlockedExchange(&once, 1)) return;
    InitializeCriticalSection(&g_cs);
    char p[MAX_PATH];
    GetModuleFileNameA(g_self, p, MAX_PATH);
    char* s = strrchr(p, '\\');
    s = s ? s + 1 : p;
    char a[MAX_PATH], b[MAX_PATH];  // conservar los registros de las tres veces anteriores
    strcpy(a, p);
    strcpy(b, p);
    for (int i = 3; i >= 1; --i) {
        if (i > 1)
            sprintf(a + (s - p), "cpex-rollback-anterior%d.log", i - 1);
        else
            strcpy(a + (s - p), "cpex-rollback.log");
        sprintf(b + (s - p), "cpex-rollback-anterior%d.log", i);
        MoveFileExA(a, b, MOVEFILE_REPLACE_EXISTING);
    }
    strcpy(s, "cpex-rollback.log");
    g_log = fopen(p, "w");
    Log("CPEX Rollback v0.9.4 (protocolo %d)", kNetProto);
    u8* base = (u8*)GetModuleHandleA(nullptr);
    auto* nt = (IMAGE_NT_HEADERS32*)(base + ((IMAGE_DOS_HEADER*)base)->e_lfanew);
    Log("base %p  fecha del exe %lu (esperada %lu)", base, nt->FileHeader.TimeDateStamp, kStamp);
    auto* sec = IMAGE_FIRST_SECTION(nt);
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if (!memcmp(sec[i].Name, ".data", 6)) {
            g_dataA = (u32)base + sec[i].VirtualAddress;
            g_dataN = sec[i].Misc.VirtualSize;
        }
        if (!memcmp(sec[i].Name, ".text", 6)) {
            g_text = base + sec[i].VirtualAddress;
            g_textN = sec[i].Misc.VirtualSize;
        }
    }
    if (nt->FileHeader.TimeDateStamp != kStamp) {
        Log("ALTO: es otra version del juego; no se instala nada");
        return;
    }
    if (!g_text) {
        Log("ALTO: no hay .text");
        return;
    }
    // Codigo real de MSVC tiene muchos rellenos CC; cifrado, ~0,4%.
    u32 pads = 0;
    for (u32 i = 0; i + 4 <= g_textN; i += 4) pads += *(u32*)(g_text + i) == 0xCCCCCCCC;
    Log("rellenos CC: %lu -> codigo %s", pads, pads > 200 ? "descifrado" : "CIFRADO todavia");
    if (pads <= 200) {
        Log("ALTO: el codigo aun no esta listo");
        return;
    }
    u32 mainFn = ((u32*)kVtBattle)[5], roundFn = ((u32*)kVtBattle)[10], pauseFn = ((u32*)kVtPause)[2];
    if (kRealGame && (mainFn != kExpMain || roundFn != kExpRound || pauseFn != kExpPause)) {
        Log("ALTO: tablas distintas %08lX %08lX %08lX", mainFn, roundFn, pauseFn);
        return;
    }
    InstallUpdate(mainFn);
    HookCall("controles", kPollSite, kPollFn, (u32)HookPoll);
    HookCall("pausa de la pelea", kPauseSite, kPauseFn, (u32)HookPause);
    HookCall("dato de control", kWordSite, kWordFn, (u32)HookWord);
    HookCall("escenario", kStageSite, kStageFn, (u32)HookStage);
    HookCall("dibujo", kDrawSite, kDrawFn, (u32)HookDraw);
    HookCall("cierre de la pelea", kEndSite, kEndFn, (u32)HookEnd);
    HookCall("duracion de las voces", kDurSite, kDurFn, (u32)HookDur);
    g_netHooks = HookCall("espera de la red", kWaitSite, kWaitFn, (u32)HookWait) &
                 HookCall("envio de controles", kSendSite, kSendFn, (u32)HookSend) &
                 HookCall("lectura de controles", kFetchSite, kFetchFn, (u32)HookFetch) &
                 HookCall("contador de frames", kIdxSite, kIdxFn, (u32)HookIdx) &
                 HookCall("comienzo de round", kRoundSite, kRoundFn, (u32)HookRound);
    OsdInstall();
    InstallSound();
    AddVectoredExceptionHandler(1, CrashVeh);
    CloseHandle(CreateThread(nullptr, 0, Later, nullptr, 0, nullptr));
    Log("LISTO");
}

extern "C" __declspec(dllexport) HRESULT __stdcall DirectInput8Create(HINSTANCE h, DWORD v, const GUID& id, void** out,
                                                                      void* outer) {
    typedef HRESULT(__stdcall * Fn)(HINSTANCE, DWORD, const GUID&, void**, void*);
    static Fn real;
    if (!real) {
        char s[MAX_PATH];
        GetSystemDirectoryA(s, MAX_PATH);
        strcat(s, "\\dinput8.dll");
        HMODULE m = LoadLibraryA(s);
        if (m) real = (Fn)(void*)GetProcAddress(m, "DirectInput8Create");
    }
    PrepareAddresses();
    Start();
    return real ? real(h, v, id, out, outer) : E_FAIL;
}
BOOL APIENTRY DllMain(HMODULE m, DWORD r, LPVOID) {
    if (r == DLL_PROCESS_ATTACH) {
        g_self = m;
        DisableThreadLibraryCalls(m);
    }
    return TRUE;
}
