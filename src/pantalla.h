// CPEX Rollback: rollback para BlazBlue Chronophantasma Extend (Steam). GPL-3.0, ver LICENSE.
// Ping y rollback debajo del reloj. Solo dibuja sobre la imagen ya terminada: no lee ni cambia la pelea.
#pragma once

#include <d3d9.h>
static char g_osdText[64];
static volatile DWORD g_osdT;
static volatile LONG g_osdFrames, g_osdFail, g_osdCalls;
static DWORD g_osdWait;
static bool g_osdHooked;
typedef HRESULT(__stdcall* Present9_t)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*);
static Present9_t g_present9;
typedef HRESULT(__stdcall* SwapPresent_t)(IDirect3DSwapChain9*, const RECT*, const RECT*, HWND, const RGNDATA*, DWORD);
static SwapPresent_t g_swapPresent;
typedef HRESULT(__stdcall* CreateDev_t)(IDirect3D9*, UINT, D3DDEVTYPE, HWND, DWORD, D3DPRESENT_PARAMETERS*, IDirect3DDevice9**);
static CreateDev_t g_createDev;
typedef IDirect3D9*(WINAPI* Create9_t)(UINT);
static Create9_t g_create9;
static bool OsdSlot(void* obj, int i, void* fn, void** old) {
    void** v = *(void***)obj;
    if (v[i] == fn) return false;
    DWORD p;
    if (!VirtualProtect(v + i, 4, PAGE_EXECUTE_READWRITE, &p)) return false;
    *old = v[i];
    v[i] = fn;
    VirtualProtect(v + i, 4, p, &p);
    return true;
}
// Engancha el comienzo de la funcion (vale para cualquier pantalla del juego). Si Steam ya puso su salto, se conserva y se llama
// despues.
static int OsdLen(const u8* p) {
    switch (p[0]) {
        case 0x50:
        case 0x51:
        case 0x52:
        case 0x53:
        case 0x55:
        case 0x56:
        case 0x57:
        case 0x90:
            return 1;
        case 0x6A:
            return 2;
        case 0x68:
        case 0xB8:
            return 5;
        case 0x83:
            return p[1] >= 0xC0 ? 3 : 0;
        case 0x81:
            return p[1] >= 0xC0 ? 6 : 0;
        case 0x33:
        case 0x31:
            return p[1] >= 0xC0 ? 2 : 0;
        case 0x89:
        case 0x8B:
        case 0x8D: {
            int m = p[1] >> 6, r = p[1] & 7;
            if (m == 3) return 2;
            int n = 2 + (r == 4);
            if (m == 0) return r == 5 || (r == 4 && (p[2] & 7) == 5) ? n + 4 : n;
            return n + (m == 1 ? 1 : 4);
        }
        case 0xFF:
            return (p[1] & 0xC7) == 0x41 || (p[1] & 0xC7) == 0x45 ? 3 : 0;
    }
    return 0;
}
static bool OsdInline(u8* f, void* fn, void** old, const char* nm) {
    char h[40];
    int l = 0;
    for (int i = 0; i < 12; ++i) l += snprintf(h + l, sizeof h - l, "%02X ", f[i]);
    const char* how = "directo";
    u32 orig = 0;
    if (f[0] == 0xE9) {
        orig = (u32)f + 5 + *(u32*)(f + 1);
        how = "detras de otro enganche";
        if (orig == (u32)fn) return true;
    } else {
        int n = 0;
        while (n < 5) {
            int k = OsdLen(f + n);
            if (!k) {
                Log("PANTALLA: %s empieza de otra forma: %s", nm, h);
                return false;
            }
            n += k;
        }
        u8* t = (u8*)VirtualAlloc(nullptr, 64, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (!t) return false;
        memcpy(t, f, n);
        t[n] = 0xE9;
        *(u32*)(t + n + 1) = (u32)f + n - ((u32)t + n + 5);
        orig = (u32)t;
    }
    *old = (void*)orig;
    DWORD p;
    if (!VirtualProtect(f, 8, PAGE_EXECUTE_READWRITE, &p)) return false;
    LONGLONG a, b;
    memcpy(&a, f, 8);
    b = a;
    ((u8*)&b)[0] = 0xE9;
    u32 rel = (u32)fn - ((u32)f + 5);
    memcpy((u8*)&b + 1, &rel, 4);
    bool ok = InterlockedCompareExchange64((LONGLONG volatile*)f, b, a) == a;
    VirtualProtect(f, 8, p, &p);
    FlushInstructionCache(GetCurrentProcess(), f, 8);
    Log("PANTALLA: %s %s (%s) %s", nm, ok ? "ok" : "ocupado", how, h);
    return ok;
}
struct Osd {
    IDirect3DDevice9* dev;
    IDirect3DTexture9* tex;
    int w, h, tw, th, px;
    char text[64];
};
static Osd g_osd;
static bool OsdText(IDirect3DDevice9* d, const char* s,
                    int px) {  // el texto se pinta con Windows en una textura, con borde negro
    Osd& o = g_osd;
    if (o.dev == d && o.tex && o.px == px && !strcmp(o.text, s)) return true;
    int tw = 256, th = 32;
    while (tw < px * 18) tw *= 2;
    while (th < px * 2) th *= 2;
    if (o.dev != d || !o.tex || o.tw != tw || o.th != th) {
        if (o.tex && o.dev == d) o.tex->Release();
        o.tex = nullptr;
        o.dev = d;
        o.tw = tw;
        o.th = th;
        if (FAILED(d->CreateTexture(tw, th, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &o.tex, nullptr)) &&
            FAILED(d->CreateTexture(tw, th, 1, D3DUSAGE_DYNAMIC, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &o.tex, nullptr))) {
            o.tex = nullptr;
            return false;
        }
    }
    BITMAPINFO bi;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = tw;
    bi.bmiHeader.biHeight = -th;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HDC dc = CreateCompatibleDC(nullptr);
    HBITMAP bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bm) {
        DeleteDC(dc);
        return false;
    }
    HFONT f = CreateFontA(-px, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_TT_PRECIS, 0, ANTIALIASED_QUALITY, 0, "Segoe UI");
    HGDIOBJ ob = SelectObject(dc, bm), of = SelectObject(dc, f);
    memset(bits, 0, tw * th * 4);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, 0xFFFFFF);
    int e = std::max(1, px / 10);
    SIZE z = {0, 0};
    GetTextExtentPoint32A(dc, s, strlen(s), &z);
    TextOutA(dc, e + 1, e, s, strlen(s));
    GdiFlush();
    D3DLOCKED_RECT lr;
    bool ok = SUCCEEDED(o.tex->LockRect(0, &lr, nullptr, 0));
    if (ok) {
        const u32* in = (const u32*)bits;
        auto at = [&](int x, int y) { return x < 0 || y < 0 || x >= tw || y >= th ? 0 : (int)(in[y * tw + x] >> 8 & 255); };
        for (int y = 0; y < th; ++y) {
            u32* out = (u32*)((char*)lr.pBits + y * lr.Pitch);
            for (int x = 0; x < tw; ++x) {
                int a = at(x, y), b = a;
                if (x < z.cx + 3 * e + 2 && y < z.cy + 2 * e)
                    for (int j = -e; j <= e; ++j)
                        for (int i = -e; i <= e; ++i) b = std::max(b, at(x + i, y + j));
                int c = b ? a * 255 / b : 0;
                out[x] = (u32)b << 24 | c << 16 | c << 8 | c;
            }
        }
        o.tex->UnlockRect(0);
    }
    SelectObject(dc, of);
    SelectObject(dc, ob);
    DeleteObject(f);
    DeleteObject(bm);
    DeleteDC(dc);
    if (!ok) return false;
    o.w = std::min(tw, (int)z.cx + 2 * e + 2);
    o.h = std::min(th, (int)z.cy + 2 * e);
    o.px = px;
    strcpy(o.text, s);
    return true;
}
static void OsdDraw(IDirect3DDevice9* d) {
    if (InterlockedIncrement(&g_osdCalls) == 1) Log("PANTALLA: el juego ya pasa por aqui");
    DWORD now = GetTickCount();
    if (!g_osdT || now - g_osdT > 300 || (g_osdFail > 20 && now - g_osdWait < 1000)) return;
    g_osdWait = now;
    char s[64];
    memcpy(s, g_osdText, sizeof s);
    s[63] = 0;
    if (!s[0]) return;
    const char* st = "pantalla no disponible";
    HRESULT hr = d->TestCooperativeLevel();
    if (hr != D3D_OK) {
        if (InterlockedIncrement(&g_osdFail) <= 3) Log("PANTALLA: %s (%08lX)", st, hr);
        return;
    }
    IDirect3DSurface9 *bb = nullptr, *rt = nullptr, *ds = nullptr;
    IDirect3DStateBlock9* sb = nullptr;
    D3DSURFACE_DESC q;
    bool ok = false;
    memset(&q, 0, sizeof q);
    st = "imagen final";
    if (SUCCEEDED(hr = d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &bb)) && SUCCEEDED(hr = bb->GetDesc(&q)) &&
        (st = "copia de estados", SUCCEEDED(hr = d->CreateStateBlock(D3DSBT_ALL, &sb)))) {
        float W = q.Width, H = q.Height, gh = std::min(H, W * 9 / 16), top = (H - gh) / 2;
        int px = std::max(11, (int)(gh * 0.025f + 0.5f));
        sb->Capture();
        d->GetRenderTarget(0, &rt);
        d->GetDepthStencilSurface(&ds);
        st = "textura";
        hr = E_FAIL;
        if (OsdText(d, s, px) && (st = "destino", SUCCEEDED(hr = d->SetRenderTarget(0, bb)))) {
            d->SetDepthStencilSurface(nullptr);
            bool sc = SUCCEEDED(d->BeginScene());
            D3DVIEWPORT9 vp = {0, 0, q.Width, q.Height, 0, 1};
            d->SetViewport(&vp);
            d->SetVertexShader(nullptr);
            d->SetPixelShader(nullptr);
            d->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
            d->SetTexture(0, g_osd.tex);
            static const DWORD rs[][2] = {{D3DRS_ZENABLE, 0},
                                          {D3DRS_ZWRITEENABLE, 0},
                                          {D3DRS_ALPHATESTENABLE, 0},
                                          {D3DRS_ALPHABLENDENABLE, 1},
                                          {D3DRS_SEPARATEALPHABLENDENABLE, 0},
                                          {D3DRS_BLENDOP, D3DBLENDOP_ADD},
                                          {D3DRS_SRCBLEND, D3DBLEND_SRCALPHA},
                                          {D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA},
                                          {D3DRS_CULLMODE, D3DCULL_NONE},
                                          {D3DRS_LIGHTING, 0},
                                          {D3DRS_FOGENABLE, 0},
                                          {D3DRS_STENCILENABLE, 0},
                                          {D3DRS_SCISSORTESTENABLE, 0},
                                          {D3DRS_FILLMODE, D3DFILL_SOLID},
                                          {D3DRS_SHADEMODE, D3DSHADE_GOURAUD},
                                          {D3DRS_COLORWRITEENABLE, 7},
                                          {D3DRS_SRGBWRITEENABLE, 0},
                                          {D3DRS_CLIPPING, 1},
                                          {D3DRS_CLIPPLANEENABLE, 0},
                                          {D3DRS_TEXTUREFACTOR, 0xFFFFFFFF},
                                          {D3DRS_WRAP0, 0}};
            for (auto& r : rs) d->SetRenderState((D3DRENDERSTATETYPE)r[0], r[1]);
            static const DWORD ts[][2] = {
                {D3DTSS_COLOROP, D3DTOP_MODULATE}, {D3DTSS_COLORARG1, D3DTA_TEXTURE}, {D3DTSS_COLORARG2, D3DTA_DIFFUSE},
                {D3DTSS_ALPHAOP, D3DTOP_MODULATE}, {D3DTSS_ALPHAARG1, D3DTA_TEXTURE}, {D3DTSS_ALPHAARG2, D3DTA_DIFFUSE},
                {D3DTSS_TEXCOORDINDEX, 0},         {D3DTSS_TEXTURETRANSFORMFLAGS, 0}, {D3DTSS_RESULTARG, D3DTA_CURRENT}};
            for (auto& t : ts) d->SetTextureStageState(0, (D3DTEXTURESTAGESTATETYPE)t[0], t[1]);
            d->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
            d->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);
            static const DWORD ss[][2] = {{D3DSAMP_MINFILTER, D3DTEXF_POINT},    {D3DSAMP_MAGFILTER, D3DTEXF_POINT},
                                          {D3DSAMP_MIPFILTER, D3DTEXF_NONE},     {D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP},
                                          {D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP}, {D3DSAMP_SRGBTEXTURE, 0}};
            for (auto& t : ss) d->SetSamplerState(0, (D3DSAMPLERSTATETYPE)t[0], t[1]);
            float x0 = (float)(int)((W - g_osd.w) / 2) - 0.5f, y0 = (float)(int)(top + gh * 0.196f) - 0.5f, x1 = x0 + g_osd.w,
                  y1 = y0 + g_osd.h, u = (float)g_osd.w / g_osd.tw, v = (float)g_osd.h / g_osd.th;
            const DWORD c = 0xF0FFFFFF;
            struct V {
                float x, y, z, w;
                DWORD c;
                float u, v;
            } q4[4] = {{x0, y0, 0, 1, c, 0, 0}, {x1, y0, 0, 1, c, u, 0}, {x0, y1, 0, 1, c, 0, v}, {x1, y1, 0, 1, c, u, v}};
            st = "dibujo";
            ok = SUCCEEDED(hr = d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q4, sizeof(V)));
            if (sc) d->EndScene();
        }
        if (rt) d->SetRenderTarget(0, rt);
        d->SetDepthStencilSurface(ds);
        sb->Apply();
    }
    if (sb) sb->Release();
    if (rt) rt->Release();
    if (ds) ds->Release();
    if (bb) bb->Release();
    if (!ok) {
        if (InterlockedIncrement(&g_osdFail) <= 3)
            Log("PANTALLA: fallo en %s (%08lX), imagen %ux%u formato %d muestras %d", st, hr, q.Width, q.Height, (int)q.Format,
                (int)q.MultiSampleType);
    } else if (InterlockedIncrement(&g_osdFrames) == 1)
        Log("PANTALLA: datos dibujados (%ux%u)", q.Width, q.Height);
}
static bool g_osdIn;
static HRESULT __stdcall OsdPresent(IDirect3DDevice9* d, const RECT* a, const RECT* b, HWND w, const RGNDATA* r) {
    bool in = g_osdIn;
    if (!in) {
        g_osdIn = true;
        OsdDraw(d);
    }
    HRESULT h = g_present9(d, a, b, w, r);
    if (!in) g_osdIn = false;
    return h;
}
static HRESULT __stdcall OsdSwap(IDirect3DSwapChain9* c, const RECT* a, const RECT* b, HWND w, const RGNDATA* r, DWORD f) {
    bool in = g_osdIn;
    if (!in) {
        g_osdIn = true;
        IDirect3DDevice9* d;
        if (SUCCEEDED(c->GetDevice(&d))) {
            OsdDraw(d);
            d->Release();
        }
    }
    HRESULT h = g_swapPresent(c, a, b, w, r, f);
    if (!in) g_osdIn = false;
    return h;
}
static void OsdHook(IDirect3DDevice9* d, const char* how) {
    if (g_osdHooked) return;
    Log("PANTALLA: %s", how);
    g_osdHooked = OsdInline((*(u8***)d)[17], (void*)OsdPresent, (void**)&g_present9, "Present");
    IDirect3DSwapChain9* c = nullptr;
    if (SUCCEEDED(d->GetSwapChain(0, &c)) && c) {
        g_osdHooked |= OsdInline((*(u8***)c)[3], (void*)OsdSwap, (void**)&g_swapPresent, "Present de la cadena");
        c->Release();
    }
}
static HRESULT __stdcall OsdCreateDev(IDirect3D9* o, UINT a, D3DDEVTYPE t, HWND w, DWORD f, D3DPRESENT_PARAMETERS* p,
                                      IDirect3DDevice9** d) {
    HRESULT h = g_createDev(o, a, t, w, f, p, d);
    if (SUCCEEDED(h) && d && *d) OsdHook(*d, "creada por el juego");
    return h;
}
static IDirect3D9* WINAPI OsdCreate9(UINT v) {
    IDirect3D9* o = g_create9(v);
    if (o && !g_createDev) OsdSlot(o, 16, (void*)OsdCreateDev, (void**)&g_createDev);
    return o;
}
static void OsdInstall() {  // si el juego aun no ha creado la pantalla, enterarse cuando la cree
    HMODULE m = GetModuleHandleA("d3d9.dll");
    g_create9 = m ? (Create9_t)(void*)GetProcAddress(m, "Direct3DCreate9") : nullptr;
    if (!g_create9) {
        Log("PANTALLA: d3d9 aun no esta cargado");
        return;
    }
    char* b = (char*)GetModuleHandleA(nullptr);
    auto* nt = (IMAGE_NT_HEADERS*)(b + ((IMAGE_DOS_HEADER*)b)->e_lfanew);
    auto* s = IMAGE_FIRST_SECTION(nt);
    int n = 0;
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        if (memcmp(s[i].Name, ".rdata", 6) && memcmp(s[i].Name, ".idata", 6)) continue;
        for (u32 k = 0; k + 4 <= s[i].Misc.VirtualSize; k += 4) {
            void** p = (void**)(b + s[i].VirtualAddress + k);
            if (*p != (void*)g_create9) continue;
            DWORD o;
            if (VirtualProtect(p, 4, PAGE_READWRITE, &o)) {
                *p = (void*)OsdCreate9;
                VirtualProtect(p, 4, o, &o);
                ++n;
            }
        }
    }
    Log("PANTALLA: %d entradas de Direct3D", n);
}
static void
OsdFind() {  // si el juego ya la habia creado: con una pantalla propia, invisible, se sabe donde esta la funcion comun
    if (!g_create9) {
        HMODULE m = GetModuleHandleA("d3d9.dll");
        if (m) g_create9 = (Create9_t)(void*)GetProcAddress(m, "Direct3DCreate9");
    }
    if (g_osdHooked || !g_create9 || g_createDev) return;
    HWND w = CreateWindowExA(0, "STATIC", "", WS_POPUP, 0, 0, 16, 16, nullptr, nullptr, g_self, nullptr);
    IDirect3D9* o = g_create9(D3D_SDK_VERSION);
    HRESULT h = E_FAIL;
    IDirect3DDevice9* d = nullptr;
    if (o && w) {
        D3DPRESENT_PARAMETERS p;
        memset(&p, 0, sizeof p);
        p.Windowed = TRUE;
        p.SwapEffect = D3DSWAPEFFECT_DISCARD;
        p.hDeviceWindow = w;
        p.BackBufferFormat = D3DFMT_UNKNOWN;
        h = o->CreateDevice(0, D3DDEVTYPE_HAL, w,
                            D3DCREATE_SOFTWARE_VERTEXPROCESSING | D3DCREATE_FPU_PRESERVE | D3DCREATE_MULTITHREADED, &p, &d);
        if (SUCCEEDED(h) && d) {
            OsdHook(d, "ya creada; se busca la funcion comun");
            d->Release();
        }
    }
    if (o) o->Release();
    if (w) DestroyWindow(w);
    if (FAILED(h)) Log("PANTALLA: sin referencia (%08lX)", h);
}
static int g_osdRb;
static DWORD g_osdRbT, g_osdUp;
static void OsdRollback(int d) {
    DWORD t = GetTickCount();
    if (d >= g_osdRb || t - g_osdRbT > 1000) {
        g_osdRb = d;
        g_osdRbT = t;
    }
}                                              // se ve el mayor del ultimo segundo
static void OsdShow(double ping, int phase) {  // una vez por frame mientras hay rollback y el reloj esta en pantalla
    if (phase < 2 || phase > 4) {
        g_osdT = 0;
        return;
    }
    DWORD t = GetTickCount();
    if (t - g_osdRbT > 1000) g_osdRb = 0;
    static int shown = -1;
    if (!g_osdT || t - g_osdUp >= 500 || g_osdRb > shown) {
        g_osdUp = t;
        shown = g_osdRb;
        char b[64];
        if (ping >= 0)
            snprintf(b, sizeof b, "%.0f ms  |  Rollback %d", ping, g_osdRb);
        else
            snprintf(b, sizeof b, "-- ms  |  Rollback %d", g_osdRb);
        if (strcmp(b, g_osdText)) strcpy(g_osdText, b);
    }
    g_osdT = t ? t : 1;
}
