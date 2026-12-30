// Lager skrift.h: konturer og avstander fra en font, som korte heltall.
#include <CoreText/CoreText.h>
#include <CoreGraphics/CoreGraphics.h>
#include <stdio.h>
#include <vector>
#include <cmath>
using namespace std;
static vector<vector<int>> cs; static vector<int> cur; static CGPoint last, st;
static void line(CGPoint a, CGPoint b) { if (a.x == b.x && a.y == b.y) return; for (double v : {(a.x + b.x) / 2, (a.y + b.y) / 2, b.x, b.y}) cur.push_back(lround(v)); }
static void app(void*, const CGPathElement* e) {
    auto p = e->points;
    if (e->type == kCGPathElementMoveToPoint) { cur = {(int)lround(p[0].x), (int)lround(p[0].y)}; st = last = p[0]; }
    else if (e->type == kCGPathElementAddLineToPoint) { line(last, p[0]); last = p[0]; }
    else if (e->type == kCGPathElementAddQuadCurveToPoint) { for (int i = 0; i < 2; i++) { cur.push_back(lround(p[i].x)); cur.push_back(lround(p[i].y)); } last = p[1]; }
    else if (e->type == kCGPathElementCloseSubpath) { line(last, st); cs.push_back(cur); }
    else { fprintf(stderr, "kubisk\n"); exit(1); }
}
int main(int, char** v) {
    CFURLRef u = CFURLCreateFromFileSystemRepresentation(0, (const UInt8*)v[1], strlen(v[1]), false);
    CGDataProviderRef dp = CGDataProviderCreateWithURL(u); CGFontRef g = CGFontCreateWithDataProvider(dp); CTFontRef f = CTFontCreateWithGraphicsFont(g, 1000, 0, 0);
    const char16_t* set = u" ABCDEFGHIJKLMNOPQRSTUVWXYZÆØÅabcdefghijklmnopqrstuvwxyzæøå0123456789-.,"; int n = 0; while (set[n]) n++;
    vector<CGGlyph> gl(n); if (!CTFontGetGlyphsForCharacters(f, (const UniChar*)set, gl.data(), n)) { fprintf(stderr, "mangler tegn\n"); return 1; }
    vector<double> adv(n);
    { vector<CGSize> a(n); CTFontGetAdvancesForGlyphs(f, kCTFontOrientationDefault, gl.data(), a.data(), n); for (int i = 0; i < n; i++) adv[i] = a[i].width; }
    vector<int> pts, off; 
    for (int i = 0; i < n; i++) { off.push_back(pts.size()); cs.clear(); if (CGPathRef p = CTFontCreatePathForGlyph(f, gl[i], 0)) CGPathApply(p, 0, app); for (auto& c : cs) { pts.push_back((c.size() - 2) / 4); pts.insert(pts.end(), c.begin(), c.end()); } pts.push_back(0); }
    printf("// Laget fra Marcellus-Regular.ttf (SIL Open Font License 1.1, se OFL.txt). Ikke rediger for hånd.\n#pragma once\n");
    printf("static const wchar_t fontSet[] = L\""); for (int i = 0; i < n; i++) set[i] < 128 ? printf("%c", (char)set[i]) : printf("\\x%04x\" L\"", set[i]); printf("\";\n");
    printf("static const short fontAdv[] = {"); for (double a : adv) printf("%ld,", lround(a)); printf("};\nstatic const unsigned short fontOff[] = {"); for (int o : off) printf("%d,", o);
    printf("};\nstatic const short fontPts[] = {"); for (size_t i = 0; i < pts.size(); i++) printf("%s%d,", i % 40 ? "" : "\n", pts[i]);
    printf("\n};\nstatic const struct { unsigned char a, b; short k; } fontKern[] = {"); int kc = 0;
    for (int i = 0; i < n; i++) for (int j = 0; j < n; j++) {
        UniChar two[2] = {set[i], set[j]}; CFStringRef s = CFStringCreateWithCharacters(0, two, 2); const void *k[] = {kCTFontAttributeName}, *va[] = {f};
        CFDictionaryRef d = CFDictionaryCreate(0, k, va, 1, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks); CFAttributedStringRef as = CFAttributedStringCreate(0, s, d); CTLineRef l = CTLineCreateWithAttributedString(as);
        double w = CTLineGetTypographicBounds(l, 0, 0, 0); int kk = lround(w - adv[i] - adv[j]);
        if (abs(kk) >= 8 && abs(kk) < 300 && CTLineGetGlyphCount(l) == 2) { printf("{%d,%d,%d},", i, j, kk); kc++; }
        CFRelease(l); CFRelease(as); CFRelease(d); CFRelease(s);
    }
    printf("};\n"); fprintf(stderr, "%d tegn, %zu tall, %d par, versalhoyde %.0f x-hoyde %.0f\n", n, pts.size(), kc, CTFontGetCapHeight(f), CTFontGetXHeight(f));
}
