// CPEX Rollback: rollback para BlazBlue Chronophantasma Extend (Steam). GPL-3.0, ver LICENSE.
// La partida con rollback: la sesion de GGPO y lo que se hace en cada frame.
#pragma once

static bool g_netHooks;
int ggpo_confirmed_frame(GGPOSession*);
static bool g_ready, g_ggAbort;
static double g_ggMs, g_ggMax;
static GGPOSession* g_me;
static GGPOPlayerHandle g_meL, g_meR;
static void *g_ggSelf, *g_ggEdx;
static std::vector<Frame> g_pool;
static std::deque<Frame> g_env;
static std::vector<WORD> g_hist;
static std::vector<char> g_histP;
static int g_tries, g_nextSum, g_waitLock;
static bool g_added;
static bool g_ph7;
static DWORD g_rT0, g_rEnd;
static int g_rSide;

// Un frame ya jugado, otra vez y sin dibujar.
static void Again(int f, const WORD* w) {
    int sl = f & 15;
    CtlLoad(g_env[f]);
    g_word[sl][0] = w[0];
    g_word[sl][1] = w[1];
    g_wordSet[sl] = 3;
    g_paused[sl] = g_histP[f];
    g_pausedSet[sl] = 1;
    g_replay = sl;
    Resim(g_ggSelf, g_ggEdx, g_env[f]);
    g_replay = -1;
}
static void RecFix(int f, const WORD* w);

static bool __cdecl CbBegin(const char*) { return true; }
static bool __cdecl CbLog(char*, unsigned char*, int) { return true; }
static void GgAssert(const char* m) { Log("GGPO ERROR INTERNO: %s (frame %d)", m, g_n); }
void (*g_ggpo_assert)(const char*) = GgAssert;
static void __cdecl CbFree(void*) {}
static bool __cdecl CbEvent(GGPOEvent* e) {
    if (e->code == GGPO_EVENTCODE_RUNNING)
        g_ready = true;
    else if (e->code == GGPO_EVENTCODE_TIMESYNC)
        g_sleep += e->u.timesync.frames_ahead;
    else if (e->code == GGPO_EVENTCODE_DISCONNECTED_FROM_PEER)
        g_ggAbort = true;
    return true;
}

// GGPO pide guardar el estado antes del frame f.
static bool __cdecl CbSave(unsigned char** b, int* len, int* sum, int f) {
    Frame& x = g_pool[f % g_pool.size()];
    Save(x.s);
    x.n = f;
    *b = (unsigned char*)&x;
    *len = sizeof(void*);
    *sum = 0;
    return true;
}

// GGPO detecta que predijo mal un control: volver al frame indicado.
static bool __cdecl CbLoad(unsigned char* b, int) {
    if (!g_gg) return true;
    Frame& x = *(Frame*)b;
    int d = g_n - x.n;
    ++g_rbN;
    g_rbFrames += d;
    g_rbMax = std::max(g_rbMax, d);
    OsdRollback(d);
    LoadBack(x.s);
    g_rbCur = x.n;
    return true;
}

// GGPO pide rehacer un frame con los controles corregidos.
static bool __cdecl CbAdvance(int) {
    if (!g_gg) return true;
    WORD w[2];
    int d = 0;
    ggpo_synchronize_input(g_me, w, sizeof w, &d);
    g_hist[g_rbCur * 2] = w[0];
    g_hist[g_rbCur * 2 + 1] = w[1];
    Again(g_rbCur, w);
    RecFix(g_rbCur, w);
    ++g_rbCur;
    ggpo_advance_frame(g_me);
    return true;
}

static void RealPump();
static void Idle() {
    if (g_rm != R_OFF) RealPump();
    if (g_me) ggpo_idle(g_me, 0);
}
static void EndSession() {
    if (g_me) ggpo_close_session(g_me);
    g_me = nullptr;
    g_gg = g_hold = false;
    g_env.clear();
}

// Corregir tambien la repeticion que graba el juego.
static void RecFix(int f, const WORD* w) {  // la repeticion que graba el juego: corregir lo que se habia predicho
    if (g_rm != R_PLAY) return;
    const Frame& e = g_env[f];
    if (e.ri < 0 || e.ri >= 0x3840 || e.rr < 0 || e.rr >= 6) return;
    if (!kRealGame) return;
    u32 rec = Recorder();
    for (int s = 0; s < 2; ++s) *(WORD*)(rec + 0x684 + ((e.rr * 2 + s) * 0x3840 + e.ri) * 2) = w[s];
}
static int RealSend(void*, const char* b, int n) {
    std::string s(sizeof(NHead), 0);
    NHead h = NH('G');
    memcpy(&s[0], &h, sizeof h);
    s.append(b, n);
    NetTx(s.data(), s.size(), g_realId);
    return n;
}
static int RealRecv(void*, char* b, int cap) {
    if (g_ggIn.empty()) return 0;
    int n = std::min(cap, (int)g_ggIn.front().size());
    memcpy(b, g_ggIn.front().data(), n);
    g_ggIn.pop_front();
    return n;
}
static void RealPump() { NetPoll(g_realId); }
static void PadEnd() {  // como bbcse: al acabar, controles de reserva para que la red del juego no espere a nadie
    if (!g_sendSes) return;
    WORD* c = NetCount(g_rSide - 1);
    if (!c || *c + 30 >= 0x3840) return;
    Log("RED: 30 controles de reserva desde %u", *c);
    for (int i = 0; i < 30; ++i) ((int(__fastcall*)(u32, u32, u32, u32))kSendFn)(g_sendSes, 0, g_rSide - 1, g_netw[g_rSide - 1]);
}
static void RealClose() {
    if (g_rm == R_OFF) return;
    EndSession();
    g_ggIn.clear();
    g_rm = R_OFF;
    g_live = false;
    Log("RED: sesion cerrada");
}

// Resumen de la pelea en el registro.
static void RealReport(const char* why) {
    g_baseMine.clear();
    NetState& n = g_net;
    Log("ROLLBACK terminado (%s): %d frames, %d rollbacks (media %.1f, max %d), %d frames de espera (%d en cambios de round)",
        why, g_n, g_rbN, g_rbN ? (double)g_rbFrames / g_rbN : 0, g_rbMax, g_holds, g_waitLock);
    Log("   ping: media %.0f ms, min %d, max %d; mensajes enviados %d, recibidos %d", n.pings ? n.rttSum / n.pings : 0, n.rttMin,
        n.rttMax, n.sent, n.recv);
    Log("   DOS PCs: %d comparaciones, %d iguales, %d distintas -> %s. Por zona: azar %d, gestor %d, P1 %d, P2 %d, objetos %d, "
        "posicion %d",
        n.same + n.diff, n.same, n.diff,
        n.hard   ? "DESINCRONIZADO"
        : n.diff ? "SINCRONIZADO, con campos dudosos"
        : n.same ? "SINCRONIZADO"
                 : "sin datos",
        n.diffBy[0], n.diffBy[1], n.diffBy[2], n.diffBy[3], n.diffBy[4], n.diffBy[5]);
    Log("   reparto: %d frames cedidos, ventaja actual %+.1f frames", n.paces, n.adv);
    Log("   en este PC: coste medio %.2f ms, max %.2f ms, %d de %d sobre 16,6 ms", g_ggTicks ? g_ggMs / g_ggTicks : 0, g_ggMax,
        g_slow, g_ggTicks);
    Log("   datos en pantalla: %ld llamadas, %ld dibujos, %ld fallos", g_osdCalls, g_osdFrames, g_osdFail);
    Log("   sonido: %ld al jugar, %ld repetidos silenciados, %ld nuevos; comienzos de round rehechos %ld", g_sndLive, g_sndMute,
        g_sndNew, g_roundRe);
}

// Empezar la sesion en el frame acordado con el rival.
static bool RealBegin(void* self, u64 id) {
    if (!g_netHooks || !Room()) {
        Log("RED: rollback no disponible");
        return false;
    }
    g_hist.clear();
    g_histP.clear();
    g_env.clear();
    g_net.mine.clear();
    g_net.his.clear();
    g_net.outN = 0;
    g_net.advN = 0;
    g_net.adv = 0;
    g_ready = g_ggAbort = false;
    g_n = g_rbN = g_rbFrames = g_rbMax = g_holds = g_sleep = g_ggTicks = g_slow = 0;
    g_ggMs = g_ggMax = 0;
    g_sndLive = g_sndMute = g_sndNew = 0;
    g_roundRe = 0;
    g_scState = Scene(self);
    if (g_pool.size() != 12) g_pool.resize(12);
    for (auto& f : g_pool) f.n = -1;
    g_nextSum = 0;
    BaseReset();
    g_waitLock = 0;
    g_added = false;
    g_live = false;
    g_netw[0] = g_netw[1] = 5;
    // El azar visual no va igual en los dos PCs: para la simulacion se parte de una copia del azar de la pelea, que si es igual.
    const u32 q1 = g_rng + kRngSize;
    memcpy(g_visSim, (void*)q1, kRngSize);
    *(u32*)(g_visSim + 0x9C8) = *(u32*)(q1 + 0x9C8) - q1 + g_rng;
    g_ggIn.clear();
    g_realId = id;
    g_rSide = NetSide();
    g_rm = R_SYNC;
    g_rT0 = GetTickCount();
    GGPOSessionCallbacks a = {CbBegin, CbSave, CbLoad, CbLog, CbFree, CbAdvance, CbEvent};
    GGPOPlayer p;
    memset(&p, 0, sizeof p);
    p.size = sizeof p;
    strcpy(p.u.remote.ip_address, "10.0.0.1");
    p.u.remote.port = 7000;
    char nm[] = "cpex";
    srand(GetTickCount() ^ GetCurrentProcessId() ^ (u32)g_rSide << 20);
    g_ggpo_next_transport = {&g_ggIn, RealSend, RealRecv};
    bool ok = GGPO_SUCCEEDED(ggpo_start_session(&g_me, &a, nm, 2, 2, 7000));
    for (int k = 1; k <= 2 && ok; ++k) {
        bool me = k == g_rSide;
        p.type = me ? GGPO_PLAYERTYPE_LOCAL : GGPO_PLAYERTYPE_REMOTE;
        p.player_num = k;
        ok &= GGPO_SUCCEEDED(ggpo_add_player(g_me, &p, me ? &g_meL : &g_meR));
    }
    if (!ok) {
        Log("RED: GGPO no pudo iniciar");
        RealClose();
        return false;
    }
    ggpo_set_disconnect_timeout(g_me, 8000);
    ggpo_set_disconnect_notify_start(g_me, 2000);
    ggpo_set_frame_delay(g_me, g_meL, 2);
    g_gg = true;
    Log("RED: los dos tienen el mod. Conectando GGPO en el frame %d (fase %d, lado %d, clave %lX)", g_net.frames, Phase(),
        g_rSide, NetKey());
    return true;
}
static void RealSums() {  // firmas de estados definitivos, para compararlas con las del rival
    NetState& n = g_net;
    int conf = ggpo_confirmed_frame(g_me);
    if (!g_baseOk) {
        if (g_baseMine.empty()) {
            Frame& f = g_pool[0];
            if (f.n == 0) BaseTake(f.s[1]);
        }
        if (!g_baseMine.empty() && g_baseGot == (1u << kParts) - 1)
            BaseDone();
        else if (GetTickCount() - g_baseT >= 250 && g_baseAsk < 60) {
            g_baseT = GetTickCount();
            if (++g_baseAsk == 60) Log("PUNTO DE PARTIDA: el rival no lo envia (version anterior): no se compara");
            NAsk a = {NH('D'), g_baseGot};
            NetTx(&a, sizeof a, g_realId);
        }
        g_nextSum = g_n / 30 * 30 + 30;
        return;
    }
    while (g_nextSum < g_n && g_nextSum <= conf + 1) {
        Frame& f = g_pool[g_nextSum % g_pool.size()];
        if (f.n == g_nextSum) {
            NSum s;
            s.key = g_nextSum;
            NetHashes(f.s, s.h);
            n.mine[s.key] = s;
            for (int k = 3; k > 0; --k) n.out[k] = n.out[k - 1];
            n.out[0] = s;
            if (n.outN < 4) ++n.outN;
            NSums x;
            x.h = NH('S');
            x.n = n.outN;
            memcpy(x.s, n.out, sizeof x.s);
            NetTx(&x, sizeof(NHead) + 1 + n.outN * sizeof(NSum), g_realId);
        }
        g_nextSum += 30;
    }
    NetCompare();
}

// Un frame real: conectar, leer el control propio, dejar que GGPO corrija, avanzar y comprobar el final.
static void RealTick(void* self, void* edx) {
    g_ggSelf = self;
    g_ggEdx = edx;
    double t0 = Ms();
    NetState& n = g_net;
    if (g_rm == R_SYNC) {
        Idle();
        if (!g_ready) {
            if (GetTickCount() - g_rT0 > 8000 || g_ggAbort) {
                Log("RED: GGPO no conecto; sigue el netcode del juego");
                RealClose();
                g_update(self, edx, 1);
                return;
            }
            Held(self, edx);
            return;
        }
        Log("RED: GGPO conectado en %lu ms. EMPIEZA EL ROLLBACK", GetTickCount() - g_rT0);
        g_rm = R_PLAY;
    }
    Frame live;
    CtlSave(live);
    int rb = g_rbN;
    Idle();
    if (g_rbN != rb) CtlLoad(live);
    if (g_ggAbort) {
        RealReport("SE PERDIO LA CONEXION");
        Title("CPEX rollback v0.9.4 | se perdio la conexion con el rival");
        RealClose();
        g_net.told = true;
        g_tries = 99;
        g_update(self, edx, 1);
        return;
    }
    bool go = false;
    int ph = Phase();
    bool lock = ph != 2 && ph != 3 && g_n > 0;  // en cambios de round se espera el control real del rival
    if (g_sleep > 0 && g_ggTicks % 10 == 0)
        --g_sleep;
    else if (ph == 3 && n.advN >= 25 && n.adv > 0.5) {
        ++n.paces;
        n.adv -= 1;
        n.advN = 1;
    }  // voy por delante: cedo un frame
    else {
        if (!g_added) {
            WORD in = ReadLocalNet();
            g_added = GGPO_SUCCEEDED(ggpo_add_local_input(g_me, g_meL, &in, sizeof in));
        }
        if (g_added && lock && ggpo_confirmed_frame(g_me) < g_n) {
            DWORD t = GetTickCount();
            while (GetTickCount() - t < 6 && ggpo_confirmed_frame(g_me) < g_n) {
                Sleep(1);
                Idle();
            }
        }
        if (g_added && (!lock || ggpo_confirmed_frame(g_me) >= g_n)) {
            int d = 0;
            go = GGPO_SUCCEEDED(ggpo_synchronize_input(g_me, g_netw, sizeof g_netw, &d));
        } else if (g_added)
            ++g_waitLock;
    }
    if (go) {
        g_added = false;
        int sl = g_n & 15;
        g_cur = sl;
        g_pausedSet[sl] = g_wordSet[sl] = 0;
        g_env.push_back(live);
        Frame& e = g_env.back();
        e.snd.clear();
        if (kRealGame) {
            u32 rec = Recorder();
            e.ri = Rd(rec + 0xB8C88);
            e.rr = Rd(rec + 0xB8C8C);
        }
        g_hist.push_back(g_netw[0]);
        g_hist.push_back(g_netw[1]);
        g_histP.push_back(0);
        g_snd = &e.snd;
        g_live = true;
        Upd(self, edx, 1);
        g_live = false;
        g_snd = nullptr;
        g_histP[g_n] = g_pausedSet[sl] ? g_paused[sl] : 0;
        ++g_n;
        ggpo_advance_frame(g_me);
        if (Phase() != ph || Scene(self) != g_scState) {
            int m = g_rbN;
            DWORD t = GetTickCount();
            double w0 = Ms();
            while (GetTickCount() - t < 3000 && !g_ggAbort) {
                Idle();
                if (ggpo_confirmed_frame(g_me) >= g_n - 1) {
                    Idle();
                    break;
                }
                Sleep(1);
            }
            if (g_rbN != m) CtlLoad(live);
            bool sure = ggpo_confirmed_frame(g_me) >= g_n - 1;
            Log("ETAPA: frame %d, fase %d -> %d, escena %d, espera %lu ms%s%s", g_n, ph, Phase(), Scene(self), GetTickCount() - t,
                g_rbN != m ? ", con correccion" : "", sure ? "" : ", SIN CONFIRMAR");
            if (Phase() == 7 || Scene(self) != g_scState) {  // final: avisar al rival y dejar que el juego siga
                g_nextSum = std::min(g_nextSum, g_n - 1) / 30 * 30;
                RealSums();
                t = GetTickCount();
                while (GetTickCount() - t < 300) {
                    Idle();
                    NetCompare();
                    Sleep(1);
                }
                PadEnd();
                RealReport(sure ? "fin de la pelea" : "fin de la pelea sin confirmar");
                g_net.told = true;
                Title("CPEX rollback v0.9.4 | pelea terminada | %s", n.hard   ? "DESINCRONIZADO"
                                                                   : n.diff ? "sincronizado (con dudas)"
                                                                            : "sincronizado");
                g_gg = false;
                g_rm = R_END;
                g_rEnd = GetTickCount();
                return;
            }
            t0 += Ms() - w0;
        }
    } else {
        ++g_holds;
        Held(self, edx);
    }
    if (g_n > 40 && go) {
        Frame& o = g_env[g_n - 40];
        std::string().swap(o.ctl);
        std::vector<Snd>().swap(o.snd);
    }
    RealSums();
    DWORD now = GetTickCount();
    if (now - n.tPing >= 80) {
        n.tPing = now;
        NPing p = {NH('P'), (DWORD)(u64)Ms(), -1};
        NetTx(&p, sizeof p, g_realId);
    }
    OsdShow(n.pings ? n.rttE : -1, Phase());
    double ms = Ms() - t0;
    ++g_ggTicks;
    g_ggMs += ms;
    g_ggMax = std::max(g_ggMax, ms);
    g_slow += ms > 16.6;
    if (g_ggTicks % 30 == 0)
        Title("CPEX rollback v0.9.4 | ROLLBACK ACTIVO | ping %.0f ms | rollbacks %d (max %d) | %s",
              n.pings ? n.rttSum / n.pings : 0, g_rbN, g_rbMax,
              n.hard   ? "DESINCRONIZADO"
              : n.diff ? "sincronizado (con dudas)"
              : n.same ? "sincronizado"
                       : "comprobando");
}

// Decidir en cada frame en linea si lo lleva el rollback o la red normal del juego.
static bool RealUpdate(void* self, void* edx, int arg) {  // true si ya se encargo de este frame en linea
    NetState& n = g_net;
    if ((g_rm == R_END || n.told) && Phase() != 7 && Phase() < 3 && g_ph7) {
        RealClose();
        n = NetState();
        g_tries = 0;
        g_startKey = g_propKey = 0;
        g_ph7 = false;
        Log("RED: pelea nueva en la misma escena");
    }
    if (Phase() == 7) g_ph7 = true;
    if (g_rm == R_END) {
        if (GetTickCount() - g_rEnd > 3000)
            RealClose();
        else if (g_me)
            Idle();
        return false;
    }  // menu final: lo lleva el juego
    if (g_rm != R_OFF) {
        if (arg == 1) RealTick(self, edx);
        return true;
    }
    u64 id;
    if (arg != 1 || !n.on || !n.has || !n.acked || g_reg.empty() || g_tries >= 2 || Phase() > 3 || NetSide() > 2 || !NetPeer(id))
        return false;
    DWORD k = NetKey();
    if (g_startKey && (k > g_startKey || (k >> 16) != (g_startKey >> 16))) {
        Log("RED: se paso el frame acordado (%lX, ahora %lX)", g_startKey, k);
        g_startKey = g_propKey = 0;
    }
    if (!g_startKey) {
        Propose(id);
        return false;
    }
    if (k != g_startKey) return false;
    g_startKey = g_propKey = 0;
    ++g_tries;
    if (!RealBegin(self, id)) return false;
    RealTick(self, edx);
    return true;
}
