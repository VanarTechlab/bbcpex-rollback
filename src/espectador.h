// CPEX Rollback: rollback para BlazBlue Chronophantasma Extend (Steam). GPL-3.0, ver LICENSE.
// Espectadores. Los jugadores guardan los controles ya confirmados y se los dan a quien mira cuando los pide. El mod del
// espectador repite la pelea con ellos, un poco despues. No cambia nada del rollback: solo lee lo que este ya decidio.
#pragma once

static const int kWatchBuf = 120;        // frames que se guardan antes de empezar a mostrar (2 segundos)
static const int kWatchPack = 200;       // frames por mensaje
enum { F_WAIT, F_LIVE, F_END, F_FREE };  // aun no empieza, en marcha, terminado, no va a haber rollback
#pragma pack(push, 1)
struct NWatch {  // espectador -> jugador: dame desde aqui
    NHead h;
    DWORD exe, sess;
    int from;
};
struct NFeed {  // jugador -> espectador
    NHead h;
    DWORD sess, key;
    BYTE state, sums;
    int total, from, n;
    NSum s[4];
    DWORD w[kWatchPack];  // P1 y P2; el bit 0x8000 de P1 marca un frame en pausa
};
#pragma pack(pop)

static int g_fight;  // numero de pelea, para no mezclar una con la siguiente

// ---- En el PC de un jugador
static std::vector<DWORD> g_feed;
static DWORD g_feedKey, g_feedSess;
static int g_feedState = F_WAIT, g_feedFight = -1, g_feedWho;
static u64 g_feedIds[8];
static NWatch g_feedAsk[8];
static void FeedSend(const NWatch& a, u64 to);

static void FeedAdd(int upTo) {
    for (int f = g_feed.size(); f < upTo && f < (int)g_histP.size(); ++f)
        g_feed.push_back((g_hist[f * 2] & 0x7FFF) | (g_histP[f] ? 0x8000 : 0) | (DWORD)g_hist[f * 2 + 1] << 16);
}
// Despues de cada frame de un jugador: apuntar lo que ya es definitivo.
static void FeedUpdate(int before, DWORD key) {
    if (before == R_OFF && g_rm != R_OFF && g_rm != R_END) {
        g_feed.clear();
        g_feedKey = key;
        g_feedSess = GetTickCount() | 1;
        g_feedState = F_LIVE;
        g_feedFight = g_fight;
    }
    if (g_feedState != F_LIVE || g_feedFight != g_fight) return;
    if (g_rm == R_PLAY && g_me)
        FeedAdd(std::min(ggpo_confirmed_frame(g_me) - 1, g_n - 1));
    else if (g_rm == R_END) {
        FeedAdd(g_n);
        g_feedState = F_END;
        for (int k = 0; k < 2 * g_feedWho; ++k)
            FeedSend(g_feedAsk[k % g_feedWho], g_feedIds[k % g_feedWho]);  // sin esperar a que pregunten
    } else if (g_rm == R_OFF)
        g_feedState = g_n ? F_END : F_WAIT;
}
static void FeedSend(const NWatch& a, u64 to) {
    int side = NetSide();
    if ((side != 1 && side != 2) || a.exe != kStamp) return;
    int k = 0;
    while (k < g_feedWho && g_feedIds[k] != to) ++k;
    if (k == g_feedWho) {
        u64 m[8];
        int c = Members(m, 8), i = 0;
        while (i < c && m[i] != to) ++i;
        if (i == c || k == 8) return;  // solo a quien esta en la sala
        g_feedIds[g_feedWho++] = to;
        Log("ESPECTADOR: alguien de la sala mira con el mod (Steam terminado en %03lu)", (u32)(to % 1000));
    }
    g_feedAsk[k] = a;
    // Al acabar, el juego de los jugadores sale enseguida de la pelea y ya no contesta: el final se da aqui, mientras los dos
    // terminan de confirmarlo.
    if (g_feedState == F_LIVE && g_feedFight == g_fight && g_rm == R_PLAY && g_me && !g_live && Phase() == 7 &&
        ggpo_confirmed_frame(g_me) >= g_n - 1) {
        FeedAdd(g_n);
        g_feedState = F_END;
    }
    static NFeed r;
    memset(&r, 0, sizeof r);
    r.h = NH('V');
    const NetState& n = g_net;
    bool mine = g_feedState != F_WAIT && (a.sess ? a.sess == g_feedSess : g_feedFight == g_fight);
    if (!mine) {
        r.state = n.has && n.acked && g_tries < 2 && !n.told ? F_WAIT : F_FREE;
        r.key = NetKey();
    } else {
        r.state = g_feedState;
        r.key = g_feedKey;
        r.sess = g_feedSess;
        r.total = g_feed.size();
        r.from = std::max(0, std::min(a.from, r.total));
        r.n = std::min(kWatchPack, r.total - r.from);
        if (r.n) memcpy(r.w, &g_feed[r.from], r.n * 4);
        if (g_feedFight == g_fight) {
            r.sums = std::min(n.outN, 4);
            memcpy(r.s, n.out, sizeof r.s);
        }
    }
    NetTx(&r, sizeof r - (kWatchPack - r.n) * 4, to);
}

// ---- En el PC del espectador
struct Watch {
    bool off, have, flow, told;
    int state, total, pos, holds, asks;
    DWORD key, sess, begun, tAsk, tData, tStop, tHeard;
    u64 from;
    std::vector<DWORD> q;
};
static Watch g_w;

static void WatchMsg(const char* b, int len, u64 from) {
    const NHead& h = *(const NHead*)b;
    if (h.proto != kNetProto) return;
    if (h.t == 'W') {
        if (len == sizeof(NWatch)) FeedSend(*(const NWatch*)b, from);
        return;
    }
    const int base = sizeof(NFeed) - kWatchPack * 4;
    if (NetSide() != 3 || len < base || (g_w.from && g_w.from != from)) return;
    const NFeed& r = *(const NFeed*)b;
    if (r.n < 0 || r.n > kWatchPack || len != base + r.n * 4 || r.sums > 4) return;
    Watch& w = g_w;
    if (w.sess && r.sess != w.sess && r.state != F_WAIT) return;
    if (g_rm == R_WATCH && (r.state == F_LIVE || r.state == F_END) && r.key != w.begun) return;
    if (!w.from) Log("ESPECTADOR: un jugador tiene el mod (Steam terminado en %03lu)", (u32)(from % 1000));
    w.from = from;
    w.have = true;
    w.tHeard = GetTickCount();
    if (w.sess && r.state == F_WAIT) {  // el jugador ya esta en otra pelea o no llego a empezar
        if (!w.pos) w.state = F_WAIT;
        return;
    }
    w.state = r.state;
    w.key = r.key;
    if (r.state != F_LIVE && r.state != F_END) return;
    w.sess = r.sess;
    w.total = r.total;
    int have = w.q.size();
    if (r.from <= have && r.from + r.n > have) {
        w.q.insert(w.q.end(), r.w + (have - r.from), r.w + r.n);
        w.tData = GetTickCount();
    }
    for (int i = 0; i < r.sums; ++i)
        if ((int)r.s[i].key >= w.pos) g_net.his[r.s[i].key] = r.s[i];
}
static void WatchAsk() {
    Watch& w = g_w;
    DWORD now = GetTickCount();
    if (w.from && now - w.tHeard > 2000) {  // no contesta: probar con el otro jugador
        Log("ESPECTADOR: el jugador dejo de contestar; se pregunta a los demas (fase %d, frame %d de %d, pelea %s, jugadores en "
            "la sala %d)",
            Phase(), w.pos, w.total, w.state == F_END ? "terminada" : "en marcha", [] {
                u64 m[8];
                return Members(m, 8);
            }());
        w.from = 0;
        w.sess = 0;
        w.asks = 0;
    }
    if (now - w.tAsk < (w.from ? 40u : 250u)) return;
    w.tAsk = now;
    NWatch a = {NH('W'), kStamp, w.sess, (int)w.q.size()};
    if (w.from)
        NetTx(&a, sizeof a, w.from);
    else if (w.asks < 60) {
        ++w.asks;
        u64 m[8];
        int c = Members(m, 8);
        for (int i = 0; i < c; ++i) NetTx(&a, sizeof a, m[i]);
        if (w.asks == 60) Log("ESPECTADOR: ningun jugador contesta; se ve con la red normal del juego");
    }
}
// Las zonas de cada personaje llevan memoria sin iniciar, distinta en cada PC: aqui se cuentan aparte y no deciden.
static int g_watchChar;
static void WatchCompare() {
    NetState& n = g_net;
    for (auto& i : n.his) {
        auto m = n.mine.find(i.first);
        if (m == n.mine.end()) continue;
        u32 *a = m->second.h, *b = i.second.h;
        if (a[H_P1] != b[H_P1] || a[H_P2] != b[H_P2]) ++g_watchChar;
        b[H_P1] = a[H_P1];
        b[H_P2] = a[H_P2];
    }
    NetCompare();
}
static void WatchShow() {  // encima del reloj, en vez del ping
    static DWORD up;
    if (Phase() < 2 || Phase() > 4) {
        g_osdT = 0;
        return;
    }
    DWORD t = GetTickCount();
    if (!g_osdT || t - up > 500) {
        up = t;
        char b[64];
        snprintf(b, sizeof b, "Espectador  |  %.1f s", ((int)g_w.q.size() - g_w.pos) / 60.0);
        if (strcmp(b, g_osdText)) strcpy(g_osdText, b);
    }
    g_osdT = t ? t : 1;
}
static void WatchEnd(const char* why) {
    NetState& n = g_net;
    WatchCompare();
    Log("ESPECTADOR: terminado (%s): %d frames vistos de %d, %d de espera; %d comparaciones con el jugador, %d iguales, %d "
        "distintas (en personajes, sin contar: %d) -> %s",
        why, g_w.pos, g_w.total, g_w.holds, n.same + n.diff, n.same, n.diff, g_watchChar,
        n.hard   ? "NO COINCIDE"
        : n.same ? "COINCIDE"
                 : "sin datos");
    Title("CPEX rollback v0.9.4 | ESPECTADOR | pelea terminada");
    g_live = false;
}

// Avanzar un frame con los controles de los jugadores.
static void WatchStep(void* self, void* edx, int arg) {
    Watch& w = g_w;
    if (w.pos % 30 == 0) {
        static Snap s;
        Save(s);
        NSum m;
        m.key = w.pos;
        NetHashes(s, m.h);
        g_net.mine[m.key] = m;
    }
    DWORD d = w.q[w.pos];
    g_netw[0] = d & 0x7FFF;
    g_netw[1] = d >> 16;
    g_watchPause = d >> 15 & 1;
    g_live = true;
    Upd(self, edx, arg);
    g_live = false;
    ++w.pos;
}

// Un frame del espectador: con datos, avanza; sin datos, dibuja sin avanzar.
static bool WatchTick(void* self, void* edx) {
    Watch& w = g_w;
    DWORD now = GetTickCount();
    if (!w.pos && w.state == F_WAIT) {
        Log("ESPECTADOR: el rollback no llego a empezar; sigue la red del juego");
        w.sess = 0;
        RealClose();
        return false;
    }
    int left = (int)w.q.size() - w.pos;
    if (w.state == F_END && (int)w.q.size() >= w.total && !left) {
        bool fin = Phase() == 7;
        WatchEnd(fin ? "fin de la pelea" : "los jugadores perdieron la conexion");
        w.off = true;
        g_gg = false;
        if (fin) {
            g_rm = R_END;
            g_rEnd = now;
        } else
            RealClose();
        return false;
    }
    if (!w.flow) w.flow = left >= kWatchBuf || (left && w.state == F_END && (int)w.q.size() >= w.total);
    if (!left) w.flow = false;
    if (!w.flow) {
        if (Phase() == 4 && now - w.tData > 2600) {  // en la caida final: acabarla sin ellos, para no hacer esperar a la sala
            WatchEnd("sin aviso del final; se acaba aqui");
            w.off = true;
            g_gg = false;
            g_rm = R_END;
            g_rEnd = now;
            return false;
        }
        if (now - w.tData > 6000) {
            WatchEnd("dejaron de llegar datos");
            w.off = true;
            RealClose();
            return false;
        }
        ++w.holds;
        Held(self, edx);
    } else {
        // Ya termino para los jugadores: recuperar el retraso, porque el juego espera a todos antes de volver a la sala.
        int fast = w.state == F_END && (int)w.q.size() >= w.total ? std::min(left - 1, 7) : 0;
        for (int i = 0; i < fast && Phase() != 7; ++i) {
            u32 cmd = kClock ? *(u32*)kClock : 0;
            WatchStep(self, edx, 0);
            PreDraw();
            if (kClock) *(u32*)kClock = cmd;
        }
        WatchStep(self, edx, 1);
    }
    WatchCompare();
    WatchShow();
    if ((w.pos + w.holds) % 30 == 0)
        Title("CPEX rollback v0.9.4 | ESPECTADOR | %.1f s de retraso | %s", ((int)w.q.size() - w.pos) / 60.0,
              g_net.hard   ? "NO COINCIDE con los jugadores"
              : g_net.same ? "coincide con los jugadores"
                           : "comprobando");
    return true;
}
static bool WatchBegin() {
    if (!g_netHooks || !Room()) return false;
    Watch& w = g_w;
    // Igual que al empezar en los jugadores: el azar de la simulacion parte de una copia del azar de la pelea.
    const u32 q1 = g_rng + kRngSize;
    memcpy(g_visSim, (void*)q1, kRngSize);
    *(u32*)(g_visSim + 0x9C8) = *(u32*)(q1 + 0x9C8) - q1 + g_rng;
    BaseReset();
    g_net.mine.clear();
    g_net.his.clear();
    g_net.same = g_net.diff = g_net.hard = 0;
    w.begun = w.key;
    w.tData = GetTickCount();
    w.pos = w.holds = g_watchChar = 0;
    w.flow = false;
    g_netw[0] = g_netw[1] = 5;
    g_realId = 0;
    g_rm = R_WATCH;
    g_gg = true;
    Log("ESPECTADOR: empieza en %lX; se veran los controles confirmados con al menos %.1f s de retraso", w.key, kWatchBuf / 60.0);
    return true;
}

// Cada frame en linea. Devuelve true si el espectador ya se encargo de el.
static bool WatchUpdate(void* self, void* edx, int arg) {
    static void* sc;
    static bool seen7;
    if (sc != self || (seen7 && Phase() < 3)) {  // pelea nueva
        sc = self;
        seen7 = false;
        ++g_fight;
        g_w = Watch();
        g_feedWho = 0;
        if (NetSide() == 3) {
            if (g_rm == R_WATCH || g_rm == R_END) RealClose();
            g_net = NetState();
        }
    }
    if (Phase() == 7) seen7 = true;
    g_watchStop = false;
    int side = NetSide();
    if (side == 1 || side == 2) {  // dejar pasar los mensajes de quien mira
        static DWORD t;
        if (GetTickCount() - t > 1000 && g_rm != R_PLAY) {
            t = GetTickCount();
            u64 m[8];
            for (int i = Members(m, 8); i-- > 0;) NetAccept(m[i]);
        }
        return false;
    }
    if (side != 3) return false;
    Watch& w = g_w;
    NetPoll(0);
    if (!w.off) WatchAsk();
    if (g_rm == R_WATCH) return arg != 1 || WatchTick(self, edx);
    if (g_rm != R_OFF || arg != 1 || w.off || !w.have || w.state == F_FREE || g_reg.empty()) return false;
    DWORD k = NetKey();
    if ((k >> 16) != (w.key >> 16) || k < w.key) {
        w.tStop = 0;
        return false;
    }
    if (w.state == F_WAIT) {  // no adelantarse al jugador: el rollback puede empezar en cualquier momento
        if (!w.tStop) w.tStop = GetTickCount();
        if (GetTickCount() - w.tStop > 5000) {
            w.off = true;
            Log("ESPECTADOR: demasiada espera; se ve con la red normal del juego");
        } else
            g_watchStop = true;
        return false;
    }
    if (k != w.key || !WatchBegin()) {
        w.off = true;
        Log("ESPECTADOR: no se pudo empezar en %lX (ahora %lX); se ve con la red normal del juego", w.key, k);
        return false;
    }
    return WatchTick(self, edx);
}
