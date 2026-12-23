// CPEX Rollback: rollback para BlazBlue Chronophantasma Extend (Steam). GPL-3.0, ver LICENSE.
// Lo que se le pregunta al juego: si hay partida en linea, contra quien, los mandos y la grabacion.
#pragma once

static const int kChan = 67;  // canal de Steam del mod; el juego usa el 0
static WORD g_rawIn;          // ultimo control que preparo el juego para enviar
static u32 Gm() { return ((u32(__cdecl*)())0x4637A0)(); }
static bool Online() { return ((int(__fastcall*)(u32))0x4628F0)(Gm()) != 0; }
static int NetSide() { return ((int(__fastcall*)(u32))0x4729C0)(((u32(__cdecl*)())0x4745E0)()); }  // 1, 2; 3 espectador
static u32 Steam() {
    u32 f = *(u32*)0x6E8454;
    u32 n = f ? ((u32(__cdecl*)())f)() : 0;
    return n && Ok(n, 4) ? n : 0;
}
static bool NetPeer(u64& id) {  // el identificador de Steam del otro jugador, tal como lo guarda el juego
    int side = NetSide();
    if (side != 1 && side != 2) return false;
    u32 d = ((u32(__cdecl*)())0x47CC70)(), p = Rd(d + 0x1F0E4 + (side == 1 ? 4 : 0));
    if (!p || p == 0xFFFFFFFF || !Ok(p + 0x70, 8)) return false;
    id = *(u64*)(p + 0x70);
    return (id >> 32) != 0;
}
static bool NetSend(u64 id, const void* b, int n) {
    u32 s = Steam();
    return s && ((bool(__fastcall*)(u32, u32, u32, u32, const void*, u32, int, int))(*(u32**)s)[0])(
                    s, 0, (u32)id, (u32)(id >> 32), b, n, 0, kChan);
}
static int NetRecv(void* b, int cap, u64& id) {
    u32 s = Steam(), n = 0, got = 0;
    if (!s || !((bool(__fastcall*)(u32, u32, u32*, int))(*(u32**)s)[1])(s, 0, &n, kChan)) return 0;
    return ((bool(__fastcall*)(u32, u32, void*, u32, u32*, u64*, int))(*(u32**)s)[2])(s, 0, b, cap, &got, &id, kChan) ? (int)got
                                                                                                                      : 0;
}
static int Members(u64* id, int cap) {  // los demas jugadores de la sala
    u32 d = ((u32(__cdecl*)())0x47CC70)() + 0x1EBF0, me = Rd(d + 0x4C8);
    u64 self = me && me != 0xFFFFFFFF && Ok(me + 0x70, 8) ? *(u64*)(me + 0x70) : 0;
    int n = 0;
    for (u32 e = d + 0x48, k = 0; k < 8 && n < cap; ++k, e += 0x90)
        if (*(WORD*)(e + 2) == 2 && *(u32*)(e + 0x28) & 0x1000) {
            u64 x = *(u64*)(e + 0x70);
            if (x >> 32 && x != self) id[n++] = x;
        }
    return n;
}
static void NetAccept(u64 id) {
    u32 s = Steam();
    if (s) ((bool(__fastcall*)(u32, u32, u32, u32))(*(u32**)s)[3])(s, 0, (u32)id, (u32)(id >> 32));
}
static u32 NetKey() {
    u32 d = ((u32(__cdecl*)())0x47CC70)();
    return (u32) * (u8*)(d + 0x1EBA8) << 16 | *(WORD*)(d + 0x1EBB0);
}
static u32 NetFrame() { return NetKey() & 0xFFFF; }
static WORD* NetCount(int side) {
    u32 d = ((u32(__cdecl*)())0x47CC70)();
    return (WORD*)(d + 0x2998 + (0xE100 + *(u8*)(d + 0x1EBA8) * 2 + side) * 2);
}
static WORD ReadLocalNet() {  // como en 5C2455: en algunos momentos el juego pone el control en reposo
    if (((int(__cdecl*)())0x5BF9F0)()) return 5;
    u32 c = ((u32(__fastcall*)(u32, u32, u32))0x496050)(*(u32*)0xAA84BC, 0, *(u32*)(Gm() + 0x89C));
    return c ? (WORD)((u32(__fastcall*)(u32))0x4711B0)(c) | (g_rawIn & 0x2000) : 5;
}
static u32 Recorder() { return ((u32(__cdecl*)())0x5C2700)(); }  // repeticion que graba el juego
