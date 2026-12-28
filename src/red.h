// CPEX Rollback: rollback para BlazBlue Chronophantasma Extend (Steam). GPL-3.0, ver LICENSE.
// Hablar con el mod del rival por Steam: saludo, ping, acuerdo de inicio y comparacion de firmas.
#pragma once

static const WORD kNetProto = 5;
static const DWORD kMagic = 0x32585043;  // "CPX2"
#pragma pack(push, 1)
struct NHead {
    DWORD magic;
    WORD proto;
    char t;
};
struct NHello {
    NHead h;
    DWORD exe;
    BYTE heard;
};
struct NStart {
    NHead h;
    DWORD key;
};
struct NBase {
    NHead h;
    WORD part, n;
    WORD v[kPart];
};
struct NAsk {
    NHead h;
    DWORD got;
};
static DWORD g_startKey, g_propKey, g_tProp;
static std::deque<std::string> g_ggIn;
static u64 g_realId;
struct NPing {
    NHead h;
    DWORD t;
    int f;
};
struct NSum {
    DWORD key;
    u32 h[H_N];
};
struct NSums {
    NHead h;
    BYTE n;
    NSum s[4];
};
#pragma pack(pop)

struct NetState {
    bool told, on, peer, has, acked, bad, ready;
    DWORD t0, tHello, tPing, tRead;
    int hellos, sent, recv, pings, frames, waits, sums, same, diff, hard, advN, paces, diffBy[H_N], late, snaps, rttMin, rttMax;
    double rttSum, rttE, adv;
    u32 last, first;
    std::map<u32, NSum> mine, his;
    NSum out[4];
    int outN;
};
static NetState g_net;
static void NetTx(const void* b, int n, u64 id) {
    if (NetSend(id, b, n)) ++g_net.sent;
}
static NHead NH(char t) {
    NHead h = {kMagic, kNetProto, t};
    return h;
}
static void NetSummary(const char* why, bool reset = true) {  // al acabar la pelea y al salir
    NetState& n = g_net;
    if (!n.on) return;
    if (n.told && reset) {
        n = NetState();
        return;
    }
    n.told = true;
    Log("EN LINEA terminada (%s): %d frames simulados, %d de espera; mod del rival: %s", why, n.frames, n.waits,
        n.has   ? "si"
        : n.bad ? "otra version"
                : "no");
    if (n.has)
        Log("   ping: media %.0f ms, min %d, max %d (%d medidas); mensajes enviados %d, recibidos %d",
            n.pings ? n.rttSum / n.pings : 0, n.rttMin, n.rttMax, n.pings, n.sent, n.recv);
    if (n.same + n.diff)
        Log("   DOS PCs: %d comparaciones, %d iguales, %d distintas -> %s. Por zona: azar %d, gestor %d, P1 %d, P2 %d, objetos "
            "%d, posicion %d",
            n.same + n.diff, n.same, n.diff, n.same + n.diff ? n.diff ? "HAY DIFERENCIAS" : "IGUALES" : "sin datos", n.diffBy[0],
            n.diffBy[1], n.diffBy[2], n.diffBy[3], n.diffBy[4], n.diffBy[5]);
    if (reset) n = NetState();
}

static int g_n, g_rbN, g_rbFrames, g_rbMax, g_rbCur, g_holds, g_sleep, g_ggTicks, g_slow, g_scState;

static void StartMsg(const NStart& s, u64 id);
static void BaseMsg(const char* b, int len, u64 id) {
    const NHead& h = *(const NHead*)b;
    if (h.t == 'D' && len == sizeof(NAsk)) {
        if (g_baseMine.empty()) return;
        DWORD got = ((const NAsk*)b)->got;
        for (u32 i = 0; i < kParts; ++i)
            if (!(got >> i & 1)) {
                NBase x;
                memset(&x, 0, sizeof x);
                x.h = NH('E');
                x.part = i;
                x.n = std::min(kPart, 2 * kEnt - i * kPart);
                memcpy(x.v, &g_baseMine[i * kPart], x.n * 2);
                NetTx(&x, sizeof x, id);
            }
    } else if (h.t == 'E' && len == sizeof(NBase)) {
        const NBase& x = *(const NBase*)b;
        if (g_baseOk || g_baseHis.empty() || x.part >= kParts || x.n > kPart || x.part * kPart + x.n > 2 * kEnt) return;
        memcpy(&g_baseHis[x.part * kPart], x.v, x.n * 2);
        g_baseGot |= 1u << x.part;
    }
}

static void WatchMsg(const char* b, int len, u64 from);

// Leer y atender los mensajes del mod del rival.
static void NetPoll(u64 id) {
    NetState& n = g_net;
    char b[1200];
    DWORD now = GetTickCount();
    for (int k = 0; k < 64; ++k) {
        u64 from = 0;
        int len = NetRecv(b, sizeof b, from);
        if (len <= 0) break;
        if (len < (int)sizeof(NHead)) continue;
        const NHead& h = *(const NHead*)b;
        if (h.magic == kMagic && (h.t == 'W' || h.t == 'V')) {  // espectadores
            WatchMsg(b, len, from);
            continue;
        }
        if (from != id) continue;
        if (h.magic != kMagic) continue;
        ++n.recv;
        if (h.t == 'H' && len >= (int)sizeof(NHello)) {
            const NHello& x = *(const NHello*)b;
            if (h.proto != kNetProto || x.exe != kStamp) {
                if (!n.bad) {
                    n.bad = true;
                    Log("EN LINEA: el rival tiene otra version del mod o del juego (%u, %lu)", h.proto, x.exe);
                }
                continue;
            }
            if (!n.has) {
                n.has = true;
                Log("EN LINEA: el rival tiene el mod (%lu ms despues de empezar)", now - n.t0);
                NHello r = {NH('H'), kStamp, 1};
                NetTx(&r, sizeof r, id);
            } else if (!x.heard) {
                NHello r = {NH('H'), kStamp, 1};
                NetTx(&r, sizeof r, id);
            }
            if (x.heard) n.acked = true;
        }
        if (h.proto != kNetProto) continue;
        if (h.t == 'G') {
            if (g_rm != R_OFF && g_ggIn.size() < 512) g_ggIn.push_back(std::string(b + sizeof(NHead), len - sizeof(NHead)));
        } else if ((h.t == 'B' || h.t == 'A') && len == sizeof(NStart))
            StartMsg(*(const NStart*)b, id);
        else if ((h.t == 'D' || h.t == 'E') && g_rm != R_OFF)
            BaseMsg(b, len, id);
        else if (h.t == 'P' && len == sizeof(NPing)) {
            NPing r = *(const NPing*)b;
            r.h.t = 'Q';
            r.f = g_rm == R_PLAY ? g_n : -1;
            NetTx(&r, sizeof r, id);
        } else if (h.t == 'Q' && len == sizeof(NPing)) {
            int d = (int)((DWORD)(u64)Ms() - ((const NPing*)b)->t), rf = ((const NPing*)b)->f;
            if (g_rm == R_PLAY && rf >= 0 && d >= 0 && d < 400) {
                double a = g_n - (rf + d / 2.0 / 16.6667);
                n.adv = n.advN++ ? n.adv + (a - n.adv) * 0.1 : a;
            }
            if (d >= 0 && d < 5000) {
                n.rttMin = n.pings ? std::min(n.rttMin, d) : d;
                n.rttMax = std::max(n.rttMax, d);
                n.rttSum += d;
                n.rttE = n.pings ? n.rttE + (d - n.rttE) * 0.1 : d;
                ++n.pings;
            }
        } else if (h.t == 'S' && len >= (int)sizeof(NHead) + 1) {
            const NSums& x = *(const NSums*)b;
            int c = x.n;
            if (c > 4 || len < (int)(sizeof(NHead) + 1 + c * sizeof(NSum))) continue;
            for (int i = 0; i < c; ++i) n.his[x.s[i].key] = x.s[i];
        }
    }
}

// Comparar las firmas propias con las del rival.
static void NetCompare() {
    NetState& n = g_net;
    for (auto i = n.his.begin(); i != n.his.end();) {
        auto m = n.mine.find(i->first);
        if (m == n.mine.end()) {
            ++i;
            continue;
        }
        bool eq = true;
        char z[80];
        int l = 0;
        z[0] = 0;
        for (int k = 0; k < H_N; ++k)
            if (m->second.h[k] != i->second.h[k]) {
                ++n.diffBy[k];
                if (k == H_MGR) continue;  // tiene datos propios de cada PC: se cuenta, pero no decide
                eq = false;
                l += snprintf(z + l, sizeof z - l, " %s", kHn[k]);
            }
        bool hd = false;
        for (int k = 0; k < H_N; ++k)
            if (k != H_MGR && k != H_P1 && k != H_P2 && m->second.h[k] != i->second.h[k]) hd = true;
        if (!eq && n.diff >= 4) hd = true;
        n.hard += hd;
        if (eq)
            ++n.same;
        else {
            if (++n.diff <= 12) Log("DOS PCs: distinto en frame %lu, zonas:%s (%s)", i->first, z, hd ? "GRAVE" : "dudoso");
        }
        n.mine.erase(m);
        i = n.his.erase(i);
    }
    while (n.his.size() > 200) n.his.erase(n.his.begin());
    while (n.mine.size() > 200) n.mine.erase(n.mine.begin());
}
static void NetTick(int arg) {  // despues de cada frame en linea
    static void* sc;
    NetState& n = g_net;
    DWORD now = GetTickCount();
    if (sc != g_scene) {
        NetSummary("escena nueva");
        sc = g_scene;
    }
    if (!n.on) {
        n.on = true;
        n.t0 = now;
        n.last = 0xFFFFFFFF;
        Log("EN LINEA: partida detectada, lado %d. ", NetSide());
    }
    u64 id;
    if (!NetPeer(id)) {
        if (!n.ready && now - n.t0 > 5000) {
            n.ready = true;
            Log("EN LINEA: sin rival directo (espectador o sala); solo se observa");
        }
        return;
    }
    if (!n.peer) {
        n.peer = true;
        n.tHello = now - 1000;
        Log("EN LINEA: rival encontrado (Steam terminado en %03lu)", (u32)(id % 1000));
    }
    NetPoll(id);
    if (!(n.has && n.acked) && !n.bad && n.hellos < 40 && now - n.tHello >= 250) {
        n.tHello = now;
        ++n.hellos;
        NHello h = {NH('H'), kStamp, (BYTE)n.has};
        NetTx(&h, sizeof h, id);
        if (n.hellos == 40 && !n.has) Log("EN LINEA: el rival no contesta; no tiene el mod. Se sigue sin enviar nada mas");
    }
    if (n.has && now - n.tPing >= 500) {
        n.tPing = now;
        NPing p = {NH('P'), (DWORD)(u64)Ms(), -1};
        NetTx(&p, sizeof p, id);
    }
    if (arg != 1 || g_reg.empty()) return;
    if (g_lastPause) {
        ++n.waits;
        return;
    }
    ++n.frames;
    if (Phase() == 7 && !n.told && n.frames > 60) NetSummary("fin de la pelea", false);
    if (n.frames % 60 == 0) {
        if (n.has)
            Title("CPEX rollback v0.9.4 | rival con mod | ping %.0f ms | netcode normal", n.pings ? n.rttSum / n.pings : 0);
        else
            Title("CPEX rollback v0.9.4 | %s", n.bad           ? "el rival tiene otra version del mod"
                                               : n.hellos < 40 ? "buscando el mod del rival"
                                                               : "el rival no tiene el mod: netcode normal");
    }
}

// ---- La partida con rollback
// Los dos PCs acuerdan el frame exacto en que empieza el rollback (el contador del juego es el mismo en ambos).
static void StartMsg(const NStart& s, u64 id) {
    if (g_rm != R_OFF || g_reg.empty()) return;  // si aqui no se puede hacer rollback, no aceptar: el rival esperaria en vano
    DWORD k = NetKey();
    bool ok = (s.key >> 16) == (k >> 16) && s.key > k;
    if (s.h.t == 'B' && NetSide() == 2) {
        if (s.key == g_startKey || ok) {
            if (g_startKey != s.key) Log("RED: el rival propone empezar en %lX (ahora %lX)", s.key, k);
            g_startKey = s.key;
            NStart a = {NH('A'), s.key};
            NetTx(&a, sizeof a, id);
        }
    } else if (s.h.t == 'A' && NetSide() == 1 && s.key == g_propKey && ok) {
        if (g_startKey != s.key) Log("RED: el rival acepta empezar en %lX (ahora %lX)", s.key, k);
        g_startKey = s.key;
    }
}

// Proponer al rival el frame en que empieza el rollback.
static void Propose(u64 id) {
    if (NetSide() != 1 || g_startKey) return;
    DWORD k = NetKey(), now = GetTickCount();
    if ((k >> 16) != (g_propKey >> 16) || k >= g_propKey) {
        g_propKey = k + 90;
        g_tProp = 0;
    }
    if (now - g_tProp >= 80) {
        g_tProp = now;
        NStart s = {NH('B'), g_propKey};
        NetTx(&s, sizeof s, id);
    }
}
