// CPEX Rollback: rollback para BlazBlue Chronophantasma Extend (Steam). GPL-3.0, ver LICENSE.
// Firma de la pelea: resume el estado en unos numeros para comprobar que los dos PCs juegan lo mismo.
#pragma once

// Firma que sirve entre dos PCs: solo numeros pequenos (los punteros cambian de un PC a otro) y el azar de la pelea.
enum { H_RNG, H_MGR, H_P1, H_P2, H_OBJ, H_MISC, H_N };
static const char* const kHn[H_N] = {"azar", "gestor", "P1", "P2", "objetos", "posicion"};
static bool Junk(u32 k) {  // restos de memoria que el juego no inicia (v3.0, tercera pelea: fijos desde el primer frame)
    static const WORD j[] = {0x2A4, 0x2A8, 0x2AC, 0x2B4, 0x2B8, 0x2BC, 0x2C4, 0x358, 0x35C, 0x364, 0x36C,
                             0x374, 0x3A4, 0x3DC, 0x3E4, 0x3E8, 0x3EC, 0x438, 0x4A8, 0x568, 0x578, 0x5D8,
                             0x648, 0x6B4, 0x75C, 0x81C, 0x82C, 0x88C, 0x974, 0x984, 0x9A8, 0x9AC};
    for (WORD x : j)
        if (x == k) return true;
    return false;
}
static bool LocalOnly(int zone,
                      u32 key) {  // datos propios de cada PC, medidos con la v2.0: identificadores, dibujo y memoria sin iniciar
    if (zone == 0) return key >= 0x627D4 && key < 0x627E0;
    if (zone != 1) return false;
    return key == 0x1C || (key >= 0xD8 && key < 0xF8) || (key >= 0x128 && key < 0x148) || (key >= 0x9BC && key < 0x1230) ||
           (key >= 0x12C0 && key < 0x12D0) || key == 0x274 || Junk(key);
}
// Numeros grandes que se comparan (los demas pueden ser punteros): campos que en 30 copias reales de dos PCs fueron siempre
// iguales.
static const WORD kBigC[][2] = {{0x250, 0x25C},   {0x260, 0x264},   {0x2D4, 0x2D8},   {0x2DC, 0x2E0},   {0x3F4, 0x3FC},
                                {0x47C, 0x480},   {0x488, 0x48C},   {0x490, 0x4A0},   {0x4AC, 0x4B0},   {0x4B4, 0x4C0},
                                {0x4D4, 0x4D8},   {0x4E0, 0x4E4},   {0x560, 0x564},   {0x5C4, 0x5CC},   {0x640, 0x644},
                                {0x64C, 0x6B0},   {0x6B8, 0x71C},   {0x730, 0x734},   {0x73C, 0x740},   {0x744, 0x754},
                                {0x760, 0x764},   {0x768, 0x774},   {0x788, 0x78C},   {0x794, 0x798},   {0x7A4, 0x7B0},
                                {0x7D0, 0x7E8},   {0x814, 0x818},   {0x878, 0x880},   {0x8F4, 0x8F8},   {0x900, 0x964},
                                {0x98C, 0x990},   {0x9A8, 0x9B0},   {0x1288, 0x1294}, {0x12A0, 0x12A4}, {0x1314, 0x131C},
                                {0x13A0, 0x13B4}, {0x14D8, 0x14E4}, {0x1F68, 0x1F80}, {0x1F88, 0x1FA0}, {0x1FB4, 0x1FC0},
                                {0x1FE4, 0x1FFC}, {0x21D0, 0x21D4}, {0x21D8, 0x21DC}, {0x21E0, 0x21E4}, {0x220C, 0x221C},
                                {0x2298, 0x229C}, {0x22A8, 0x22AC}, {0x22B8, 0x22BC}, {0x22C8, 0x22CC}, {0x22D8, 0x22DC},
                                {0x22E8, 0x22EC}, {0x22F8, 0x22FC}, {0x2308, 0x230C}, {0x2318, 0x231C}, {0x2328, 0x232C},
                                {0x2338, 0x233C}, {0x2348, 0x234C}, {0x2358, 0x235C}, {0x2368, 0x236C}, {0x2378, 0x237C},
                                {0x2388, 0x238C}, {0x2398, 0x239C}, {0x23A8, 0x23AC}, {0x23B8, 0x23BC}, {0x23C8, 0x23CC},
                                {0x23D8, 0x23DC}, {0x23E8, 0x23EC}, {0x23F8, 0x23FC}},
                  kBigO[][2] = {{0x150, 0x154},   {0x254, 0x258},   {0x260, 0x268},   {0x2D0, 0x2E0},   {0x384, 0x388},
                                {0x398, 0x39C},   {0x3C4, 0x3C8},   {0x3F4, 0x3FC},   {0x47C, 0x480},   {0x488, 0x48C},
                                {0x490, 0x4A0},   {0x4AC, 0x4B0},   {0x4B4, 0x4C0},   {0x4E0, 0x4E4},   {0x560, 0x564},
                                {0x5C4, 0x5CC},   {0x640, 0x644},   {0x64C, 0x6B0},   {0x6B8, 0x71C},   {0x730, 0x734},
                                {0x73C, 0x740},   {0x744, 0x754},   {0x760, 0x764},   {0x768, 0x774},   {0x794, 0x798},
                                {0x814, 0x818},   {0x878, 0x880},   {0x8F4, 0x8F8},   {0x900, 0x964},   {0x98C, 0x990},
                                {0x9A8, 0x9B0},   {0x1288, 0x1294}, {0x12A0, 0x12A4}, {0x1314, 0x1324}, {0x1F68, 0x1F7C},
                                {0x1F88, 0x1F9C}, {0x1FE4, 0x1FF8}, {0x20D4, 0x20DC}};
static std::vector<u32> g_cmp[3];  // por zona: 0 no se compara, 1 solo numeros pequenos, 2 todo, 3 todo menos los bits 0x80 y
                                   // 0x80000 (solo se ponen en el PC del que golpea)
static void MakeMasks() {
    const u32 sz[3] = {kMgrSize, kCharSize, kObjSize};
    for (int z = 0; z < 3; ++z) {
        auto& m = g_cmp[z];
        m.assign(sz[z] / 4, 1);
        if (z == 1)
            for (auto& r : kBigC)
                for (u32 k = r[0]; k < r[1]; k += 4) m[k / 4] = 2;
        if (z == 2)
            for (auto& r : kBigO)
                for (u32 k = r[0]; k < r[1]; k += 4) m[k / 4] = 2;
        for (u32 k = 0; k < sz[z]; k += 4)
            if (LocalOnly(z ? 1 : 0, k)) m[k / 4] = 0;
        if (z == 1) m[0x258 / 4] = 3;
    }
}
static u32 Norm(u32 v, u32 t) {
    if (!v || !t) return 0;
    if (t == 1 && v + 0x100000 > 0x200000) return 0x7FFFFFFF;
    return t == 3 ? v & ~0x80080u : v;
}  // 0x80 y 0x80000: el juego solo los pone en el PC del que golpea
static u32 SmallHash(const u32* p, u32 n, int zone, const u8* skip = nullptr) {
    if (g_cmp[0].empty()) MakeMasks();
    const u32* m = g_cmp[zone].data();
    u32 w = g_cmp[zone].size(), a = 0x811C9DC5, i = 0;
    for (u32 k = 0; k < n; ++k) {
        u32 v = Norm(p[k], m[i]);
        if (++i == w) i = 0;
        if (!v || (skip && skip[k])) {
            a = a * 0x01000193 + 1;
            continue;
        }
        a = (a ^ v) * 0x01000193;
        a ^= a >> 15;
    }
    return a;
}

// Punto de partida: lo que ya era distinto entre los dos PCs antes del primer frame (memoria sin iniciar) queda fuera de la
// comparacion.
static const u32 kFine = 0x900, kWords = 0x241EC / 4, kEnt = kFine + (kWords - kFine + 15) / 16, kPart = 500,
                 kParts = (2 * kEnt + kPart - 1) / kPart;
static std::vector<WORD> g_baseMine, g_baseHis;
static u32 g_baseGot;
static bool g_baseOk;
static DWORD g_baseT;
static int g_baseAsk;
static std::vector<u8> g_skipW[2];
static std::string g_base0;
static void BaseReset() {
    g_baseMine.clear();
    g_baseHis.assign(2 * kEnt, 0);
    g_baseGot = 0;
    g_baseOk = false;
    g_baseAsk = 0;
    g_baseT = 0;
    g_skipW[0].clear();
    g_skipW[1].clear();
    g_base0.clear();
}
static void BaseTake(const std::string& chars) {
    if (g_cmp[0].empty()) MakeMasks();
    g_base0 = chars;
    g_baseMine.assign(2 * kEnt, 0);
    for (int p = 0; p < 2; ++p) {
        const u32* w = (const u32*)chars.data() + p * kWords;
        for (u32 e = 0; e < kEnt; ++e) {
            u32 a = 0x811C9DC5, k0 = e < kFine ? e : kFine + (e - kFine) * 16, k1 = e < kFine ? e + 1 : std::min(k0 + 16, kWords);
            for (u32 k = k0; k < k1; ++k) {
                a = (a ^ Norm(w[k], g_cmp[1][k])) * 0x01000193;
                a ^= a >> 15;
            }
            g_baseMine[p * kEnt + e] = (WORD)(a ^ a >> 16);
        }
    }
}
static void BaseDone() {
    int n = 0, shown = 0;
    for (int p = 0; p < 2; ++p) {
        g_skipW[p].assign(kWords, 0);
        for (u32 e = 0; e < kEnt; ++e)
            if (g_baseMine[p * kEnt + e] != g_baseHis[p * kEnt + e]) {
                u32 k0 = e < kFine ? e : kFine + (e - kFine) * 16, k1 = e < kFine ? e + 1 : std::min(k0 + 16, kWords);
                for (u32 k = k0; k < k1; ++k) g_skipW[p][k] = 1;
                ++n;
                if (shown++ < 40)
                    Log("   distinto antes de empezar: P%d +0x%X, aqui %08lX", p + 1, k0 * 4,
                        ((const u32*)g_base0.data())[p * kWords + k0]);
            }
    }
    g_baseOk = true;
    g_base0.clear();
    Log("PUNTO DE PARTIDA comparado: %d datos distintos antes del primer frame%s", n, n ? ", fuera de la comparacion" : "");
}

static int RegIndex(const char* nm) {
    for (size_t i = 0; i < g_reg.size(); ++i)
        if (!strcmp(g_reg[i].name, nm)) return i;
    return -1;
}
static void NetHashes(const Snap& s, u32* h) {
    int rg = RegIndex("azar-pelea");
    u32 a = 0x811C9DC5;
    const char* z = s[rg].data();
    for (u32 g = 0; g + kRngSize <= g_reg[rg].size; g += kRngSize) {
        const u32* q = (const u32*)(z + g);
        for (int k = 0; k < 0x271; ++k) a = (a ^ q[k]) * 0x01000193;
        a = (a ^ (q[0x272] - (g_reg[rg].addr + g))) * 0x01000193;
    }
    h[H_RNG] = a;
    const u32* m = (const u32*)s[0].data();
    const char* c = s[1].data();
    h[H_MGR] = SmallHash(m, kMgrSize / 4, 0);
    h[H_P1] = SmallHash((const u32*)c, kCharSize / 4, 1, g_skipW[0].empty() ? nullptr : g_skipW[0].data());
    h[H_P2] = SmallHash((const u32*)(c + kCharSize), kCharSize / 4, 1, g_skipW[1].empty() ? nullptr : g_skipW[1].data());
    h[H_OBJ] = SmallHash((const u32*)s[2].data(), s[2].size() / 4, 2);
    u32 z2 = m[0x627B0 / 4] << 16 ^ m[0x627B4 / 4];
    for (int p = 0; p < 2; ++p)
        for (u32 k = 0x260; k < 0x274; k += 4) z2 = (z2 ^ *(const u32*)(c + p * kCharSize + k)) * 0x01000193;
    h[H_MISC] = z2;
}
