// CPEX Rollback: rollback para BlazBlue Chronophantasma Extend (Steam). GPL-3.0, ver LICENSE.
// Avanzar la pelea, de verdad o rehaciendo un frame, y los enganches del juego que lo hacen posible.
#pragma once

typedef void(__fastcall* Update_t)(void* self, void* edx, int arg);
static Update_t g_update;
static volatile u32 g_tid;
static volatile LONG g_in;
static void Upd(void* self, void* edx, int arg) {
    VisIn();
    g_update(self, edx, arg);
    VisOut();
}

static int g_paused[16], g_pausedSet[16];
static int g_cur, g_replay = -1;  // ranura del frame real y del que se rehace
// Dato de 16 bits por jugador (direccion + botones): unico punto por el que entran los controles a la pelea.
static WORD g_word[16][2];
static int g_wordSet[16];
static bool g_gg, g_hold;
static WORD g_netw[2];

typedef u32(__fastcall* Poll_t)(u32 obj);
typedef int(__cdecl* Pause_t)();
static u32 __fastcall HookPoll(u32 obj) {
    CtlIndex(obj);
    return ((Poll_t)kPollFn)(obj);
}
typedef void(__fastcall* Word_t)(u32 slot);
static void __fastcall HookWord(u32 p) {
    u32 i = (p - (kMgr + 0x627E8)) / 0x1C;
    if (i < 2) {
        WORD* w = (WORD*)p;
        if (g_replay >= 0) {
            if (g_wordSet[g_replay] >> i & 1) *w = g_word[g_replay][i];
        } else {
            if (g_gg && !g_hold) *w = g_netw[i];
            g_word[g_cur][i] = *w;
            g_wordSet[g_cur] |= 1 << i;
        }
    }
    ((Word_t)kWordFn)(p);
}
static int g_lastPause;
enum { R_OFF, R_SYNC, R_PLAY, R_END, R_WATCH };
static int g_rm;
static bool g_live;                     // el frame en curso es de verdad
static bool g_watchStop, g_watchPause;  // espectador: esperar al jugador, y pausa que toca en este frame
static int __cdecl HookPause() {
    if (g_rm == R_WATCH && g_live) return g_lastPause = g_watchPause;
    if (g_hold) return 1;
    if (g_replay >= 0 && g_pausedSet[g_replay]) return g_paused[g_replay];
    int p = ((Pause_t)kPauseFn)();
    g_lastPause = p;
    if (g_replay < 0) {
        g_paused[g_cur] = p;
        g_pausedSet[g_cur] = 1;
    }
    return p;
}
typedef void(__fastcall* Draw_t)(u32);
static void __fastcall HookDraw(u32 m) {
    VisOut();
    ((Draw_t)kDrawFn)(m);
}
typedef void(__fastcall* Stage_t)(u32 obj);
static void __fastcall HookStage(u32 obj) {
    if (g_replay >= 0) return;
    bool v = g_visOn;
    VisOut();
    ((Stage_t)kStageFn)(obj);
    if (v) VisIn();
}
// Cierre de la pelea (fase 7): el juego crea el menu final. Es algo que no se puede deshacer, asi que no se hace al rehacer
// ni durante la sesion: primero se confirma el final con el rival, se cierra la sesion y el juego sigue por su cuenta.
static int __fastcall HookEnd(u32 o) {
    if (g_replay >= 0 || g_gg || g_hold) return 0;
    return ((int(__fastcall*)(u32))kEndFn)(o);
}

// ---- Partida real entre dos PCs. Mientras dura: el juego nunca espera, lee los controles que decide GGPO y su contador
// de frames avanza solo en los frames de verdad. (Mismo planteamiento que bbcse-rollback de ENVYFGC, GPL-3.)
static volatile LONG g_roundRe;
static void __fastcall HookWait(u32 ses, u32 d, int arg) {
    if (g_rm == R_OFF) {
        ((void(__fastcall*)(u32, u32, int))kWaitFn)(ses, d, arg);
        if (g_watchStop) *(int*)(ses + 0x18) = 1;  // el juego lo vuelve a poner a 0 en cada llamada
        return;
    }
    *(int*)(ses + 0x14) = 0;
    *(int*)(ses + 0x18) = 0;
}
static u32 g_sendSes;
static int g_realign;
static int __fastcall HookSend(u32 ses, u32 d, u32 side, u32 word) {
    g_sendSes = ses;
    g_rawIn = word;
    if (g_rm == R_SYNC || (g_rm == R_PLAY && !g_live)) return 1;
    if (g_rm == R_PLAY && side < 2) {
        word = g_netw[side];
        WORD* c = NetCount(side);
        u32 idx = NetFrame();
        if (c && *c != idx) {
            if (g_realign++ < 4) Log("RED: contador del juego %u alineado con el frame %u", *c, idx);
            *c = idx;
        }
    }
    return ((int(__fastcall*)(u32, u32, u32, u32))kSendFn)(ses, d, side, word);
}
static u32 __fastcall HookFetch(u32 ses, u32 d, u32 side) {
    if (g_rm == R_OFF) return ((u32(__fastcall*)(u32, u32, u32))kFetchFn)(ses, d, side);
    if ((g_rm == R_PLAY || g_rm == R_WATCH) && side < 2) {
        if (g_replay >= 0) return g_word[g_replay][side];
        if (g_live) return g_netw[side];
    }
    return 5;
}
static void __fastcall HookIdx(u32 rec) {
    if (g_replay >= 0) return;
    ((void(__fastcall*)(u32))kIdxFn)(rec);
}
static void __fastcall HookRound(u32 rec, u32 d, int round) {
    if (g_rm != R_OFF && g_replay >= 0) {
        ++g_roundRe;
        return;
    }
    ((void(__fastcall*)(u32, u32, int))kRoundFn)(rec, d, round);
}

// Rehacer un frame sin dibujar. kClock es la posicion de escritura de las ordenes de dibujo: se deja como estaba,
// para no dibujar lo rehecho ni pisar las ordenes del frame en curso.
static std::vector<Snd>* g_snd;
static volatile LONG g_sndLive, g_sndMute, g_sndNew;
// Evento 0x1E del guion: el juego lo lanza al dibujar cada objeto visible (0x4B563A recorre la lista y mira +0x10 == 1),
// pero cambia variables de la pelea. Al rehacer no se dibuja, asi que se lanza aqui, a los mismos y en el mismo orden.
static const int kListN = 402;
static void PreDraw() {
    u32 ch = Rd(kMgr + 0x6277C), list = Rd(kMgr + 0x6276C);
    if (!*(u32*)(ch + 4)) return;
    for (int k = 0; k < kListN; ++k) {
        u32 o = *(u32*)(list + 4 * k);
        if (!o || *(u32*)(o + 0x10) != 1 || !*(u32*)o) continue;
        ((void(__fastcall*)(u32, u32, int))(*(u32**)o)[0x44 / 4])(o, 0, 0x1E);
    }
}

static void Resim(void* self, void* edx, Frame& f) {
    for (auto& x : f.snd) x.used = false;
    u32 cmd = kClock ? *(u32*)kClock : 0;
    g_snd = &f.snd;
    Upd(self, edx, 0);
    PreDraw();
    g_snd = nullptr;
    if (kClock) *(u32*)kClock = cmd;
    f.snd.erase(std::remove_if(f.snd.begin(), f.snd.end(), [](const Snd& x) { return !x.used; }), f.snd.end());
}
static void Held(void* self, void* edx) {
    static Snap keep;
    Save(keep);
    g_hold = true;
    Upd(self, edx, 1);
    g_hold = false;
    Load(keep);
}  // dibuja sin avanzar la pelea
