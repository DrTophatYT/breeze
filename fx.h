// The visual add-ons on Windows. Included by breeze.cpp. Nothing is loaded into other programs.
// Each effect owns its windows and memory only while it is on or showing, and stepFx() draws only while something moves.
#pragma once

static bool fxBusy, calmSys;
static void fxWake() { fxBusy = true; }
static void readCalm() { BOOL a = TRUE; SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &a, 0); calmSys = !a; }
static bool ease(float& x, float to, float speed, float dt, float eps) {  // true while moving
    if (x == to) return false;
    x += (to - x) * (1 - expf(-speed * dt));
    if (calmSys || fabsf(to - x) < eps) { x = to; return false; }
    return true;
}
static bool toward(float& x, float to, float step) { if (calmSys) x = to; x = x < to ? fminf(to, x + step) : fmaxf(to, x - step); return x != to; }
static bool isDesktop(HWND h) { wchar_t c[32] = L""; GetClassNameW(h, c, 32); return same(c, L"Progman") || same(c, L"WorkerW"); }
static HWND rootOwner(HWND h) { HWND r = GetAncestor(h, GA_ROOTOWNER); return r ? r : h; }

// --- Wallpaper color --------------------------------------------------------
static uint32_t wallRGB = 0x808080; static wchar_t wallPath[MAX_PATH]; static bool wallKnown; static int wallTries;
static bool readWallpaper(bool force) {  // true if the color changed
    wchar_t p[MAX_PATH] = L"";
    SystemParametersInfoW(SPI_GETDESKWALLPAPER, MAX_PATH, p, 0);
    if (!force && wallKnown && same(p, wallPath)) return false;
    lstrcpyW(wallPath, p); wallKnown = true;
    COLORREF d = GetSysColor(COLOR_DESKTOP);
    uint32_t rgb = GetRValue(d) << 16 | GetGValue(d) << 8 | GetBValue(d);
    static bool com; if (!com) com = SUCCEEDED(CoInitializeEx(0, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE));  // stays, so the next wallpaper is read quickly
    IShellItemImageFactory* f = 0; HBITMAP b = 0;
    if (p[0] && SUCCEEDED(SHCreateItemFromParsingName(p, 0, IID_IShellItemImageFactory, (void**)&f))) {
        SIZE s = {64, 64};
        if (FAILED(f->GetImage(s, SIIGBF_THUMBNAILONLY, &b))) b = 0;
        f->Release();
    }
    BITMAP bm = {};
    if (b && GetObjectW(b, sizeof bm, &bm) && bm.bmWidth > 0 && bm.bmHeight > 0 && bm.bmWidth <= 256 && bm.bmHeight <= 256) {
        int n = bm.bmWidth * bm.bmHeight;
        uint32_t* px = (uint32_t*)HeapAlloc(GetProcessHeap(), 0, n * 4);
        BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), bm.bmWidth, -bm.bmHeight, 1, 32, BI_RGB}};
        HDC dc = GetDC(0);
        if (px && GetDIBits(dc, b, 0, bm.bmHeight, px, &bi, DIB_RGB_COLORS)) { for (int i = 0; i < n; i++) px[i] |= 0xff000000; rgb = pickColor(px, n); }
        ReleaseDC(0, dc);
        if (px) HeapFree(GetProcessHeap(), 0, px);
    }
    if (b) DeleteObject(b);
    if (rgb == wallRGB) return false;
    wallRGB = rgb; return true;
}

// --- Glass: fades to a new tint ---------------------------------------------
struct AccentPolicy { int state, flags; DWORD color; int anim; };
struct CompAttr { int attr; void* data; SIZE_T size; };
// The glass kinds: frosted, blurred, clear, solid. Windows 11 draws its plain blur (state 3) almost black, so both of the first two are
// acrylic (state 4), which also turns into a solid color when Windows has transparency off. Flag 2 gives the denser, darker, frosted kind.
static void setAccent(HWND w, int kind, uint32_t rgb, float alpha) {
    static const int st[4] = {4, 4, 2, 1};
    typedef BOOL(WINAPI * Fn)(HWND, CompAttr*);
    static Fn fn = (Fn)(void*)GetProcAddress(GetModuleHandleW(L"user32.dll"), "SetWindowCompositionAttribute");
    DWORD a = (DWORD)iround(clampf(alpha, 0, 1) * 255);
    if (a < 1) a = 1;  // acrylic without any tint is not drawn
    AccentPolicy p = {st[kind], kind == 1 ? 0 : 2, a << 24 | (rgb & 255) << 16 | (rgb & 0xff00) | (rgb >> 16 & 255), 0};
    CompAttr d = {19, &p, sizeof p};
    if (fn) fn(w, &d);
}
static float tintNow[4] = {-1}, tintTo[4];  // r, g, b, a
static void sendGlass() {
    setAccent(hGlass, C(GLASS), (uint32_t)iround(tintNow[0]) << 16 | (uint32_t)iround(tintNow[1]) << 8 | (uint32_t)iround(tintNow[2]), tintNow[3]);
}
static void applyGlass() {
    uint32_t rgb = light ? 0xf3f3f3 : 0x202020; float a = C(GLASS) == 3 ? 1 : C(TINT) / 100.f;
    if (C(WALL)) {
        if (!wallKnown) readWallpaper(true);
        float k = C(WALLA) / 100.f;
        rgb = lerpc(rgb, glassTint(wallRGB, light), .35f + .65f * k);
        a = clampf(a + .45f * k, 0, C(GLASS) == 3 ? 1 : .92f);
    }
    float t[4] = {(float)(rgb >> 16 & 255), (float)(rgb >> 8 & 255), (float)(rgb & 255), a};
    bool first = tintNow[0] < 0; for (int i = 0; i < 4; i++) { tintTo[i] = t[i]; if (first) tintNow[i] = t[i]; }
    sendGlass(); fxWake();
}
static bool stepGlass(float dt) {
    bool m = false, was = false;
    for (int i = 0; i < 4; i++) { was |= tintNow[i] != tintTo[i]; m |= ease(tintNow[i], tintTo[i], 7, dt, i < 3 ? .5f : .002f); }
    if (was) sendGlass();
    return m;
}

// --- Edge light: a small click-through window that follows the pointer ------
static struct { HWND w; HDC dc; HBITMAP b; int cw, ch; float x, a; } E;
static void edgeFree() { if (E.dc) DeleteDC(E.dc); if (E.b) DeleteObject(E.b); if (E.w) DestroyWindow(E.w); E = {}; }
static void edgeMake() {
    float keepX = E.x; edgeFree(); E.x = keepX;
    if (!C(EDGE)) return;
    E.w = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, APP L"Flate", 0, WS_POPUP, 0, 0, 1, 1, hGlass, 0, hInst, 0);
    E.cw = S((float)C(EDGEW)); E.ch = S(16);
    BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), E.cw, -E.ch, 1, 32, BI_RGB}};
    uint32_t* px = 0; E.dc = CreateCompatibleDC(0); E.b = CreateDIBSection(0, &bi, DIB_RGB_COLORS, (void**)&px, 0, 0);
    if (!E.w || !E.dc || !E.b) { edgeFree(); return; }
    SelectObject(E.dc, E.b);
    uint32_t rgb = light ? 0x14776d : 0xffffff; int line = S(1.5f) < 1 ? 1 : S(1.5f);
    for (int y = 0; y < E.ch; y++) for (int x = 0; x < E.cw; x++) {
        float u = fabsf((x + .5f) / E.cw * 2 - 1), g = (cosf(u * 3.14159265f) + 1) / 2, v = y < line ? 1 : .22f * expf(-(y - line) / (E.ch * .3f)) * (1 - (float)y / E.ch);
        px[y * E.cw + x] = premul(rgb, y < line ? g : g * g * v);
    }
}
static bool stepEdge(float dt) {
    if (!E.w) return false;
    float to = inside && dockVisible() && !menuOpen ? C(EDGEA) / 100.f : 0, x = scrX + (scrW - winW) / 2 + mouseX;
    if (E.a <= 0 && to > 0) E.x = x;
    if (E.a <= 0 && to <= 0) return false;
    bool m = ease(E.a, to, to > 0 ? 14 : 8, dt, .004f); m |= ease(E.x, x, 20, dt, .3f);
    if (E.a <= 0) { ShowWindow(E.w, SW_HIDE); return false; }
    // Never past the ends of the bar, so it cannot show on a screen next to this one.
    int rad = S(C(ROUND)) * 3 / 4, l = iround(E.x - E.cw / 2.f), a = l < scrX + rad ? scrX + rad - l : 0, b = l + E.cw > scrX + scrW - rad ? l + E.cw - scrX - scrW + rad : 0;
    POINT p = {l + a, scrY}, z = {a, 0}; SIZE s = {E.cw - a - b, E.ch}; BLENDFUNCTION f = {AC_SRC_OVER, 0, (BYTE)iround(E.a * 255), AC_SRC_ALPHA};
    if (s.cx > 0) UpdateLayeredWindow(E.w, 0, &p, &s, E.dc, &z, 0, &f, ULW_ALPHA);
    if (!IsWindowVisible(E.w)) SetWindowPos(E.w, hIcons, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);  // just below the icons, so they pass over the light
    return m;
}

// --- Cards with live windows: Live previews and App switcher ----------------
static const int MAXD = 24;
struct Deck {
    HWND wnd, w[MAXD]; HTHUMBNAIL th[MAXD]; Cell c[MAXD]; float asp[MAXD]; bool flat[MAXD];  // flat: no picture, so the icon is drawn
    int n, sel, hot; bool on, open, shut, back;  // back: fading out only because the pointer left, so it may return
   
    float x, y, W, H, X, Y, op, sx, sy, sw, sh;  // position and size (small: target, capital: now), opacity, highlight
    HDC dc; HBITMAP b; Canvas cv; uint32_t* text;
};
static Deck P, Q;  // preview, switcher
static int headOf() { return S(26); }
static void deckDrop(Deck& d) {
    for (int i = 0; i < d.n; i++) if (d.th[i]) { DwmUnregisterThumbnail(d.th[i]); d.th[i] = 0; }
    if (d.dc) DeleteDC(d.dc);
    if (d.b) DeleteObject(d.b);
    if (d.text) HeapFree(GetProcessHeap(), 0, d.text);
    d.dc = 0; d.b = 0; d.text = 0; d.cv = Canvas{0, 0, 0};
}
static void deckKill(Deck& d) { deckDrop(d); if (d.wnd) DestroyWindow(d.wnd); d = Deck{}; }
static void deckText(Deck& d) {  // titles and icons, drawn once
    Canvas t = {d.text, d.cv.w, d.cv.h};
    ZeroMemory(d.text, (SIZE_T)t.w * t.h * 4);
    uint32_t ink = light ? 0x1b1b1b : 0xf2f2f2; int hd = headOf(), ic = S(16);
    for (int i = 0; i < d.n; i++) {
        Cell& c = d.c[i]; int x = iround(c.x), y = iround(c.y) - hd; float tx = (float)x;
        Item* it = findWin(d.w[i]);
        if (it && it->bmp) { blit(t, it->bmp, iconSrc, (float)x, y + (hd - ic) / 2.f, (float)ic); tx += ic + S(7); }
        wchar_t s[120] = L""; InternalGetWindowText(d.w[i], s, 120);
        RECT r = {iround(tx), y, iround(c.x + c.w) - (&d == &P ? S(22) : 0), y + hd};
        if (r.right > r.left + 8) drawText(t, d.dc, s, r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS, L"Segoe UI", S(12), ink);
        if (d.flat[i]) {
            fillRound(t, c.x, c.y, c.x + c.w, c.y + c.h, (float)S(6), light ? 0xffffff : 0x000000, .18f);
            float z = fminf(S(44), c.h * .6f); if (it && it->bmp) blit(t, it->bmp, iconSrc, c.x + (c.w - z) / 2, c.y + (c.h - z) / 2, z);
        }
    }
}
static void deckDraw(Deck& d, HDC to) {
    if (!d.cv.px) return;
    Canvas& c = d.cv; int n = c.w * c.h;
    ZeroMemory(c.px, (SIZE_T)n * 4);
    for (int y = 0, half = c.h / 2; y < half; y++) {  // light falling on the upper half of the glass
        float q = 1 - (float)y / half; uint32_t p = premul(0xffffff, (light ? .3f : .11f) * q * q);
        for (int x = 0; x < c.w; x++) c.px[y * c.w + x] = p;
    }
    float a = d.op * (d.sw > 1 ? 1 : 0);
    if (a > 0) {
        fillRound(c, d.sx, d.sy, d.sx + d.sw, d.sy + d.sh, (float)S(6), 0xffffff, (light ? .5f : .13f) * a);
        rimRound(c, d.sx, d.sy, d.sx + d.sw, d.sy + d.sh, (float)S(6), S(100) / 100.f, 0xffffff, (light ? .9f : .34f) * a, (light ? .4f : .06f) * a);
        if (&d == &Q) { float t = S(2); fillRound(c, d.sx + d.sw * .5f - S(16), d.sy + d.sh - t * 1.5f, d.sx + d.sw * .5f + S(16), d.sy + d.sh - t * .5f, t / 2, light ? 0x14776d : 0x86dccb, a); }
    }
    for (int i = 0; i < d.n; i++) {  // a thin edge around every picture
        Cell f = d.flat[i] ? d.c[i] : deckFit(d.c[i], d.asp[i]); float w = S(100) / 100.f;
        rimRound(c, f.x - w, f.y - w, f.x + f.w + w, f.y + f.h + w, w * 2, w, light ? 0x000000 : 0xffffff, (light ? .16f : .3f) * d.op, (light ? .1f : .12f) * d.op);
    }
    uint32_t k = (uint32_t)(clampf(d.op, 0, 1) * 256);
    for (int i = 0; i < n; i++) if (d.text[i]) c.px[i] = over(c.px[i], k > 255 ? d.text[i] : mix(0, d.text[i], k));
    if (&d == &P && d.hot >= 0 && d.hot < d.n) {  // close button on the window under the pointer
        Cell& h = d.c[d.hot]; float m = S(35) / 10.f, cx = h.x + h.w - S(9), cy = h.y - headOf() / 2.f, R = (float)S(9);
        fillRound(c, cx - R, cy - R, cx + R, cy + R, R, light ? 0x000000 : 0xffffff, light ? .1f : .2f);
        float q[] = {cx - m, cy - m, cx + m, cy + m}, r[] = {cx + m, cy - m, cx - m, cy + m}; uint32_t ink = light ? 0x1b1b1b : 0xf2f2f2;
        pStroke(c, q, 2, S(100) / 100.f * 1.3f, ink); pStroke(c, r, 2, S(100) / 100.f * 1.3f, ink);
    }
    rimRound(c, 0, 0, (float)c.w, (float)c.h, (float)S(8), S(120) / 100.f, 0xffffff, light ? .95f : .5f, light ? .4f : .14f);
    GdiFlush();
    BitBlt(to, 0, 0, c.w, c.h, d.dc, 0, 0, SRCCOPY);
}
static void deckThumbs(Deck& d) {
    for (int i = 0; i < d.n; i++) if (d.th[i]) {
        Cell f = deckFit(d.c[i], d.asp[i]);
        DWM_THUMBNAIL_PROPERTIES p = {};
        p.dwFlags = DWM_TNP_RECTDESTINATION | DWM_TNP_VISIBLE | DWM_TNP_OPACITY;
        p.rcDestination = RECT{iround(f.x), iround(f.y), iround(f.x + f.w), iround(f.y + f.h)};
        p.fVisible = !d.flat[i]; p.opacity = (BYTE)iround(clampf(d.op, 0, 1) * 255);
        DwmUpdateThumbnailProperties(d.th[i], &p);
    }
}
static int deckHit(Deck& d, float x, float y) {
    float m = S(6);
    for (int i = 0; i < d.n; i++) { Cell& c = d.c[i]; if (x >= c.x - m && x < c.x + c.w + m && y >= c.y - headOf() && y < c.y + c.h + m) return i; }
    return -1;
}
static LRESULT CALLBACK deckProc(HWND, UINT, WPARAM, LPARAM);
static bool deckOpen(Deck& d, const HWND* list, int n, float size, float maxW, float maxH) {
    if (n > MAXD) n = MAXD;
    if (n < 1) return false;
    deckDrop(d);
    if (!d.wnd) {
        d.wnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_TOPMOST | WS_EX_NOACTIVATE, APP L"Kort", 0, WS_POPUP, 0, 0, 1, 1, hGlass, 0, hInst, 0);
        if (!d.wnd) return false;
        DWORD round = 2, off = 1, none = 0xfffffffe;
        DwmSetWindowAttribute(d.wnd, 34, &none, sizeof none);  // the card draws its own light edge
        DwmSetWindowAttribute(d.wnd, 33, &round, sizeof round);
        DwmSetWindowAttribute(d.wnd, DWMWA_TRANSITIONS_FORCEDISABLED, &off, sizeof off);
        d.op = 0; d.open = false;
    }
    d.n = n; d.hot = -1; d.on = true; d.shut = d.back = false;
    for (int i = 0; i < n; i++) {
        d.w[i] = list[i]; d.th[i] = 0; d.asp[i] = 1.6f; d.flat[i] = true;
        SIZE s = {};
        if (SUCCEEDED(DwmRegisterThumbnail(d.wnd, list[i], &d.th[i])) && SUCCEEDED(DwmQueryThumbnailSourceSize(d.th[i], &s)) && s.cx > 60 && s.cy > 60) { d.asp[i] = clampf((float)s.cx / s.cy, .2f, 5); d.flat[i] = false; }
    }
    deckLayout(n, d.asp, size, (float)S(14), (float)headOf(), maxW, maxH, d.c, &d.W, &d.H);
    int w = (int)ceilf(d.W), h = (int)ceilf(d.H);
    BITMAPINFO bi = {{sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB}};
    d.dc = CreateCompatibleDC(0); d.b = CreateDIBSection(0, &bi, DIB_RGB_COLORS, (void**)&d.cv.px, 0, 0);
    d.text = (uint32_t*)HeapAlloc(GetProcessHeap(), 0, (SIZE_T)w * h * 4);
    if (!d.dc || !d.b || !d.text) { deckKill(d); return false; }
    SelectObject(d.dc, d.b); d.cv.w = w; d.cv.h = h;
    deckText(d);
    fxWake();
    return true;
}
static void deckShow(Deck& d) {
    uint32_t rgb = light ? 0xf3f3f3 : 0x202020; if (C(WALL)) rgb = lerpc(rgb, glassTint(wallRGB, light), .5f);
    setAccent(d.wnd, C(GLASS) == 2 ? 0 : C(GLASS), rgb, C(GLASS) == 3 ? 1 : light ? .5f : .4f);
    d.open = true; deckThumbs(d);
    SetWindowPos(d.wnd, HWND_TOPMOST, iround(d.X), iround(d.Y), d.cv.w, d.cv.h, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    HDC dc = GetDC(d.wnd); deckDraw(d, dc); ReleaseDC(d.wnd, dc);
}
static void deckGoal(Deck& d, float* g) {  // where the highlight belongs
    int i = &d == &P ? d.hot : d.sel; float m = S(7);
    if (i < 0 || i >= d.n) { g[0] = d.sx; g[1] = d.sy; g[2] = 0; g[3] = d.sh; return; }
    Cell& c = d.c[i]; g[0] = c.x - m; g[1] = c.y - headOf(); g[2] = c.w + 2 * m; g[3] = c.h + headOf() + m;
}
static bool stepDeck(Deck& d, float dt) {
    if (!d.on || !d.open) return false;
    bool m = toward(d.op, d.shut ? 0 : 1, dt / (d.shut ? .11f : .16f));
    if (d.shut && d.op <= 0) { deckKill(d); return false; }
    m |= ease(d.X, d.x, 20, dt, .4f); m |= ease(d.Y, d.y, 20, dt, .4f);
    float g[4]; deckGoal(d, g);
    if (d.sw < 1 && g[2] > 1) { d.sx = g[0]; d.sy = g[1]; d.sw = g[2]; d.sh = g[3]; }
    if (g[2] < 1) d.sw = 0;
    else { m |= ease(d.sx, g[0], 26, dt, .3f); m |= ease(d.sy, g[1], 26, dt, .3f); m |= ease(d.sw, g[2], 26, dt, .3f); m |= ease(d.sh, g[3], 26, dt, .3f); }
    SetWindowPos(d.wnd, 0, iround(d.X), iround(d.Y), 0, 0, SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOZORDER);
    deckThumbs(d);
    HDC dc = GetDC(d.wnd); deckDraw(d, dc); ReleaseDC(d.wnd, dc);
    return m;
}

// Live previews: point at an icon, wait a moment, and its windows show above it.
static HWND prevWant; static int prevMute = -1;  // first window of the icon under the pointer, and the icon just clicked
static bool overCard() { POINT p; GetCursorPos(&p); return P.wnd && WindowFromPoint(p) == P.wnd; }
static void previewClose(bool now) { prevWant = 0; KillTimer(hGlass, T_PREV); if (!P.on) return; if (now || calmSys) deckKill(P); else { P.shut = true; P.back = false; fxWake(); } }
static bool previewOpen(Item& it) {
    if (!C(PREV) || !it.nw || !dockVisible()) return false;
    if (P.on && !P.shut && P.n == (it.nw < MAXD ? it.nw : MAXD)) { bool eq = true; for (int i = 0; i < P.n; i++) eq &= P.w[i] == it.win[i]; if (eq) return true; }
    bool glide = P.on && P.open && !P.shut;
    if (!deckOpen(P, it.win, it.nw, (float)S((float)C(PREVSZ)), scrW - 2.f * S(12), (float)S((float)C(PREVSZ)) * .62f + headOf() + 2 * S(14) + 1)) return false;
    float cx = scrX + (scrW - winW) / 2 + margin + slotW * ((int)(&it - items) + (C(START) ? 1 : 0) + .5f), up = fmaxf(0, S((float)C(ICON)) * magNow() + (C(MAGON) ? S((float)C(LIFT)) : 0) + (barH - S((float)C(ICON))) / 2.f - barH);
    P.x = clampf(cx - P.W / 2, (float)scrX + S(12), (float)scrX + scrW - S(12) - P.W); P.y = scrY - P.H - S(10) - up;
    if (!glide) { P.X = P.x; P.Y = P.y + S(12); P.op = 0; } else P.op = .45f;
    P.sw = 0; deckShow(P);
    return true;
}
static void previewHover() {  // the pointer moved over the dock
    if (!C(PREV)) return;
    int e = hit((int)mouseX); HWND w = 0;
    if (e >= 0 && &entry(e) != &startItem && entry(e).nw) w = entry(e).win[0];
    if (e != prevMute) prevMute = -1; else w = 0;
    if (w == prevWant) return;
    prevWant = w; SetTimer(hGlass, T_PREV, !w ? 220 : P.on ? 40 : C(PREVMS) + 10, 0);
}
static void previewLeave() { if (P.on || prevWant) { prevWant = 0; SetTimer(hGlass, T_PREV, 220, 0); } prevMute = -1; }
static void previewTimer() {
    KillTimer(hGlass, T_PREV);
    if (menuOpen || Q.on) { previewClose(true); return; }
    Item* it = prevWant ? findWin(prevWant) : 0;
    if (it && inside) { previewOpen(*it); return; }
    if (P.on && overCard()) return;
    previewClose(false); P.back = true;
}
static void previewRefresh() {  // windows came or went
    if (!P.on || P.shut) return;
    Item* it = 0; for (int i = 0; i < P.n && !it; i++) it = findWin(P.w[i]);
    if (!it) { previewClose(false); return; }
    previewOpen(*it);
}

// App switcher. Windows keeps Alt+Tab reserved, so the only way to answer it is a keyboard hook. The hook looks for
// Tab with Alt (and Esc and arrows while the switcher is up), lets everything else straight through and stores nothing.
// It has a thread of its own, so typing never waits for drawing, and it exists only while this add-on is on.
enum { HK_TAB = 1, HK_BACK, HK_ESC, HK_LEFT, HK_RIGHT, HK_DONE };
static const UINT WM_SWITCH = WM_APP + 40;
static volatile LONG switchUp; static HANDLE keyThread; static DWORD keyThreadId;
static LRESULT CALLBACK onKey(int code, WPARAM wp, LPARAM lp) {
    static bool held;  // Tab was taken, and Alt is still down
    if (code == HC_ACTION && held && (wp == WM_KEYUP || wp == WM_SYSKEYUP)) {
        DWORD v = ((KBDLLHOOKSTRUCT*)lp)->vkCode;
        if (v == VK_LMENU || v == VK_RMENU || v == VK_MENU) { held = false; PostMessageW(hGlass, WM_SWITCH, HK_DONE, 0); }
    }
    if (code == HC_ACTION && (wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN)) {
        KBDLLHOOKSTRUCT* k = (KBDLLHOOKSTRUCT*)lp; int c = 0;
        if (k->vkCode == VK_TAB && (k->flags & LLKHF_ALTDOWN) && GetAsyncKeyState(VK_CONTROL) >= 0) c = GetAsyncKeyState(VK_SHIFT) < 0 ? HK_BACK : HK_TAB;
        else if (switchUp) c = k->vkCode == VK_ESCAPE ? HK_ESC : k->vkCode == VK_LEFT ? HK_LEFT : k->vkCode == VK_RIGHT ? HK_RIGHT : 0;
        if (c && PostMessageW(hGlass, WM_SWITCH, c, 0)) { if (c <= HK_BACK) held = true; return 1; }
    }
    return CallNextHookEx(0, code, wp, lp);
}
static DWORD WINAPI keyLoop(void*) {
    HHOOK h = SetWindowsHookExW(WH_KEYBOARD_LL, onKey, hInst, 0);
    MSG m; while (h && GetMessageW(&m, 0, 0, 0) > 0) {}
    if (h) UnhookWindowsHookEx(h);
    return 0;
}
static double switchT; static POINT switchP;
static int deckCount; static HWND deckList[MAXD];
static BOOL CALLBACK enumDeck(HWND h, LPARAM) { if (deckCount < MAXD && isAppWindow(h)) deckList[deckCount++] = h; return TRUE; }
static void applySwitcher() {
    if (C(SWCH) && !keyThread) keyThread = CreateThread(0, 65536, keyLoop, 0, STACK_SIZE_PARAM_IS_A_RESERVATION, &keyThreadId);
    if (!C(SWCH) && keyThread) {
        while (!PostThreadMessageW(keyThreadId, WM_QUIT, 0, 0) && WaitForSingleObject(keyThread, 5) == WAIT_TIMEOUT) {}  // it may still be starting
        WaitForSingleObject(keyThread, 1000); CloseHandle(keyThread); keyThread = 0;
    }
}
static void front(HWND h) {  // an open dialog gets the keyboard, not the locked window behind it
    if (IsIconic(h)) { activate(h); return; }
    HWND p = GetLastActivePopup(h);
    SetForegroundWindow(p && IsWindowVisible(p) ? p : h);
}
static void toFront(HWND h) {  // Windows lets a program change the front window only right after input to it. An empty mouse event counts.
    INPUT in = {}; in.type = INPUT_MOUSE; SendInput(1, &in, sizeof in);
    front(h);
}
static void switchClose(bool go) {
    if (!Q.on || Q.shut) return;
    HWND h = go && Q.sel >= 0 && Q.sel < Q.n ? Q.w[Q.sel] : 0;
    switchUp = 0;
    if (Q.open && !calmSys) { Q.shut = true; fxWake(); } else deckKill(Q);
    if (h && IsWindow(h)) toFront(h);
}
static void switchKey(int k) {
    if (k == HK_ESC || k == HK_DONE) { switchClose(k == HK_DONE); return; }
    int step = k == HK_TAB || k == HK_RIGHT ? 1 : -1;
    if (Q.on && !Q.shut) { Q.sel = (Q.sel + step + Q.n) % Q.n; fxWake(); return; }
    if (k != HK_TAB && k != HK_BACK) return;
    // An unused key, so the app you came from does not take Alt alone as "open the menu".
    INPUT in[2] = {}; in[0].type = in[1].type = INPUT_KEYBOARD; in[0].ki.wVk = in[1].ki.wVk = 0xE8; in[1].ki.dwFlags = KEYEVENTF_KEYUP; SendInput(2, in, sizeof *in);
    if (Q.on) deckKill(Q);
    previewClose(true);
    deckCount = 0; EnumWindows(enumDeck, 0);
    if (!deckCount) return;
    // The window in front first, then the others in the order they were used. Always-on-top windows come last unless in front.
    HWND f = GetForegroundWindow(), ro = f ? rootOwner(f) : 0, tmp[MAXD]; int n = 0;
    auto group = [&](HWND h) { return rootOwner(h) == ro ? 0 : GetWindowLongW(h, GWL_EXSTYLE) & WS_EX_TOPMOST ? 2 : 1; };
    for (int g = 0; g < 3; g++) for (int i = 0; i < deckCount; i++) if (group(deckList[i]) == g) tmp[n++] = deckList[i];
    for (int i = 0; i < n; i++) deckList[i] = tmp[i];
    MONITORINFO mi = {sizeof mi}; GetMonitorInfoW(MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY), &mi);
    float mw = (float)(mi.rcMonitor.right - mi.rcMonitor.left), mh = (float)(mi.rcMonitor.bottom - mi.rcMonitor.top);
    if (!deckOpen(Q, deckList, deckCount, (float)S((float)C(SWCHSZ)), mw * .88f, mh * .8f)) return;
    Q.sel = step < 0 ? Q.n - 1 : Q.n > 1 && ro && ro == rootOwner(Q.w[0]) ? 1 : 0;
    Q.x = Q.X = mi.rcMonitor.left + (mw - Q.W) / 2; Q.y = mi.rcMonitor.top + (mh - Q.H) / 2; Q.Y = Q.y + S(10);
    switchT = now(); GetCursorPos(&switchP);
    switchUp = 1;
}
static bool stepSwitch(double t) {  // true while the switcher is up: Alt has to be watched
    if (!Q.on || Q.shut) return false;
    if (GetAsyncKeyState(VK_MENU) >= 0) { switchClose(true); return false; }
    if (!Q.open && t - switchT > .09) deckShow(Q);  // a quick Alt+Tab switches without showing anything
    return true;
}
static LRESULT CALLBACK deckProc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
    Deck& d = w == Q.wnd ? Q : P; float x = (float)GET_X_LPARAM(lp), y = (float)GET_Y_LPARAM(lp);
    switch (m) {
    case WM_MOUSEACTIVATE: return MA_NOACTIVATE;
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: { PAINTSTRUCT ps; HDC dc = BeginPaint(w, &ps); if (d.wnd == w) deckDraw(d, dc); EndPaint(w, &ps); return 0; }
    case WM_MOUSEMOVE: {
        if (d.shut && !d.back) return 0;  // Windows sends moves on its own when a window under the pointer changes
        TRACKMOUSEEVENT t = {sizeof t, TME_LEAVE, w, 0}; TrackMouseEvent(&t);
        int i = deckHit(d, x, y); POINT p; GetCursorPos(&p);
        if (&d == &Q) { if (i >= 0 && (p.x != switchP.x || p.y != switchP.y)) { switchP = p; if (Q.sel != i) { Q.sel = i; fxWake(); } } }
        else { KillTimer(hGlass, T_PREV); prevWant = 0; if (d.shut) { d.shut = false; fxWake(); } if (d.hot != i) { d.hot = i; fxWake(); } }
        return 0;
    }
    case WM_MOUSELEAVE: if (&d == &P) { d.hot = -1; fxWake(); SetTimer(hGlass, T_PREV, 220, 0); } return 0;
    case WM_LBUTTONUP: case WM_MBUTTONUP: {
        int i = deckHit(d, x, y); if (i < 0) return 0;
        if (&d == &Q) { Q.sel = i; switchClose(true); return 0; }
        HWND h = d.w[i]; Cell& c = d.c[i];
        if (m == WM_MBUTTONUP || (x > c.x + c.w - S(20) && y < c.y)) { PostMessageW(h, WM_CLOSE, 0, 0); return 0; }
        previewClose(false);
        front(h);
        return 0;
    }
    }
    return DefWindowProcW(w, m, wp, lp);
}

// --- Spotlight: two sheets take turns, so the dimming fades from one window to the next --
static struct { HWND w; float a, to; } sheet[2];
static int sheetCur; static HWND spotOn;  // the window that is lit
static void sheetSet(int i) { if (sheet[i].w) setAccent(sheet[i].w, 2, 0, sheet[i].a * C(SPOTA) / 100.f); }
static void spotKill() { for (auto& s : sheet) { if (s.w) DestroyWindow(s.w); s.w = 0; s.a = s.to = 0; } spotOn = 0; }
static void spotOff() { for (auto& s : sheet) s.to = 0; spotOn = 0; fxWake(); }
static void spotTo(HWND h) {
    if (!C(SPOT)) return;
    if (!h || fullscreen) { spotOff(); return; }
    int x = GetSystemMetrics(SM_XVIRTUALSCREEN), y = GetSystemMetrics(SM_YVIRTUALSCREEN), w = GetSystemMetrics(SM_CXVIRTUALSCREEN), hh = GetSystemMetrics(SM_CYVIRTUALSCREEN);
    if (h != spotOn) {
        if (spotOn) sheet[sheetCur].to = 0;
        sheetCur ^= 1; sheet[sheetCur].to = 1; spotOn = h;
        for (int i = 0; i < 2; i++) if (!sheet[i].w) {
            // No bitmap of its own: Windows fills it with one color, so it costs no memory even on a 4K screen.
            sheet[i].w = CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, APP L"Flate", 0, WS_POPUP, x, y, w, hh, 0, 0, hInst, 0);
            notFull(sheet[i].w);
            DWORD off = 1; DwmSetWindowAttribute(sheet[i].w, DWMWA_TRANSITIONS_FORCEDISABLED, &off, sizeof off);
            SetLayeredWindowAttributes(sheet[i].w, 0, 255, LWA_ALPHA); sheetSet(i);
        }
    }
    HWND s = sheet[sheetCur].w; bool top = GetWindowLongW(h, GWL_EXSTYLE) & WS_EX_TOPMOST;
    if (GetWindowLongW(s, GWL_EXSTYLE) & WS_EX_TOPMOST) SetWindowPos(s, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    SetWindowPos(s, top ? HWND_TOP : h, x, y, w, hh, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    fxWake();
}
static bool stepSpot(float dt) {
    bool m = false;
    for (int i = 0; i < 2; i++) {
        if (!sheet[i].w || sheet[i].a == sheet[i].to) continue;
        m |= toward(sheet[i].a, sheet[i].to, dt * 1000 / C(SPOTMS)); sheetSet(i);
        if (sheet[i].a <= 0) ShowWindow(sheet[i].w, SW_HIDE);
    }
    return m;
}

// --- Window glow: Windows' own border color, set on the active window -------
static struct { HWND w; float a; } glow;
static uint32_t glowRGB() {
    if (C(GLOWC) == 2) { if (!wallKnown) readWallpaper(true); return lerpc(wallRGB, 0xffffff, .25f); }
    if (C(GLOWC) == 1) { DWORD c = 0; BOOL o; if (SUCCEEDED(DwmGetColorizationColor(&c, &o))) return c & 0xffffff; }
    return light ? 0x14a08f : 0x86dccb;
}
static void glowSend(HWND h, COLORREF c) { DwmSetWindowAttribute(h, 34, &c, sizeof c); }
static void glowOff() { if (glow.w && IsWindow(glow.w)) glowSend(glow.w, 0xffffffff); glow.w = 0; }
static void glowTo(HWND h) { if (!C(GLOW)) return; if (h == glow.w) return; glowOff(); glow.w = h; glow.a = 0; fxWake(); }
static bool stepGlow(float dt) {
    if (!glow.w || glow.a >= 1) return false;
    bool m = toward(glow.a, 1, dt / .22f); uint32_t c = lerpc(light ? 0xc8c8c8 : 0x404040, glowRGB(), glow.a);
    glowSend(glow.w, RGB(c >> 16 & 255, c >> 8 & 255, c & 255));
    return m;
}

// Both follow the active window. Windows tells us when it changes, so nothing is polled.
static HWINEVENTHOOK frontHook;
static void frontChanged() {
    HWND f = GetForegroundWindow(); if (!f) return;
    HWND h = rootOwner(f);
    if (!IsWindowVisible(h)) h = f;  // some apps have a hidden owner
    if (isDesktop(h)) { spotTo(0); glowOff(); return; }
    if (h != hSet && (h == hGlass || !isAppWindow(h))) return;  // menus and the Start menu leave things as they are
    if (IsIconic(h)) { spotTo(0); glowOff(); return; }
    spotTo(h); glowTo(f == h ? h : f);
}
static void CALLBACK onFront(HWINEVENTHOOK, DWORD, HWND, LONG, LONG, DWORD, DWORD) { frontChanged(); }
static void frontCheck() {  // the lit window may have closed or been minimized without another taking over
    if (spotOn && (!IsWindow(spotOn) || !IsWindowVisible(spotOn) || IsIconic(spotOn))) spotOff();
    if (glow.w && !IsWindow(glow.w)) glow.w = 0;
    if (frontHook) frontChanged();  // a new window may have got its title after it came to the front
}
static void applyFront() {
    bool want = C(SPOT) || C(GLOW);
    if (want && !frontHook) frontHook = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, 0, onFront, 0, 0, WINEVENT_OUTOFCONTEXT);
    if (!want && frontHook) { UnhookWinEvent(frontHook); frontHook = 0; }
    if (!C(SPOT)) spotOff(); else for (int i = 0; i < 2; i++) sheetSet(i);
    if (!C(GLOW)) glowOff(); else glow.a = 0;
    if (want) frontChanged();
}

// --- Open from the dock -----------------------------------------------------
// Windows shows a new window before other programs hear about it, so waiting for that always gives a blink. Instead the window is made
// see-through when it is created, before it is ever shown. Windows that could not be caught in time open the ordinary way, without the effect.
// A small thread of its own listens, because Breeze itself is often busy starting the app just then. It exists only for a few seconds after a click.
static HANDLE openThread, openReady; static DWORD openThreadId; static wchar_t openKey[MAX_PATH], openAlias[MAX_PATH]; static HWND growWin; static int growTries;
static const UINT WM_NEWWIN = WM_APP + 41;
static HWND veil[8];
static bool veiled(HWND h) { for (HWND v : veil) if (v == h) return true; return false; }
static void veilOn(HWND h) {
    LONG ex = GetWindowLongW(h, GWL_EXSTYLE);
    if (ex & WS_EX_LAYERED) return;  // it uses this itself
    for (auto& v : veil) if (!v) {
        SetWindowLongW(h, GWL_EXSTYLE, ex | WS_EX_LAYERED);
        if (SetLayeredWindowAttributes(h, 0, 0, LWA_ALPHA)) v = h; else SetWindowLongW(h, GWL_EXSTYLE, ex);
        return;
    }
}
static void veilOff(HWND h) {
    for (auto& v : veil) if (v && v == h) {
        v = 0;
        if (!IsWindow(h)) return;
        SetLayeredWindowAttributes(h, 0, 255, LWA_ALPHA);
        SetWindowLongW(h, GWL_EXSTYLE, GetWindowLongW(h, GWL_EXSTYLE) & ~WS_EX_LAYERED);
        RedrawWindow(h, 0, 0, RDW_INVALIDATE | RDW_FRAME | RDW_ALLCHILDREN);
    }
}
static void veilClear() { for (HWND v : veil) if (v) veilOff(v); }
static void openStop() {
    if (openThread) { PostThreadMessageW(openThreadId, WM_QUIT, 0, 0); WaitForSingleObject(openThread, 500); CloseHandle(openThread); openThread = 0; }
    growWin = 0; KillTimer(hGlass, T_OPEN); KillTimer(hGlass, T_GROW); veilClear();
}
static bool opensFrom(HWND h) {  // does the window belong to the icon that was clicked?
    wchar_t k[MAX_PATH], path[MAX_PATH]; bool frame;
    if (!winKey(h, k, path, &frame) || frame) return false;
    return same(k, openKey) || (path[0] && (same(path, openAlias) || (same(base(openKey), L"Update.exe") && inFolderOf(path, openKey))));
}
static void CALLBACK onOpen(HWINEVENTHOOK, DWORD ev, HWND h, LONG obj, LONG child, DWORD, DWORD) {  // on the listening thread
    if (obj != OBJID_WINDOW || child || !h) return;
    if (ev == EVENT_OBJECT_CREATE) {
        LONG st = GetWindowLongW(h, GWL_STYLE);
        if ((st & (WS_CHILD | WS_VISIBLE)) || (st & WS_CAPTION) != WS_CAPTION || (GetWindowLongW(h, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) || GetWindow(h, GW_OWNER)) return;
        if (opensFrom(h)) veilOn(h);
    } else if (veiled(h)) PostMessageW(hGlass, WM_NEWWIN, (WPARAM)h, ev);
}
static DWORD WINAPI openLoop(void*) {
    MSG m; PeekMessageW(&m, 0, 0, 0, PM_NOREMOVE);
    HWINEVENTHOOK k = SetWinEventHook(EVENT_OBJECT_CREATE, EVENT_OBJECT_SHOW, 0, onOpen, 0, 0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    SetEvent(openReady);
    while (k && GetMessageW(&m, 0, 0, 0) > 0) DispatchMessageW(&m);
    if (k) UnhookWinEvent(k);
    return 0;
}
static void newWindow(HWND h, DWORD ev) {
    if (!veiled(h)) return;
    if (ev == EVENT_OBJECT_DESTROY) { for (auto& v : veil) if (v == h) v = 0; if (h == growWin) growWin = 0; return; }
    RECT r;
    if (growWin || G.on || menuOpen || IsIconic(h) || !GetWindowRect(h, &r) || r.right - r.left < 200 || r.bottom - r.top < 120) { veilOff(h); return; }
    growWin = h; growTries = 0; SetTimer(hGlass, T_GROW, 90, 0);  // long enough for the app to draw something first
}
static void openGrow() {
    HWND h = growWin; Item* it = findKey(openKey);
    GUITHREADINFO gi = {sizeof gi};  // nothing is drawn while a menu is open or a window is dragged
    bool wait = menuOpen || (GetGUIThreadInfo(GetCurrentThreadId(), &gi) && gi.flags & (GUI_INMOVESIZE | GUI_INMENUMODE));
    if (h && it && !wait && genieStart(h, true, it)) { openStop(); return; }
    if (!h || !it || wait || !veiled(h) || ++growTries >= 5) openStop(); else SetTimer(hGlass, T_GROW, 60, 0);
}
static void openWatch(Item& it) {
    openStop();
    if (!C(OPEN) || calmSys || !dockVisible()) return;
    lstrcpyW(openKey, it.key);
    lstrcpyW(openAlias, it.alias);
    if (!openReady) openReady = CreateEventW(0, FALSE, FALSE, 0);
    openThread = CreateThread(0, 65536, openLoop, 0, STACK_SIZE_PARAM_IS_A_RESERVATION, &openThreadId);
    if (!openThread) return;
    SetThreadPriority(openThread, THREAD_PRIORITY_HIGHEST);
    WaitForSingleObject(openReady, 200);  // listening before the app starts
    SetTimer(hGlass, T_OPEN, 8000, 0);
}

// --- All together -----------------------------------------------------------
static void rollEnd(); static bool stepRoll(double t);
static bool stepFx(double t, float dt) {
    bool m = stepGlass(dt);
    m |= stepEdge(dt); m |= stepSwitch(t); m |= stepDeck(P, dt); m |= stepDeck(Q, dt);
    m |= stepSpot(dt); m |= stepGlow(dt); m |= stepRoll(t);
    return m;
}
static void fxLook() { edgeMake(); if (P.on) previewClose(true); applyGlass(); }  // theme, scale or wallpaper changed
static void fxHide() { previewClose(true); if (Q.on) switchClose(false); if (E.w) { ShowWindow(E.w, SW_HIDE); E.a = 0; } if (fullscreen) spotOff(); else if (C(SPOT)) frontChanged(); }
static void fxStart() { readCalm(); edgeMake(); applySwitcher(); applyFront(); }
static void fxStop() {
    C(SWCH) = C(SPOT) = C(GLOW) = 0;  // the settings are already saved
    openStop(); rollEnd(); deckKill(P); deckKill(Q); applySwitcher(); applyFront(); spotKill(); edgeFree();
}
