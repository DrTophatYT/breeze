// Breeze sitt vindu: tillegg med av/på, og innstillinger. Uten Windows-kall, så det kan tegnes og testes hvor som helst.
#pragma once
#include <wchar.h>
#include "core.h"
#include "skrift.h"

// --- Innstillinger ---
struct Setting { const wchar_t *key, *name, *unit; int def, lo, hi, val; const wchar_t* opts; };
enum { MAGON, MAG, RADIUS, SPACE, LERP, FADE, CURVE, GENIE, MS, ICON, GLASS, TINT, START, CLOCK,
       PREV, PREVSZ, PREVMS, WALL, WALLA, EDGE, EDGEW, EDGEA, REFL, REFLA, ROLL, ROLLMS,
       SPOT, SPOTA, SPOTMS, GLOW, GLOWC, OPEN, OPENMS, SWCH, SWCHSZ, LIFT, ROUND, NSET };  // new ones go last, the web page saves them by number
static Setting cfg[NSET] = {  // a new install starts with blurred glass and every add-on off
    {L"forstorring", L"Magnification", L"", 0, 0, 1, 0, 0},
    {L"storrelse", L"Size", L"%", 150, 100, 260, 150, 0},
    {L"rekkevidde", L"Reach", L" px", 130, 50, 300, 130, 0},
    {L"avstand", L"Neighbor spacing", L"%", 100, 0, 150, 100, 0},
    {L"kvikkhet", L"Responsiveness", L"", 25, 5, 60, 25, 0},
    {L"innut", L"Fade in and out", L" ms", 150, 50, 500, 150, 0},
    {L"kurve", L"Curve", L"", 0, 0, 2, 0, L"Smooth\0Linear\0Sharp\0"},
    {L"genie", L"Genie", L"", 0, 0, 1, 0, 0},
    {L"varighet", L"Duration", L" ms", 260, 150, 800, 260, 0},
    {L"ikon", L"Icon size", L" px", 26, 20, 36, 26, 0},
    {L"glass", L"Glass", L"", 1, 0, 3, 1, L"Frosted\0Blurred\0Clear\0Solid\0"},
    {L"toning", L"Tint", L"%", 15, 0, 90, 15, 0},
    {L"start", L"Start button", L"", 1, 0, 1, 1, 0},
    {L"klokke", L"Clock", L"", 1, 0, 1, 1, 0},
    {L"previews", L"Live previews", L"", 0, 0, 1, 0, 0},
    {L"previewsize", L"Size", L" px", 210, 140, 340, 210, 0},
    {L"previewdelay", L"Wait before showing", L" ms", 250, 0, 1000, 250, 0},
    {L"wallpaper", L"Wallpaper tint", L"", 0, 0, 1, 0, 0},
    {L"wallpaperstrength", L"Color strength", L"%", 45, 5, 100, 45, 0},
    {L"edge", L"Edge light", L"", 0, 0, 1, 0, 0},
    {L"edgewidth", L"Width", L" px", 220, 80, 600, 220, 0},
    {L"edgestrength", L"Brightness", L"%", 70, 10, 100, 70, 0},
    {L"reflection", L"Reflections", L"", 0, 0, 1, 0, 0},
    {L"reflectionstrength", L"Strength", L"%", 35, 5, 80, 35, 0},
    {L"rolling", L"Rolling clock", L"", 0, 0, 1, 0, 0},
    {L"rollingtime", L"Duration", L" ms", 520, 200, 1200, 520, 0},
    {L"spotlight", L"Spotlight", L"", 0, 0, 1, 0, 0},
    {L"spotlightdim", L"Dimming", L"%", 35, 10, 80, 35, 0},
    {L"spotlighttime", L"Fade", L" ms", 260, 80, 800, 260, 0},
    {L"glow", L"Window glow", L"", 0, 0, 1, 0, 0},
    {L"glowcolor", L"Color", L"", 0, 0, 2, 0, L"Breeze\0Windows\0Wallpaper\0"},
    {L"dockopen", L"Open from the dock", L"", 0, 0, 1, 0, 0},
    {L"dockopentime", L"Duration", L" ms", 320, 150, 800, 320, 0},
    {L"switcher", L"App switcher", L"", 0, 0, 1, 0, 0},
    {L"switchersize", L"Window size", L" px", 240, 160, 400, 240, 0},
    {L"lift", L"Float", L" px", 10, 0, 30, 10, 0},
    {L"corners", L"Round corners", L" px", 0, 0, 24, 0, 0},
};
#define C(x) cfg[x].val

// --- Tillegg. Et nytt tillegg er én linje her, pluss innstillingene over. ---
struct Addon { const wchar_t *name, *desc; int on, set[8], n; const wchar_t* tag; };
static const Addon addons[] = {
    {L"Magnification", L"Icons grow as the pointer passes over them.", MAGON, {MAG, LIFT, RADIUS, SPACE, LERP, FADE, CURVE}, 7},
    {L"Genie", L"Windows glide down into the dock and back up.", GENIE, {MS}, 1},
    {L"Live previews", L"Point at an icon to see its windows live.", PREV, {PREVSZ, PREVMS}, 2},
    {L"Wallpaper tint", L"The glass takes its color from the wallpaper.", WALL, {WALLA}, 1},
    {L"Edge light", L"A soft light follows the pointer along the glass.", EDGE, {EDGEW, EDGEA}, 2},
    {L"Reflections", L"Icons are mirrored in the glass below them.", REFL, {REFLA}, 1},
    {L"Rolling clock", L"The digits roll when the minute changes.", ROLL, {ROLLMS}, 1},
    {L"Spotlight", L"Dims everything behind the active window.", SPOT, {SPOTA, SPOTMS}, 2},
    {L"Window glow", L"A thin colored border on the active window.", GLOW, {GLOWC}, 1},
    {L"Open from the dock", L"New windows grow from their icon. May flicker.", OPEN, {OPENMS}, 1, L"Experimental"},
    {L"App switcher", L"Alt+Tab with live windows on glass.", SWCH, {SWCHSZ}, 1},
};
enum { NADD = sizeof addons / sizeof *addons, PAGE_DOCK = NADD + 1 };  // side 0 er oversikten
static const Addon dockPage = {L"Dock", L"The glass, the icons and what the bar shows.", -1, {GLASS, TINT, ROUND, ICON, START, CLOCK}, 6};
static inline const Addon& pageOf(int p) { return p == PAGE_DOCK ? dockPage : addons[p - 1]; }

// --- Tilstand ---
enum { H_SWITCH, H_SLIDER, H_SEG, H_OPEN, H_BACK, H_RESET, H_AUTO };
enum { UI_NONE = -1, UI_REDRAW = 1000, UI_AUTO, UI_ALL, UI_CLOSE };  // 0..NSET-1 betyr at den innstillingen er endret
struct Hit { int t, id, arg; float x, y, w, h; };
enum { DRAG_BAR = 1000 };
static const float UIW = 560, UIH = 560;
typedef void (*TextFn)(void*, const wchar_t*, float x, float y, float w, float h, float px, int weight, uint32_t rgb, int align, bool wrap);
struct Ui {
    int page, focus, hot, drag; bool keys, light, autorun;  // drag: a setting, or DRAG_BAR
    Hit hit[40]; int n;
    // Det som beveger seg. uiStep flytter verdiene mot målet.
    bool init, calm;                                  // calm: brukeren har slått av animasjoner
    float sw[NSET + 1], swV[NSET + 1], val[NSET], valV[NSET], hov[40], grab, play[NADD];
    int shown, grabId, lastHot; float pt, dir;         // siden som vises, og hvor langt den er kommet inn
    float scr, scrV, scrTo, len, barA, mx, my, grip;   // scrolling on the overview: position, speed, target, content height
};
struct Pal { uint32_t bg, card, edge, ink, dim, acc, knob, track; };
static const Pal palDark = {0x101c1d, 0x192829, 0x263a3b, 0xe8f3f1, 0x9bb3b0, 0x86dccb, 0x0f2422, 0x33494a};
static const Pal palLight = {0xeaf2f1, 0xfbfdfc, 0xd3e1df, 0x14302e, 0x516b68, 0x14776d, 0xffffff, 0xb9cbc8};

// --- Bevegelse ---
// Fjær uten etterslingring, regnet ut nøyaktig, så den er lik ved 60 og 240 bilder i sekundet.
static bool spring(float& x, float& v, float to, float w, float dt) {
    float d = x - to, t = (v + w * d) * dt, e = expf(-w * dt);
    x = to + (d + t) * e; v = (v - w * t) * e;
    if (fabsf(x - to) < .0008f && fabsf(v) < .02f) { x = to; v = 0; return false; }
    return true;
}
static float uiGoal(int i) { return cfg[i].opts ? (float)cfg[i].val : (float)(cfg[i].val - cfg[i].lo) / (cfg[i].hi - cfg[i].lo); }
static void uiSnap(Ui& u) {
    u.init = true;
    for (int i = 0; i < NSET; i++) { u.sw[i] = cfg[i].val ? 1 : 0; u.val[i] = uiGoal(i); u.swV[i] = u.valV[i] = 0; }
    u.sw[NSET] = u.autorun; u.swV[NSET] = 0; u.grab = u.drag >= 0;
    for (int i = 0; i < 40; i++) u.hov[i] = i == u.hot;
    for (auto& a : u.play) a = 1;
    if (u.shown != u.page) u.dir = u.page ? 1 : -1;
    u.shown = u.page; u.pt = 1; u.scr = u.scrTo; u.scrV = 0;
}
static int uiFind(Ui& u, float x, float y);
static int uiAddonAt(Ui& u, int i) {
    if (u.shown || i < 0 || i >= u.n) return -1;
    for (int k = 0; k < NADD; k++) if ((u.hit[i].t == H_OPEN && u.hit[i].id == k + 1) || (u.hit[i].t == H_SWITCH && u.hit[i].id == addons[k].on)) return k;
    return -1;
}
static bool uiStep(Ui& u, float dt) {  // svarer om noe fortsatt beveger seg
    if (!u.init) { uiSnap(u); u.pt = u.calm ? 1 : 0; u.dir = 0; u.lastHot = -1; }
    if (u.calm) { uiSnap(u); return false; }
    bool m = false;
    for (int i = 0; i < NSET; i++) {
        m |= spring(u.sw[i], u.swV[i], cfg[i].val ? 1 : 0, 19, dt);
        m |= spring(u.val[i], u.valV[i], uiGoal(i), u.drag == i ? 70 : 20, dt);
    }
    m |= spring(u.sw[NSET], u.swV[NSET], u.autorun, 19, dt);
    float al = 1 - expf(-16 * dt);
    auto ease = [&](float& x, float to) { x += (to - x) * al; if (fabsf(x - to) < .004f) x = to; else m = true; };
    for (int i = 0; i < 40; i++) ease(u.hov[i], i == u.hot);
    if (u.drag >= 0) u.grabId = u.drag;
    ease(u.grab, u.drag >= 0);
    if (!u.shown && spring(u.scr, u.scrV, u.scrTo, u.drag == DRAG_BAR ? 60 : 24, dt)) { m = true; if (u.mx > 0 && u.drag < 0) u.hot = uiFind(u, u.mx, u.my); }
    ease(u.barA, u.drag == DRAG_BAR || fabsf(u.scrTo - u.scr) > 1 || (u.mx > UIW - 24 && !u.page));
    int h = uiAddonAt(u, u.hot);
    if (h != u.lastHot) { if (h >= 0 && u.play[h] >= 1) u.play[h] = 0; u.lastHot = h; }
    for (auto& a : u.play) if (a < 1) { a = clampf(a + dt / 1.3f, 0, 1); m = true; }
    if (u.shown != u.page) {
        u.pt -= dt / .09f; m = true;
        if (u.pt <= 0) { u.dir = u.page ? 1 : -1; u.shown = u.page; u.pt = 0; u.n = 0; for (auto& a : u.hov) a = 0; }
    } else if (u.pt < 1) { u.pt = clampf(u.pt + dt / .36f, 0, 1); m = true; }
    return m;
}

// --- Tegning ---
struct Pen { Canvas c; float k; TextFn text; void* ctx; float fade, dx; uint32_t bg; float dy; };  // fade og dx: siden toner og glir inn
static uint32_t lerpc(uint32_t a, uint32_t b, float t) { return mix(a, b, (uint32_t)(clampf(t, 0, 1) * 256)) & 0xffffff; }
static void pBox(Pen& p, float x, float y, float w, float h, float r, uint32_t rgb, float a = 1) { x += p.dx; y += p.dy; fillRound(p.c, x * p.k, y * p.k, (x + w) * p.k, (y + h) * p.k, r * p.k, lerpc(p.bg, rgb, p.fade), a); }

// Tittelskriften tegnes av oss selv, så den er lik overalt og ikke må installeres.
static int glyphOf(wchar_t ch) { for (int i = 0; fontSet[i]; i++) if (fontSet[i] == ch) return i; return 0; }
static float kernOf(int a, int b) { for (auto& q : fontKern) if (q.a == a && q.b == b) return q.k; return 0; }
static void rowArea(float* acc, int w, float x0, float x1, float d) {  // dekning fra ett linjestykke i én rad
    if (x0 > x1) { float t = x0; x0 = x1; x1 = t; }
    x0 = clampf(x0, 0, (float)w); x1 = clampf(x1, 0, (float)w);
    float len = x1 - x0;
    for (int c = (int)x0; c <= (int)x1 && c < w; c++) {
        float a = x0 > c ? x0 : c, b = x1 < c + 1 ? x1 : c + 1, part = len > 1e-5f ? d * (b - a) / len : d;
        if (b < a) continue;
        float mid = (a + b) / 2 - c;
        acc[c] += part * (1 - mid); acc[c + 1] += part * mid;
        if (len <= 1e-5f) break;
    }
}
static void drawTitle(Canvas& c, const wchar_t* t, float x, float base, float px, float space, uint32_t rgb) {
    static float sg[900][4], acc[400];
    float s = px / 1000; int prev = -1;
    for (; *t; t++) {
        int g = glyphOf(*t), n = 0;
        if (prev >= 0) x += (kernOf(prev, g) + space * 1000) * s;
        prev = g;
        float bx0 = 1e9f, bx1 = -1e9f, by0 = 1e9f, by1 = -1e9f;
        for (const short* q = fontPts + fontOff[g]; *q;) {
            int cnt = *q++; float ax = x + q[0] * s, ay = base - q[1] * s; q += 2;
            for (; cnt--; q += 4) {
                float cx = x + q[0] * s, cy = base - q[1] * s, ex = x + q[2] * s, ey = base - q[3] * s, lx = ax, ly = ay;
                for (int i = 1; i <= 4; i++) {
                    float u = i / 4.f, v = 1 - u, nx = v * v * ax + 2 * u * v * cx + u * u * ex, ny = v * v * ay + 2 * u * v * cy + u * u * ey;
                    if (n < 900) { float* z = sg[n++]; z[0] = lx; z[1] = ly; z[2] = nx; z[3] = ny; }
                    bx0 = fminf(bx0, nx); bx1 = fmaxf(bx1, nx); by0 = fminf(by0, ny); by1 = fmaxf(by1, ny); lx = nx; ly = ny;
                }
                ax = ex; ay = ey;
            }
        }
        int X = (int)floorf(bx0) - 1, W = n ? (int)ceilf(bx1) + 1 - X : 0;
        if (W > 0 && W < 398) for (int y = (int)clampf(floorf(by0), 0, c.h); y < (int)clampf(ceilf(by1), 0, c.h); y++) {
            for (int i = 0; i <= W; i++) acc[i] = 0;
            for (int i = 0; i < n; i++) {
                float *z = sg[i], a = z[1], b = z[3], lo = fmaxf(fminf(a, b), y), hi = fminf(fmaxf(a, b), y + 1);
                if (hi <= lo) continue;
                float m = (z[2] - z[0]) / (b - a);
                rowArea(acc, W, z[0] + (lo - a) * m - X, z[0] + (hi - a) * m - X, b > a ? hi - lo : lo - hi);
            }
            float sum = 0;
            for (int i = 0; i < W; i++) {
                sum += acc[i]; float cov = clampf(fabsf(sum), 0, 1); int xx = X + i;
                if (cov > .004f && xx >= 0 && xx < c.w) c.px[y * c.w + xx] = over(c.px[y * c.w + xx], premul(rgb, cov));
            }
        }
        x += fontAdv[g] * s;
    }
}
static float titleWidth(const wchar_t* t, float px, float space = .005f) {
    float w = 0; int prev = -1;
    for (; *t; t++) { int g = glyphOf(*t); if (prev >= 0) w += kernOf(prev, g) + space * 1000; prev = g; w += fontAdv[g]; }
    return w * px / 1000;
}
static void pText(Pen& p, const wchar_t* t, float x, float y, float w, float h, float px, int wt, uint32_t rgb, int al = 0, bool wrap = false) { y += p.dy; if (y > UIH || y + h < 0) return; p.text(p.ctx, t, (x + p.dx) * p.k, y * p.k, w * p.k, h * p.k, px * p.k, wt, lerpc(p.bg, rgb, p.fade), al, wrap); }
static void pTitle(Pen& p, const wchar_t* t, float x, float base, float px, uint32_t rgb, float space = .005f) { base += p.dy; if (base < -px || base > UIH + px) return; drawTitle(p.c, t, (x + p.dx) * p.k, base * p.k, px * p.k, space, lerpc(p.bg, rgb, p.fade)); }
// Myk strek gjennom punkter.
static void pStroke(Canvas& c, const float* q, int n, float w, uint32_t rgb) {
    float x0 = 1e9f, y0 = 1e9f, x1 = -1e9f, y1 = -1e9f;
    for (int i = 0; i < n; i++) { x0 = fminf(x0, q[2 * i]); x1 = fmaxf(x1, q[2 * i]); y0 = fminf(y0, q[2 * i + 1]); y1 = fmaxf(y1, q[2 * i + 1]); }
    for (int y = (int)clampf(y0 - w, 0, c.h); y < (int)clampf(y1 + w + 1, 0, c.h); y++)
        for (int x = (int)clampf(x0 - w, 0, c.w); x < (int)clampf(x1 + w + 1, 0, c.w); x++) {
            float best = -1e9f;
            for (int i = 0; i + 1 < n; i++) {
                float ax = q[2 * i], ay = q[2 * i + 1], bx = q[2 * i + 2] - ax, by = q[2 * i + 3] - ay, px = x + .5f - ax, py = y + .5f - ay;
                float t = clampf((px * bx + py * by) / (bx * bx + by * by + 1e-6f), 0, 1), dx = px - t * bx, dy = py - t * by;
                best = fmaxf(best, w / 2 - sqrtf(dx * dx + dy * dy));
            }
            float cov = clampf(best + .5f, 0, 1);
            if (cov > 0) c.px[y * c.w + x] = over(c.px[y * c.w + x], premul(rgb, cov));
        }
}
// Merket: tre vindstrøk, to av dem krøller seg i enden.
static void drawMark(Canvas& c, float x, float y, float s, uint32_t rgb) {
    struct L { float x0, x1, y, r, dir; } l[3] = {{.10f, .60f, .40f, .145f, -1}, {.04f, .80f, .56f, 0, 0}, {.22f, .66f, .72f, .115f, 1}};
    for (auto& a : l) {
        float q[64]; int n = 0;
        q[n++] = x + a.x0 * s; q[n++] = y + a.y * s; q[n++] = x + a.x1 * s; q[n++] = y + a.y * s;
        if (a.r) for (int i = 1; i <= 20; i++) {
            float t = i / 20.f * 4.1f;
            q[n++] = x + (a.x1 + a.r * sinf(t)) * s; q[n++] = y + (a.y + a.dir * a.r * (1 - cosf(t))) * s;
        }
        pStroke(c, q, n / 2, s * .075f, rgb);
    }
}
// Hairline pictures, 64 x 56. s: how much the add-on is on. play: 0..1 while the card shows it off. under: the color behind.
static void drawArt(Pen& p, int on, float x, float y, uint32_t rgb, float s, float play, uint32_t under) {
    if (y + p.dy > UIH || y + p.dy + 56 < 0) return;
    float wave = sinf(play * 6.2831853f) * (1 - play * play), grow = 1 - (1 - play) * (1 - play) * (1 - play);
    auto box = [&](float a, float b, float w, float h, float r, uint32_t c) { pBox(p, x + a, y + b, w, h, r, c); };
    auto frame = [&](float a, float b, float w, float h, float r, uint32_t c, float t = 1.6f) { box(a, b, w, h, r, c); box(a + t, b + t, w - 2 * t, h - 2 * t, r > t ? r - t : 0, under); };
    auto faint = [&](float t) { return lerpc(under, rgb, t); };
    switch (on) {
    case MAGON:
        for (int i = 0; i < 15; i++) {
            float cx = 4 + 4 * i, h = 9 + 31 * s * dockFalloff(fabsf(32 + 26 * wave - cx) / 27, 0);
            box(cx - .8f, 48 - h, 1.6f, h, .8f, rgb);
        }
        break;
    case GENIE: {
        float tt = clampf(.56f * s + .34f * s * wave, 0, .92f);
        for (int i = 0; i < 12; i++) {
            float v = i / 11.f, m = genieMorph(v, tt), w = 58 + (7 - 58) * m, yy = 5 + 41 * v; yy += (48 - yy) * m * .55f;
            box(32 - w / 2, yy - .8f, w, 1.6f, .8f, rgb);
        }
        break;
    }
    case PREV: {
        float mid = 32 + 18 * wave;
        for (int i = 0; i < 3; i++) { float c = 14 + 18.f * i, near1 = clampf(1 - fabsf(c - mid) / 12, 0, 1) * s; box(c - 3.5f, 44, 7, 7, 2.2f, faint(.4f + .6f * near1)); }
        float up = 8 * (1 - s), w = 40;
        frame(mid - w / 2, 5 + up, w, 30, 4, faint(.35f + .65f * s)); box(mid - w / 2 + 5, 11 + up, 12, 1.6f, .8f, faint(.35f + .65f * s)); box(mid - w / 2 + 5, 16 + up, 30, 13, 1.5f, faint(.12f + .3f * s));
        break;
    }
    case WALL: {
        frame(11, 4, 42, 27, 3.5f, faint(.75f));
        float q[] = {(x + 15 + p.dx) * p.k, (y + 26 + p.dy) * p.k, (x + 25 + p.dx) * p.k, (y + 16 + p.dy) * p.k, (x + 32 + p.dx) * p.k, (y + 22 + p.dy) * p.k, (x + 39 + p.dx) * p.k, (y + 13 + p.dy) * p.k, (x + 49 + p.dx) * p.k, (y + 26 + p.dy) * p.k};
        pStroke(p.c, q, 5, 1.6f * p.k, lerpc(p.bg, faint(.75f), p.fade));
        frame(4, 40, 56, 10, 5, faint(.75f)); float w = 52 * s * grow; if (w > 3) box(6, 42, w, 6, 3, rgb);
        break;
    }
    case EDGE: {
        float c = 32 + 20 * wave;
        box(2, 25, 60, 24, 4, faint(.16f)); box(2, 25, 60, 1.6f, .8f, faint(.35f));
        for (int i = 0; i < 6; i++) { float w = (36 - 6 * i) * s; if (w > 1) box(c - w / 2, 24.6f, w, 2.4f, 1.2f, faint(.4f + .12f * i)); }
        break;
    }
    case REFL: {
        float h = 3.f * fabsf(wave);
        box(22, 6 - h, 20, 20, 5.5f, rgb); box(27, 11 - h, 10, 10, 2.5f, under);
        for (int i = 0; i < 6; i++) box(i ? 22 : 23.5f, 30 + h + 3.4f * i, i ? 20 : 17, 1.8f, .9f, faint((.62f - .1f * i) * s));
        break;
    }
    case ROLL: {
        float e = s * grow; e = e * e * (3 - 2 * e);
        const wchar_t *a = L"9", *b = L"0"; float w = titleWidth(a, 34), wb = titleWidth(b, 34);
        pTitle(p, L"1", x + 14, y + 40, 34, rgb);
        if (e < .98f) pTitle(p, a, x + 42 - w / 2, y + 40 - 20 * e, 34, faint(1 - e));
        if (e > .02f) pTitle(p, b, x + 42 - wb / 2, y + 40 + 20 * (1 - e), 34, faint(e));
        break;
    }
    case SPOT: {
        uint32_t back = faint(.75f - .5f * s * (1 - .8f * fabsf(wave)));
        frame(3, 5, 30, 22, 3, back); frame(35, 28, 26, 20, 3, back);
        box(15, 13, 34, 27, 4.5f, under); frame(16, 14, 32, 25, 3.5f, rgb); box(20, 19, 9, 1.6f, .8f, rgb);
        break;
    }
    case GLOW: {
        float g = s * (1 - .75f * fabsf(wave));
        for (int i = 4; i > 0; i--) box(12 - i * 1.7f, 10 - i * 1.7f, 40 + i * 3.4f, 34 + i * 3.4f, 5 + i * 1.7f, faint(.05f * (5 - i) * g));
        frame(12, 10, 40, 34, 5, faint(.5f + .5f * s), 1.6f + .8f * g); box(18, 17, 10, 1.6f, .8f, faint(.6f));
        break;
    }
    case OPEN: {
        float e = clampf(grow, .16f, 1), w = 46 * e, h = 32 * e, cx = 32, y0 = 45 + (5 - 45) * e;
        box(cx - 4, 47, 8, 5, 2, rgb); box(14, 48.7f, 10, 1.6f, .8f, faint(.35f)); box(40, 48.7f, 10, 1.6f, .8f, faint(.35f));
        frame(cx - w / 2, y0, w, h, 4 * e, faint(.4f + .6f * s)); if (e > .6f) box(cx - w / 2 + 6, y0 + 6, 11 * e, 1.6f, .8f, faint(.4f + .6f * s));
        break;
    }
    default: {
        float c = 32 + 20 * wave;
        box(c - 10.5f, 13, 21, 29, 4.5f, faint(.32f * s));
        for (int i = 0; i < 3; i++) { float a = 4 + 20.f * i; box(a, 16, 16, 18, 2.5f, faint(.45f + .55f * s * clampf(1 - fabsf(a + 8 - c) / 14, 0, 1))); box(a + 1.6f, 17.6f, 12.8f, 14.8f, 1, under); box(a + 4, 37, 8, 1.6f, .8f, faint(.5f)); }
    }
    }
}
static void addHit(Ui& u, int t, int id, int arg, float x, float y, float w, float h) { if (!u.shown) y -= u.scr; if (u.n < 40) u.hit[u.n++] = Hit{t, id, arg, x, y, w, h}; }
static void ring(Pen& p, Ui& u, const Pal& q, float x, float y, float w, float h, float r, uint32_t inner) {  // tastaturfokus rundt sist lagt til element
    if (!u.keys || u.focus != u.n - 1) return;
    pBox(p, x - 4, y - 4, w + 8, h + 8, r + 4, q.acc); pBox(p, x - 2, y - 2, w + 4, h + 4, r + 2, inner);
}
static void drawSwitch(Pen& p, Ui& u, const Pal& q, int t, int id, float x, float y, uint32_t under) {
    int a = t == H_AUTO ? (int)NSET : id;
    addHit(u, t, id, 0, x - 8, y - 8, 60, 40);
    ring(p, u, q, x, y, 44, 24, 12, under);
    float s = u.sw[a], w = 18 + fminf(fabsf(u.swV[a]) * .95f, 7), lift = u.hov[u.n - 1];  // knotten strekker seg i fart
    pBox(p, x, y, 44, 24, 12, lerpc(lerpc(q.track, q.dim, lift * .22f), q.acc, s));
    pBox(p, x + 3 + s * (38 - w), y + 3, w, 18, 9, lerpc(u.light ? 0xffffff : q.dim, q.knob, s));
}
static void number(wchar_t* b, int v, const wchar_t* unit) {
    int n = 0; wchar_t t[12]; do t[n++] = (wchar_t)(L'0' + v % 10); while (v /= 10);
    while (n) *b++ = t[--n];
    while ((*b++ = *unit++)) {}
}
static void chevron(Pen& p, float x, float y, float d, uint32_t rgb) {
    x += p.dx; y += p.dy; float c[] = {x * p.k, (y - 5) * p.k, (x + d) * p.k, y * p.k, x * p.k, (y + 5) * p.k};
    pStroke(p.c, c, 3, 1.5f * p.k, lerpc(p.bg, rgb, p.fade));
}
static void uiPaint(Ui& u, Pen& p) {
    const Pal& q = u.light ? palLight : palDark;
    if (!u.init) uiSnap(u);
    u.n = 0;
    float e = 1 - u.pt; e = 1 - e * e * e;
    p.bg = q.bg; p.dx = p.dy = 0; p.fade = 1;
    pBox(p, -2, -2, UIW + 4, UIH + 4, 0, q.bg);
    if (u.shown != u.page) p.fade = u.pt; else { p.fade = e; p.dx = u.dir * (1 - e) * 22; }
    if (!u.shown) {
        p.dy = -u.scr;
        drawMark(p.c, (28 + p.dx) * p.k, (24 + p.dy) * p.k, 46 * p.k, lerpc(p.bg, q.acc, p.fade));
        pTitle(p, L"breeze", 86, 59, 40, q.ink, .012f);
        addHit(u, H_OPEN, PAGE_DOCK, 0, UIW - 152, 32, 130, 32);
        float dh = u.hov[u.n - 1];
        ring(p, u, q, UIW - 144, 36, 116, 24, 6, q.bg);
        pText(p, L"Dock settings", UIW - 172, 38, 128, 20, 13, 400, lerpc(q.dim, q.acc, dh), 2);
        chevron(p, UIW - 35 + 4 * dh, 48, 4.5f, lerpc(q.dim, q.acc, dh));
        int on = 0; for (auto& a : addons) on += C(a.on);
        wchar_t cnt[40]; number(cnt, on, L" of "); number(cnt + wcslen(cnt), NADD, L" on");
        pTitle(p, L"Add-ons", 28, 113, 18, q.ink);
        pText(p, cnt, UIW - 228, 96, 200, 22, 13, 400, q.dim, 2);
        float y = 126;
        for (int i = 0; i < NADD; i++, y += 116) {
            const Addon& a = addons[i]; float s = u.sw[a.on];
            addHit(u, H_OPEN, i + 1, 0, 28, y, 420, 104);
            float hv = u.hov[u.n - 1];
            ring(p, u, q, 28, y, UIW - 56, 104, 12, q.bg);
            pBox(p, 28, y, UIW - 56, 104, 12, lerpc(q.edge, q.acc, hv * .75f)); pBox(p, 29, y + 1, UIW - 58, 102, 11, q.card);
            drawArt(p, a.on, 48, y + 24, lerpc(q.dim, q.acc, s), s, u.play[i], q.card);
            pTitle(p, a.name, 136, y + 37, 20, q.ink);
            if (a.tag) pText(p, a.tag, 136 + titleWidth(a.name, 20) + 10, y + 20, 90, 20, 12, 400, q.acc);
            pText(p, a.desc, 136, y + 45, 310, 20, 13, 400, q.dim);
            pText(p, L"Settings", 136, y + 70, 100, 20, 13, 400, lerpc(q.dim, q.acc, hv));
            chevron(p, 194 + 4 * hv, y + 80, 4.5f, lerpc(q.dim, q.acc, hv));
            drawSwitch(p, u, q, H_SWITCH, a.on, UIW - 28 - 18 - 44, y + 18, q.card);
        }
        pTitle(p, L"Setup", 28, y + 27, 18, q.ink); y += 40;
        pBox(p, 28, y, UIW - 56, 105, 12, q.edge); pBox(p, 29, y + 1, UIW - 58, 103, 11, q.card);
        addHit(u, H_OPEN, PAGE_DOCK, 0, 28, y, UIW - 56, 52);
        float hv = u.hov[u.n - 1];
        ring(p, u, q, 34, y + 6, UIW - 68, 40, 6, q.card);
        pText(p, L"Dock", 46, y + 16, 60, 20, 14, 400, q.ink);
        pText(p, L"Glass, icons and clock", 200, y + 16, UIW - 200 - 66, 20, 13, 400, q.dim, 2);
        chevron(p, UIW - 55 + 4 * hv, y + 26, 5, lerpc(q.dim, q.acc, hv));
        pBox(p, 46, y + 52, UIW - 92, 1, 0, q.edge);
        pText(p, L"Start with Windows", 46, y + 69, 300, 20, 14, 400, q.ink);
        drawSwitch(p, u, q, H_AUTO, 0, UIW - 46 - 44, y + 67, q.card);
        u.len = y + 105 + 28; p.dy = 0;
        float th = UIH * UIH / u.len, ty = 6 + u.scr / (u.len - UIH) * (UIH - 12 - th), bw = 3 + 3 * u.barA;
        pBox(p, UIW - 7 - bw / 2 - p.dx, ty, bw, th, bw / 2, lerpc(q.track, q.dim, u.barA * .6f));
        if (u.shown != u.page) u.n = 0;
        return;
    }
    const Addon& a = pageOf(u.shown);
    float live = a.on < 0 ? 1 : u.sw[a.on];
    addHit(u, H_BACK, 0, 0, 20, 18, 110, 32);
    ring(p, u, q, 24, 20, 96, 28, 6, q.bg);
    float bh = u.hov[u.n - 1];
    chevron(p, 37 - 3 * bh, 34, -5, q.acc);
    pText(p, L"Add-ons", 46, 23, 90, 22, 14, 400, q.acc);
    pTitle(p, a.name, 28, 90, 34, q.ink);
    pText(p, a.desc, 28, 100, 440, 22, 13, 400, q.dim);
    if (a.on >= 0) drawSwitch(p, u, q, H_SWITCH, a.on, UIW - 28 - 44, 68, q.bg);
    float y = 134, rows = a.n * 52.f;
    pBox(p, 28, y, UIW - 56, rows, 12, q.edge); pBox(p, 29, y + 1, UIW - 58, rows - 2, 11, q.card);
    uint32_t ink = lerpc(q.dim, q.ink, live), acc = lerpc(q.track, q.acc, live);
    for (int r = 0; r < a.n; r++, y += 52) {
        int i = a.set[r]; Setting& s = cfg[i];
        if (r) pBox(p, 46, y, UIW - 92, 1, 0, q.edge);
        pText(p, s.name, 46, y + 16, 160, 20, 14, 400, ink);
        if (s.opts) {
            int n = 0; for (const wchar_t* o = s.opts; *o; o += wcslen(o) + 1) n++;
            float w = 78, x = UIW - 46 - w * n; int j = 0;
            float st = fminf(fabsf(u.valV[i]) * 1.1f, 14);  // feltet strekker seg mens det glir
            pBox(p, x, y + 11, w * n, 30, 8, q.bg);
            pBox(p, clampf(x + w * u.val[i] + 2 - st / 2, x + 2, x + w * n), y + 13, w - 4 + st / 2, 26, 6, acc);
            for (const wchar_t* o = s.opts; *o; o += wcslen(o) + 1, j++) {
                addHit(u, H_SEG, i, j, x + w * j, y + 11, w, 30);
                float close = clampf(1 - fabsf(u.val[i] - j), 0, 1);
                if (u.keys && u.focus == u.n - 1) pBox(p, x + w * j + 14, y + 35, w - 28, 2, 1, close > .5f ? q.knob : q.acc);
                pText(p, o, x + w * j, y + 16, w, 20, 13, 400, lerpc(lerpc(ink, q.acc, u.hov[u.n - 1] * .8f), lerpc(q.ink, q.knob, live), close), 1);
            }
        } else if (s.lo == 0 && s.hi == 1) drawSwitch(p, u, q, H_SWITCH, i, UIW - 46 - 44, y + 14, q.card);
        else {
            float x = 214, w = 220, f = u.val[i], kx = x + f * w, g = u.grabId == i ? u.grab : 0;
            addHit(u, H_SLIDER, i, 0, x - 12, y + 8, w + 24, 36);
            float R = 7.5f + 1.2f * u.hov[u.n - 1] * (1 - g) + 2 * g, in = 3.6f * (1 - g);
            ring(p, u, q, kx - 8, y + 18, 16, 16, 8, q.card);
            pBox(p, x, y + 24.5f, w, 3, 1.5f, q.track); pBox(p, x, y + 24.5f, f * w, 3, 1.5f, acc);
            pBox(p, kx - R, y + 26 - R, 2 * R, 2 * R, R, acc); if (in > .3f) pBox(p, kx - in, y + 26 - in, 2 * in, 2 * in, in, q.card);
            wchar_t b[24]; number(b, iround(s.lo + f * (s.hi - s.lo)), s.unit);
            pText(p, b, UIW - 46 - 74, y + 16, 74, 20, 13, 400, lerpc(q.track, q.dim, live), 2);
        }
    }
    addHit(u, H_RESET, 0, 0, 20, y + 12, 120, 32);
    ring(p, u, q, 24, y + 14, 104, 28, 6, q.bg);
    pText(p, L"Reset", 28, y + 18, 120, 20, 13, 400, lerpc(q.dim, q.acc, .35f + .65f * u.hov[u.n - 1]));
    if (u.shown != u.page) u.n = 0;
}

// --- Handling. Koordinatene er uten skalering. ---
static float uiMax(Ui& u) { return u.len > UIH ? u.len - UIH : 0; }
static int uiScroll(Ui& u, float to) { if (u.page) return UI_NONE; to = clampf(to, 0, uiMax(u)); if (to == u.scrTo) return UI_NONE; u.scrTo = to; return UI_REDRAW; }
static int uiFind(Ui& u, float x, float y) { for (int i = u.n - 1; i >= 0; i--) { Hit& h = u.hit[i]; if (x >= h.x && y >= h.y && x < h.x + h.w && y < h.y + h.h) return i; } return -1; }
static int uiSlide(Hit& h, float x) {
    Setting& s = cfg[h.id]; int v = s.lo + iround(clampf((x - h.x - 12) / (h.w - 24), 0, 1) * (s.hi - s.lo));
    if (v == s.val) return UI_NONE;
    s.val = v; return h.id;
}
static int uiGo(Ui& u, int page) { u.page = page; u.focus = 0; u.hot = -1; u.drag = -1; return UI_REDRAW; }
static int uiDo(Ui& u, int i) {
    if (i < 0 || i >= u.n) return UI_NONE;
    Hit h = u.hit[i]; u.focus = i;
    switch (h.t) {
    case H_SWITCH: cfg[h.id].val ^= 1; return h.id;
    case H_SEG: cfg[h.id].val = h.arg; return h.id;
    case H_OPEN: return uiGo(u, h.id);
    case H_BACK: return uiGo(u, 0);
    case H_AUTO: u.autorun = !u.autorun; return UI_AUTO;
    case H_RESET: { const Addon& a = pageOf(u.page); for (int k = 0; k < a.n; k++) cfg[a.set[k]].val = cfg[a.set[k]].def; return UI_ALL; }
    }
    return UI_NONE;
}
static int uiLeave(Ui& u) { bool h = u.hot >= 0 || u.barA > 0; u.hot = -1; u.mx = 0; return h ? (int)UI_REDRAW : (int)UI_NONE; }
static int uiDown(Ui& u, float x, float y) {
    if (!u.page && !u.shown && x > UIW - 18 && uiMax(u) > 0) {  // the scroll bar: grab it, or jump to where it was pressed
        float th = UIH * UIH / u.len, run = UIH - 12 - th, ty = 6 + u.scr / uiMax(u) * run;
        u.grip = y >= ty && y < ty + th ? y - ty : th / 2; u.drag = DRAG_BAR;
        uiScroll(u, (y - u.grip - 6) / run * uiMax(u)); return UI_REDRAW;
    }
    int i = uiFind(u, x, y); bool had = u.keys; u.keys = false;
    if (i >= 0 && u.hit[i].t == H_SLIDER) { u.focus = i; u.drag = u.hit[i].id; int r = uiSlide(u.hit[i], x); return r < 0 ? (int)UI_REDRAW : r; }
    int r = uiDo(u, i);
    return r == UI_NONE && had ? (int)UI_REDRAW : r;
}
static int uiMove(Ui& u, float x, float y) {
    bool bar = u.mx > UIW - 24; u.mx = x; u.my = y;
    if (u.drag == DRAG_BAR) { float th = UIH * UIH / u.len; return uiScroll(u, (y - u.grip - 6) / (UIH - 12 - th) * uiMax(u)); }
    if (u.drag >= 0) { for (int i = 0; i < u.n; i++) if (u.hit[i].t == H_SLIDER && u.hit[i].id == u.drag) return uiSlide(u.hit[i], x); return UI_NONE; }
    int i = uiFind(u, x, y); if (i == u.hot) return bar != (x > UIW - 24) ? (int)UI_REDRAW : (int)UI_NONE;
    u.hot = i; return UI_REDRAW;
}
enum { K_NEXT, K_PREV, K_GO, K_LESS, K_MORE, K_ESC };
static void uiShow(Ui& u) {  // scroll so the focused element is in view
    if (u.page || u.shown || u.focus >= u.n) return;
    Hit& h = u.hit[u.focus]; float a = h.y + u.scr - 40, b = h.y + u.scr + h.h + 40;
    if (u.focus == 0) a = 0;
    if (a < u.scrTo) uiScroll(u, a); else if (b > u.scrTo + UIH) uiScroll(u, b - UIH);
}
static int uiKey(Ui& u, int k) {
    if (k == K_ESC) return u.page ? uiGo(u, 0) : (int)UI_CLOSE;
    bool had = u.keys; u.keys = true;
    if (!had && k != K_GO) { uiShow(u); return UI_REDRAW; }
    if (k == K_NEXT || k == K_PREV) { u.focus = (u.focus + (k == K_NEXT ? 1 : u.n - 1)) % (u.n ? u.n : 1); uiShow(u); return UI_REDRAW; }
    if (k == K_GO) return uiDo(u, u.focus);
    if (u.focus < u.n && u.hit[u.focus].t == H_SLIDER) {
        Setting& s = cfg[u.hit[u.focus].id]; int st = (s.hi - s.lo) / 50 > 1 ? (s.hi - s.lo) / 50 : 1;
        s.val = (int)clampf(s.val + (k == K_MORE ? st : -st), s.lo, s.hi); return u.hit[u.focus].id;
    }
    return UI_NONE;
}
