// CPEX Rollback: rollback para BlazBlue Chronophantasma Extend (Steam). GPL-3.0, ver LICENSE.
// El estado completo de la pelea: que zonas de memoria hay que guardar, y como guardarlas y cargarlas.
#pragma once

static const u32 kCharSize = 0x241EC, kObjSize = 0x21BC, kObjCount = 400, kListSize = 0x648, kRngSize = 0x9CC;
static int Phase() { return (int)Rd(kMgr + 0x627B0); }
static int Scene(void* self) { return *(int*)((u32)self + 0x2C); }

struct Region {
    const char* name;
    u32 addr, size, stride;
    std::vector<u32> nodes;
    bool crit;
};  // nodes: bloques sueltos de 'stride' bytes
static std::vector<Region> g_reg;
static void* g_scene;
static u32 g_rng, g_rngN;
typedef std::vector<std::string> Snap;

// Azar visual: la simulacion y el dibujo gastan numeros del mismo generador. Al rehacer no se dibuja, asi que cada uno
// lleva aqui su propia cuenta. g_visSim es la de la simulacion (se guarda con la pelea); g_visOut, la de todo lo demas.
static u8 g_visSim[0x9CC], g_visOut[0x9CC];
static bool g_visOn, g_visReady;
static void VisIn() {
    if (!g_visReady || g_visOn) return;
    memcpy(g_visOut, (void*)g_rng, 0x9CC);
    memcpy((void*)g_rng, g_visSim, 0x9CC);
    g_visOn = true;
}
static void VisOut() {
    if (!g_visOn) return;
    memcpy(g_visSim, (void*)g_rng, 0x9CC);
    memcpy((void*)g_rng, g_visOut, 0x9CC);
    g_visOn = false;
}

// Array de Mersenne Twister: puntero en .data, cantidad en [p-4], cada elemento con su cursor dentro de si mismo.
static void FindRng() {
    g_rng = 0;
    std::map<u32, bool> seen;
    int hits = 0;
    for (u32 a = g_dataA; a + 4 <= g_dataA + g_dataN; a += 4) {
        u32 p = *(u32*)a;
        if ((p & 3) || p < 0x10000 || p >= 0xFFFF0000 || seen.count(p)) continue;
        if (p >= g_dataA && p < g_dataA + g_dataN) continue;
        seen[p] = true;
        if (!Ok(p - 4, 4 + kRngSize)) continue;
        u32 n = *(u32*)(p - 4);
        if (n < 1 || n > 64 || !Ok(p, n * kRngSize)) continue;
        int good = 0;
        bool bad = false;
        for (u32 i = 0; i < n && !bad; ++i) {
            u32 q = p + i * kRngSize, cur = *(u32*)(q + 0x9C8), left = *(u32*)(q + 0x9C0), init = *(u32*)(q + 0x9C4);
            if (init == 1 && left <= 0x270 && cur <= q + 0x9C0 && (cur >= q || left == 1))
                ++good;
            else if (init != 0)
                bad = true;
        }
        if (bad || !good) continue;
        Log("AZAR: puntero en %08lX -> %08lX, %lu generadores, %d activos", a, p, n, good);
        if (!hits++) {
            g_rng = p;
            g_rngN = n;
        }
    }
    if (!hits) Log("AZAR: no encontrado");
}

static int g_fxOk;
// Los bloques de efectos son siempre los mismos mientras el juego esta abierto. Si una pelea empieza con efectos de la
// anterior todavia ocupados (visto en el directo del 23-12-2026), no salen en la lista de libres: se usa la lista completa.
static std::vector<u32> g_fxAll[3];
static u32 g_fxFrom, g_fxSz[3];
static void FxPools(std::vector<Region>& out) {
    u32 r = ((u32(__cdecl*)())kFxGet)();
    if (!Ok(r, 0x54)) {
        Log("EFECTOS: registro no legible");
        return;
    }
    out.push_back({"fx-reg", r, 0x54, 0});
    static const char* nm[3] = {"fx-particulas", "fx-grupos", "fx-efectos"};
    for (int i = 0; i < 3; ++i) {
        std::vector<u32> v;
        u32 n = *(u32*)(r + 8 + 12 * i);
        while (n && v.size() < 20000 && Ok(n, 16)) {
            v.push_back(n);
            n = *(u32*)(n + 4);
        }
        std::sort(v.begin(), v.end());
        const std::vector<u32>& all = g_fxAll[i];
        if (g_fxFrom == r && !all.empty() && v.size() < all.size() && std::includes(all.begin(), all.end(), v.begin(), v.end())) {
            bool ok = true;
            for (size_t k = 0; k < all.size() && ok; ++k) ok = Ok(all[k], g_fxSz[i]);
            Log("EFECTOS %s: %u libres de %u, quedan ocupados de antes; se usa la lista completa %s", nm[i], (unsigned)v.size(),
                (unsigned)all.size(), ok ? "ok" : "NO VALIDO");
            if (ok) {
                out.push_back({nm[i], all[0], (u32)all.size() * g_fxSz[i], g_fxSz[i], all});
                ++g_fxOk;
            }
            continue;
        }
        if (v.size() < 8) {
            Log("EFECTOS %s: solo %u libres", nm[i], (unsigned)v.size());
            continue;
        }
        u32 st = 0xFFFFFFFF;
        for (size_t k = 1; k < v.size(); ++k) st = std::min(st, v[k] - v[k - 1]);
        // Cada nodo es una reserva propia del heap: paso minimo = datos + 8 bytes de cabecera de Windows.
        static const u32 want[3] = {5000, 1024, 512};
        u32 sz = st - 8;
        bool ok = v.size() == want[i] && st > 24 && st < 0x1000;
        for (size_t k = 0; k < v.size() && ok; ++k) ok = Ok(v[k], sz);
        Log("EFECTOS %s: %u libres (esperados %lu), 0x%lX bytes cada uno %s", nm[i], (unsigned)v.size(), want[i], sz,
            ok ? "ok" : "NO VALIDO");
        if (ok) {
            out.push_back({nm[i], v[0], (u32)v.size() * sz, sz, v});
            if (g_fxFrom != r)
                for (auto& x : g_fxAll) x.clear();
            g_fxFrom = r;
            g_fxAll[i] = v;
            g_fxSz[i] = sz;
            ++g_fxOk;
        }
    }
    u32 arr = *(u32*)(r + 0x34), cnt = *(u32*)(r + 0x38);
    Log("EFECTOS tabla %08lX x%lu", arr, cnt);
    if (cnt == 64 && Ok(arr, 64 * 0x50)) out.push_back({"fx-tabla", arr, 64 * 0x50, 0x50});
}
// Fundidos de pantalla: 10 objetos. Avanzan dentro de la simulacion y las etapas del combate esperan a que terminen.
static void FadeRegs(std::vector<Region>& v) {
    static char nm[10][12];
    char s[200];
    int l = 0;
    s[0] = 0;
    for (int i = 0; i < 10; ++i) {
        u32 o = Rd(kFade + 4 * i);
        if (!o || !Ok(o, 0x18)) {
            l += snprintf(s + l, sizeof s - l, " -");
            continue;
        }
        const u32 n = 0x18;  // campos comunes de CFadeTask, leidos del codigo
        snprintf(nm[i], sizeof nm[i], "fundido%d", i);
        v.push_back({nm[i], o, n, 0, {}, i < 2});
        l += snprintf(s + l, sizeof s - l, " %08lX", *(u32*)o);
    }
    Log("   fundidos (tablas):%s", s);
}

// ---- Mandos: historial que el juego guarda de cada uno.
struct Snd {
    char op;
    u32 bank, key;
    int res;
    bool used;
};
struct Frame {
    std::vector<Snd> snd;
    Snap s;
    std::string ctl;
    int ctlN;
    int n;
    int ri = -1, rr = 0;
};
struct Ctl {
    u32 obj;
    std::vector<u32> nodes;
};
static Ctl g_ctl[8];
static int g_ctlN;
static int CtlIndex(u32 o) {
    for (int i = 0; i < g_ctlN; ++i)
        if (g_ctl[i].obj == o) return i;
    if (g_ctlN >= 8 || !g_scene || !Ok(o, 0x60)) return -1;
    Ctl& c = g_ctl[g_ctlN];
    c.obj = o;
    c.nodes.clear();
    u32 n = *(u32*)(o + 0x20);
    for (int k = 0; k < 128 && n && Ok(n, 0x14) && std::find(c.nodes.begin(), c.nodes.end(), n) == c.nodes.end(); ++k) {
        c.nodes.push_back(n);
        n = *(u32*)(n + 4);
    }
    Log("CONTROL %d: objeto %08lX tabla %08lX, historial de %u entradas", g_ctlN, o, *(u32*)o, (unsigned)c.nodes.size());
    return g_ctlN++;
}
static void CtlSave(Frame& f) {
    f.ctlN = g_ctlN;
    f.ctl.clear();
    for (int i = 0; i < g_ctlN; ++i) {
        f.ctl.append((char*)g_ctl[i].obj, 0x48);
        for (u32 n : g_ctl[i].nodes) f.ctl.append((char*)n, 0x14);
    }
}
static void CtlLoad(const Frame& f) {
    const char* p = f.ctl.data();
    for (int i = 0; i < f.ctlN; ++i) {
        memcpy((void*)g_ctl[i].obj, p, 0x48);
        p += 0x48;
        for (u32 n : g_ctl[i].nodes) {
            memcpy((void*)n, p, 0x14);
            p += 0x14;
        }
    }
}

// Se llama una vez por escena de pelea, en su primer frame: los efectos estan casi todos libres.
static void Setup(void* scene) {
    g_visReady = false;
    g_scene = scene;
    g_reg.clear();
    u32 l[3] = {Rd(kMgr + 0x6276C), Rd(kMgr + 0x62770), Rd(kMgr + 0x62774)}, pool = Rd(kMgr + 0x62778), ch = Rd(kMgr + 0x6277C);
    Log("ESCENA %p: personajes %08lX, objetos %08lX, listas %08lX %08lX %08lX", scene, ch, pool, l[0], l[1], l[2]);
    if (!Ok(ch, 2 * kCharSize) || !Ok(pool, kObjCount * kObjSize) || !Ok(l[0], kListSize) || !Ok(l[1], kListSize) ||
        !Ok(l[2], kListSize)) {
        Log("   memoria no valida; guardar queda desactivado");
        return;
    }
    Log("   comprobacion: P1 %s, P2 %s, objeto 0 %s, objeto 1 %s", Rd(l[0]) == ch ? "ok" : "NO",
        Rd(l[0] + 4) == ch + kCharSize ? "ok" : "NO", Rd(l[0] + 8) == pool ? "ok" : "NO",
        Rd(l[0] + 12) == pool + kObjSize ? "ok" : "NO");
    if (Rd(l[0]) != ch || Rd(l[0] + 4) != ch + kCharSize || Rd(l[0] + 8) != pool) return;
    g_ctlN = 0;
    FindRng();
    std::vector<Region> v = {{"gestor", kMgr, kMgrSize, 0},
                             {"personajes", ch, 2 * kCharSize, kCharSize},
                             {"objetos", pool, kObjCount * kObjSize, kObjSize},
                             {"lista1", l[0], kListSize, 0},
                             {"lista2", l[1], kListSize, 0},
                             {"lista3", l[2], kListSize, 0},
                             {"camara", kCam, kCamSize, 0},
                             {"etc", kEtc, kEtcSize, 0}};
    for (auto& x : v) x.crit = x.addr != kCam && x.addr != kEtc;
    if (!g_rng || g_rngN < 2) {
        Log("   sin azar: guardar queda desactivado");
        return;
    }
    memcpy(g_visSim, (void*)g_rng, kRngSize);
    v.push_back({"azar-visual", (u32)g_visSim, kRngSize, 0, {}, true});
    v.push_back({"azar-pelea", g_rng + kRngSize, (g_rngN - 1) * kRngSize, kRngSize, {}, true});
    if (kCamList) {
        u32 cam = ((u32(__fastcall*)(u32, u32, u32))kCamFind)(((u32(__cdecl*)())kCamList)(), 0, kCam + 0xC4);
        if (Ok(cam, 0x11C))
            v.push_back({"camara-3d", cam, 0x11C, 0, {}, false});
        else
            Log("   camara 3d no encontrada (%08lX)", cam);
    }
    for (int p = 0; p < 2; ++p) {  // anillo de entradas: +4 siguiente, +0xC botones, +0x10 frames mantenidos
        std::vector<u32> n;
        u32 a = Rd(kMgr + 0x627E8 + p * 0x1C + 0xC);
        bool closed = false;
        while (n.size() < 4096 && Ok(a, 0x14)) {
            if (!n.empty() && a + 0xC == n[0]) {
                closed = true;
                break;
            }
            n.push_back(a + 0xC);
            a = *(u32*)(a + 4);
        }
        Log("   historial de botones P%d: %u entradas %s", p + 1, (unsigned)n.size(), closed ? "ok" : "NO VALIDO");
        if (!closed) {
            Log("   guardar queda desactivado");
            return;
        }
        v.push_back({p ? "historial-P2" : "historial-P1", n[0], (u32)n.size() * 8, 8, n, true});
    }
    v.push_back({"escena", (u32)scene + 0x2C, 0x4C, 0, {}, true});
    if (kCtl0) {  // Contadores sueltos en .data que la v0.3.1 detecto cambiando.
        std::vector<u32> f = {0x878DF4, 0xAA7DC0};
        v.push_back({"contadores", f[0], (u32)f.size() * 4, 4, f, false});
    }
    g_fxOk = 0;
    FxPools(v);
    if (g_fxOk != 3) {
        Log("   efectos incompletos: guardar queda desactivado para no colgar el juego");
        return;
    }
    FadeRegs(v);
    u32 t = 0;
    for (auto& x : v) t += x.size;
    g_reg = v;
    g_visReady = true;
    Log("   %u zonas, %lu KB por estado", (unsigned)v.size(), t / 1024);
}

// Copiar todas las zonas (guardar) y devolverlas a su sitio (cargar).
static void Save(Snap& s) {
    s.resize(g_reg.size());
    for (size_t i = 0; i < g_reg.size(); ++i) {
        const Region& r = g_reg[i];
        if (r.nodes.empty()) {
            s[i].assign((char*)r.addr, r.size);
            continue;
        }
        s[i].resize(r.size);
        char* o = &s[i][0];
        for (u32 n : r.nodes) {
            memcpy(o, (void*)n, r.stride);
            o += r.stride;
        }
    }
}
static void Load(const Snap& s) {
    for (size_t i = 0; i < g_reg.size(); ++i) {
        const Region& r = g_reg[i];
        const char* o = s[i].data();
        if (r.nodes.empty())
            memcpy((void*)r.addr, o, r.size);
        else
            for (u32 n : r.nodes) {
                memcpy((void*)n, o, r.stride);
                o += r.stride;
            }
    }
}

// Efectos 3D: cada objeto guarda un identificador unico. Al retroceder se liberan los creados despues.
static void Handles(std::vector<u32>& v) {
    v.clear();
    for (int k = 0; k < 402; ++k) {
        u32 o = k < 2 ? g_reg[1].addr + k * 0x241EC : g_reg[2].addr + (k - 2) * 0x21BC;
        if (*(u32*)(o + 0x154) & 2) v.push_back(*(u32*)(o + 0x12CC));
    }
}
static void LoadBack(const Snap& s) {
    std::vector<u32> now, then;
    Handles(now);
    Load(s);
    Handles(then);
    for (u32 h : now)
        if (std::find(then.begin(), then.end(), h) == then.end()) {
            ((void(__fastcall*)(u32, u32, u32))kFx3Free)(((u32(__cdecl*)())kFx3Get)(), 0, h);
        }
}
