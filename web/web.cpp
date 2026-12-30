// Broen mellom ui.h/core.h og nettleseren. Samme kode som i Windows-programmet.
#include "../ui.h"
#include <stdlib.h>
#define EXP(n) extern "C" __attribute__((export_name(#n)))
extern "C" __attribute__((import_module("env"), import_name("text"))) void jsText(const wchar_t*, int, float, float, float, float, float, int, uint32_t, int);
static void text(void*, const wchar_t* t, float x, float y, float w, float h, float px, int wt, uint32_t rgb, int al, bool) { jsText(t, (int)wcslen(t), x, y, w, h, px, wt, rgb, al); }
static Ui u; static Pen pen; static float f[300]; static int out[4];
EXP(init) uint32_t* init(float k, int w, int h) { free(pen.c.px); pen = Pen{{(uint32_t*)calloc(w * h, 4), w, h}, k, text, 0, 1, 0, 0}; return pen.c.px; }
EXP(done) void done() { free(pen.c.px); pen.c.px = 0; }
EXP(open) void open(int light, int autorun, int calm) { u = Ui{}; u.hot = u.drag = -1; u.light = light; u.autorun = autorun; u.calm = calm; uiStep(u, 0); }
EXP(theme) void theme(int l) { u.light = l; }
EXP(step) int step(float dt) { return uiStep(u, dt); }
EXP(paint) void paint() {
    uiPaint(u, pen);
    for (int i = 0; i < pen.c.w * pen.c.h; i++) { uint32_t p = pen.c.px[i]; pen.c.px[i] = (p & 0xff00ff00) | (p >> 16 & 255) | (p & 255) << 16; }  // BGRA til RGBA
}
EXP(down) int down(float x, float y) { return uiDown(u, x, y); }
EXP(move) int move(float x, float y) { return uiMove(u, x, y); }
EXP(up) int up() { int d = u.drag; u.drag = -1; return d >= 0; }
EXP(leave) int leave() { return uiLeave(u) == UI_REDRAW; }
EXP(wheel) int wheel(float d) { return uiScroll(u, u.scrTo + d); }
EXP(slider) int slider(float x, float y) { int i = uiFind(u, x, y); return (i >= 0 && u.hit[i].t == H_SLIDER) || x > UIW - 18; }
// n pixels (RGBA) in buf() -> the wallpaper's color; tint: the same made calm enough for glass
EXP(pixels) uint32_t* pixels() { static uint32_t p[4096]; return p; }
EXP(pick) uint32_t pick(int n) { uint32_t* p = pixels(); for (int i = 0; i < n; i++) p[i] = (p[i] & 0xff00ff00) | (p[i] >> 16 & 255) | (p[i] & 255) << 16; return pickColor(p, n); }
EXP(tint) uint32_t tint(uint32_t rgb, int light) { return glassTint(rgb, light); }
// Proportions in f[0..n), cells out in f[24 + 4i], card size in f[120], f[121]
EXP(deck) void deck(int n, float size, float maxW, float maxH) { Cell c[24]; deckLayout(n, f, size, 14, 26, maxW, maxH, c, f + 120, f + 121); for (int i = 0; i < n; i++) { float* o = f + 24 + 4 * i; o[0] = c[i].x; o[1] = c[i].y; o[2] = c[i].w; o[3] = c[i].h; } }
EXP(key) int key(int k) { return uiKey(u, k); }
EXP(hot) int hot() { return u.hot; }
EXP(autorun) int autorun() { return u.autorun; }
EXP(count) int count() { return NSET; }
EXP(get) int get(int i) { return cfg[i].val; }
EXP(set) void set(int i, int v) { cfg[i].val = v < cfg[i].lo ? cfg[i].lo : v > cfg[i].hi ? cfg[i].hi : v; }
// Dokk: f[0..n) er sentrene. Svaret er skala i f[100..] og flytting i f[200..].
EXP(buf) float* buf() { return f; }
EXP(dock) void dock(int n, float slot, float mouse, float k) { dockTargets(n > 99 ? 99 : n, f, slot, mouse, C(MAGON) ? C(MAG) / 100.f : 1, C(RADIUS), C(SPACE) / 100.f, C(CURVE), k, f + 100, f + 200); }
EXP(strip) int* strip(float L, float T, float W, float H, float dx, float dy, float neck, int i, int n, float tt) {
    GenieGeo g = {L, T, W, H, dx, dy, neck}; GenieStrip s = genieStrip(g, i, n, tt); out[0] = s.l; out[1] = s.t; out[2] = s.r; out[3] = s.b; return out;
}
