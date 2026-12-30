// Tegner Breeze-vinduet på en Mac, tester klikk og taster, og lager programikonet.
// clang++ -std=c++17 vis.cpp -framework CoreText -framework CoreGraphics -framework CoreFoundation -o vis && ./vis ut
#include <initializer_list>
#include "../ui.h"
#include <CoreGraphics/CoreGraphics.h>
#include <CoreText/CoreText.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int bad;
#define OK(x) do { if (!(x)) { bad++; printf("FEIL linje %d: %s\n", __LINE__, #x); } } while (0)
static CGContextRef cg; static int H; static float K = 2;
static void text(void*, const wchar_t* t, float x, float y, float w, float h, float px, int wt, uint32_t rgb, int al, bool) {
    CFStringRef s = CFStringCreateWithBytes(0, (const UInt8*)t, wcslen(t) * 4, kCFStringEncodingUTF32LE, false);
    CTFontRef f = CTFontCreateWithName(wt == 300 ? CFSTR("HelveticaNeue-Light") : wt == 600 ? CFSTR("HelveticaNeue-Medium") : CFSTR("HelveticaNeue"), px, 0);
    CGColorRef c = CGColorCreateSRGB((rgb >> 16 & 255) / 255., (rgb >> 8 & 255) / 255., (rgb & 255) / 255., 1);
    const void *k[] = {kCTFontAttributeName, kCTForegroundColorAttributeName}, *v[] = {f, c};
    CFDictionaryRef d = CFDictionaryCreate(0, k, v, 2, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    CFAttributedStringRef as = CFAttributedStringCreate(0, s, d); CTLineRef l = CTLineCreateWithAttributedString(as);
    double a, de, tw = CTLineGetTypographicBounds(l, &a, &de, 0);
    if (tw > w * 1.0) { bad++; printf("FEIL: teksten er for bred (%.0f > %.0f): %ls\n", tw / K, w / K, t); }
    CGContextSetTextPosition(cg, x + (al == 2 ? w - tw : al ? (w - tw) / 2 : 0), H - (y + h / 2 + (a - de) / 2)); CTLineDraw(l, cg);
    CFRelease(l); CFRelease(as); CFRelease(d); CFRelease(c); CFRelease(f); CFRelease(s);
}
static void bmp(const char* n, Canvas& c) { FILE* f = fopen(n, "wb"); unsigned char h[54] = {'B', 'M'}; int v[] = {54 + c.w * c.h * 4, 54, 40, c.w, -c.h}; memcpy(h + 2, v, 4); memcpy(h + 10, v + 1, 4); memcpy(h + 14, v + 2, 12); h[26] = 1; h[28] = 32; fwrite(h, 1, 54, f); fwrite(c.px, 4, c.w * c.h, f); fclose(f); }
static Canvas cv; static Pen pen;
static void paint(Ui& u) { for (int i = 0; i < 900 && uiStep(u, 1 / 120.f); i++) if (u.shown != u.page || !i) uiPaint(u, pen); uiPaint(u, pen); }
static int click(Ui& u, int t, int id, int arg = 0) { for (int i = 0; i < u.n; i++) if (u.hit[i].t == t && u.hit[i].id == id && u.hit[i].arg == arg) { Hit h = u.hit[i]; int r = uiDown(u, h.x + h.w / 2, h.y + h.h / 2); u.drag = -1; paint(u); return r; } return -99; }
static void ico(const char* n) {
    int sz[] = {16, 24, 32, 48}; FILE* f = fopen(n, "wb"); unsigned short hd[] = {0, 1, 4}; fwrite(hd, 2, 3, f); int off = 6 + 16 * 4;
    for (int s : sz) { int m = (s + 31) / 32 * 4 * s, len = 40 + s * s * 4 + m; unsigned char e[16] = {(unsigned char)s, (unsigned char)s, 0, 0, 1, 0, 32, 0}; memcpy(e + 8, &len, 4); memcpy(e + 12, &off, 4); fwrite(e, 1, 16, f); off += len; }
    for (int s : sz) {
        Canvas c = {(uint32_t*)calloc(s * s, 4), s, s}; fillRound(c, 0, 0, s, s, s * .24f, 0x14776d, 1); drawMark(c, s * .1f, s * .08f, s * .84f, 0xffffff);
        int h[10] = {40, s, s * 2, 1 | 32 << 16}; fwrite(h, 4, 10, f);
        for (int y = s - 1; y >= 0; y--) for (int x = 0; x < s; x++) { uint32_t p = c.px[y * s + x], a = p >> 24; if (a) p = a << 24 | ((p >> 16 & 255) * 255 / a) << 16 | ((p >> 8 & 255) * 255 / a) << 8 | (p & 255) * 255 / a; fwrite(&p, 4, 1, f); }
        for (int i = 0; i < (s + 31) / 32 * 4 * s; i++) fputc(0, f);
        free(c.px);
    }
    fclose(f);
}
int main(int, char** v) {
    if (v[1] && v[2]) {  // merket i stor størrelse
        Canvas c = {(uint32_t*)calloc(700 * 260, 4), 700, 260}; fillRound(c, 0, 0, 700, 260, 0, 0x808080, 1); int x = 10;
        int zs[] = {240, 128, 64, 48, 32, 24, 16}; for (int s : zs) { fillRound(c, x, 10, x + s, 10 + s, s * .24f, 0x14776d, 1); drawMark(c, x + s * .1f, 10 + s * .08f, s * .84f, 0xffffff); x += s + 12; }
        char f[600]; snprintf(f, 600, "%s/merke.bmp", v[1]); bmp(f, c); return 0;
    }
    char n[600]; int W = UIW * K; H = UIH * K; cv = Canvas{(uint32_t*)calloc(W * H, 4), W, H};
    CGColorSpaceRef cs = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    cg = CGBitmapContextCreate(cv.px, W, H, 8, W * 4, cs, (uint32_t)kCGImageAlphaPremultipliedFirst | (uint32_t)kCGBitmapByteOrder32Little);
    pen = Pen{cv, K, text, 0, 1, 0, 0};
    Ui u = {}; u.hot = u.drag = -1; paint(u);
    auto shot = [&](const char* k) { paint(u); snprintf(n, 600, "%s/%s.bmp", v[1], k); bmp(n, cv); };
    for (auto& d : addons) OK(!C(d.on));  // a new install: every add-on off, blurred glass
    OK(C(GLASS) == 1 && C(START) && C(CLOCK)); shot("ny");
    for (int i : {MAGON, GENIE, PREV, WALL, EDGE, REFL, ROLL}) C(i) = 1;
    uiSnap(u);
    shot("hjem");
    OK(click(u, H_SWITCH, GENIE) == GENIE && !C(GENIE) && u.page == 0);
    u.light = true; shot("hjem-lys"); u.light = false;
    OK(click(u, H_SWITCH, GENIE) == GENIE && C(GENIE));
    OK(uiDown(u, 200, 200) == UI_REDRAW && u.page == 1); paint(u); shot("ikoner");
    for (int i = 0; i < u.n; i++) if (u.hit[i].t == H_SLIDER && u.hit[i].id == MAG) { Hit h = u.hit[i]; OK(uiDown(u, h.x + h.w - 1, h.y + 5) == MAG && C(MAG) == 220); OK(uiMove(u, 0, 0) == MAG && C(MAG) == 100); u.drag = -1; }
    OK(click(u, H_SEG, CURVE, 2) == CURVE && C(CURVE) == 2);
    OK(click(u, H_RESET, 0) == UI_ALL && C(MAG) == 150 && C(CURVE) == 0);
    OK(click(u, H_BACK, 0) == UI_REDRAW && u.page == 0);
    OK(uiKey(u, K_NEXT) == UI_REDRAW && u.focus == 0); paint(u); OK(uiKey(u, K_NEXT) == UI_REDRAW && u.focus == 1); paint(u); OK(uiKey(u, K_NEXT) == UI_REDRAW && u.focus == 2); paint(u);
    OK(uiKey(u, K_GO) == MAGON && !C(MAGON)); shot("tastatur"); OK(uiKey(u, K_GO) == MAGON && C(MAGON));
    // Scrolling: the wheel moves the list, stops at both ends, and Tab brings hidden cards into view.
    u.keys = false; int part = 0;
    while (u.scrTo < uiMax(u)) { uiScroll(u, u.scrTo + 430); snprintf(n, 600, "del%d", ++part); char m[600]; snprintf(m, 600, "%s", n); shot(m); if (part > 5) break; }
    OK(u.scr == uiMax(u) && uiScroll(u, 1e6f) == UI_NONE);
    for (auto& a : addons) if (!C(a.on)) { OK(click(u, H_SWITCH, a.on) == a.on && C(a.on)); }
    uiScroll(u, 860); shot("alle-paa");
    for (auto& a : addons) if (!cfg[a.on].def) C(a.on) = 0;
    uiScroll(u, 0); paint(u); u.keys = true; u.focus = 0;
    for (int i = 0; i < 24; i++) { uiKey(u, K_NEXT); paint(u); Hit h = u.hit[u.focus]; OK(h.y >= 0 && h.y + h.h <= UIH); }
    uiScroll(u, 0); paint(u);
    OK(uiDown(u, UIW - 5, UIH - 8) == UI_REDRAW && u.drag == DRAG_BAR); paint(u); OK(u.scr > uiMax(u) * .9f); uiMove(u, UIW - 5, 0); paint(u); OK(u.scr == 0); u.drag = -1; uiLeave(u);
    for (int k = 1; k <= NADD; k++) { uiGo(u, k); u.keys = false; paint(u); }
    uiGo(u, 9); shot("glow-side"); uiGo(u, 0); paint(u); u.keys = true; u.focus = 0;
    { Ui a = {}; a.hot = a.drag = -1; paint(a); for (int k = 0; k < NADD; k++) a.play[k] = .22f; uiPaint(a, pen); a.scr = a.scrTo = 330; uiPaint(a, pen); snprintf(n, 600, "%s/spill.bmp", v[1]); bmp(n, cv); }
    uiGo(u, PAGE_DOCK); u.keys = false; u.light = true; shot("dokk"); u.light = false;
    OK(uiKey(u, K_ESC) == UI_REDRAW && u.page == 0); paint(u); OK(uiKey(u, K_ESC) == UI_CLOSE);
    OK(u.n <= 40);
    // Overgangen er jevn: aldri forbi målet, og like lang ved 60 og 240 bilder i sekundet.
    float hzs[] = {60, 240}; for (float hz : hzs) {
        Ui a = {}; a.hot = a.drag = -1; C(GENIE) = 0; uiSnap(a); C(GENIE) = 1; float last = 0; int n = 0; bool mono = true;
        while (uiStep(a, 1 / hz) && n < 2000) { mono &= a.sw[GENIE] >= last - 1e-6f && a.sw[GENIE] <= 1.0001f; last = a.sw[GENIE]; n++; }
        OK(mono); OK(a.sw[GENIE] == 1); OK(n / hz > .25f && n / hz < 1); printf("%.0f Hz: %.0f ms\n", hz, n / hz * 1000);
    }
    { Ui a = {}; a.hot = a.drag = -1; a.calm = true; uiSnap(a); uiGo(a, 1); OK(!uiStep(a, .01f) && a.shown == 1 && a.pt == 1); }
    u.hot = -1; uiSnap(u); C(MAGON) = 0; for (int i = 0; i < 9; i++) uiStep(u, 1 / 120.f); uiPaint(u, pen); snprintf(n, 600, "%s/midt.bmp", v[1]); bmp(n, cv); C(MAGON) = 1;
    ico("breeze.ico");
    printf(bad ? "%d feil\n" : "vindustester ok\n", bad); return bad != 0;
}
