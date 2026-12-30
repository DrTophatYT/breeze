// Tester core.h på hvilken som helst maskin: clang++ -std=c++17 test.cpp && ./a.out ut.bmp
#include "../core.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int bad;
#define OK(x) do { if (!(x)) { bad++; printf("FEIL linje %d: %s\n", __LINE__, #x); } } while (0)
int main(int, char** v) {
    float c[5], s[5], o[5];
    for (int i = 0; i < 5; i++) c[i] = 48 * (i + .5f);
    dockTargets(5, c, 44, c[2], 1.3f, 130, 1, 0, 1, s, o);  // samme tall som i nettleserversjonen
    float ws[] = {1.048f, 1.21f, 1.3f, 1.21f, 1.048f}, wo[] = {-16.9f, -11.2f, 0, 11.2f, 16.9f};
    for (int i = 0; i < 5; i++) { OK(fabsf(s[i] - ws[i]) < .002f); OK(fabsf(o[i] - wo[i]) < .1f); }
    dockTargets(5, c, 44, c[2], 1.3f, 130, 1, 0, 0, s, o);
    for (int i = 0; i < 5; i++) { OK(s[i] == 1); OK(o[i] == 0); }
    GenieGeo g = {60, 40, 800, 500, 700, 660, 24};
    const int N = 96;
    for (int k = 0; k <= 200; k++) {
        float tt = k / 200.f; GenieStrip p = {};
        for (int i = 0; i < N; i++) {
            GenieStrip q = genieStrip(g, i, N, tt);
            OK(q.b >= q.t); OK(q.r > q.l);
            if (i) OK(q.t == p.b);
            OK(q.t >= 40 && q.b <= 660);
            p = q;
        }
    }
    GenieStrip a = genieStrip(g, 0, N, 0), z = genieStrip(g, N - 1, N, 0), e = genieStrip(g, 0, N, 1);
    OK(a.l == 60 && a.t == 40 && a.r == 860 && z.b == 540); OK(e.t == 660 && e.b == 660);
    {   // the light edge: nothing inside or outside the shape, the same left and right, brighter at the top
        static uint32_t px[200 * 60]; Canvas c = {px, 200, 60}; int lit = 0;
        rimRound(c, 10, 6, 190, 54, 18, 1.5f, 0xffffff, .8f, .2f);
        for (int y = 0; y < 60; y++) for (int x = 0; x < 200; x++) {
            uint32_t p = px[y * 200 + x]; lit += p != 0; OK(p == px[y * 200 + 199 - x]);
            if (x < 9 || x > 190 || y < 5 || y > 54) OK(!p);
            if (x > 30 && x < 170 && y > 8 && y < 51) OK(!p);
            if (y > 25 && y < 35 && x > 13 && x < 186) OK(!p);
        }
        OK(lit > 400 && lit < 1400); OK((px[6 * 200 + 100] >> 24) > 180 && (px[53 * 200 + 100] >> 24) < 70); OK(!px[6 * 200 + 11] && px[30 * 200 + 10]);
    }
    {   // the list of pins: two whole entries and the end mark, then damaged ones
        uint8_t p[] = {0, 8,0,0,0, 6,0,'a','b','c','d', 0,0,   0, 10,0,0,0, 4,0,1,2, 4,0,3,4, 0,0,   0xff};
        int n = sizeof p, at = 0, pos = 0;
        OK(nextPin(p, n, at, pos) && pos == 5 && at == 13); OK(nextPin(p, n, at, pos) && pos == 18 && at == 28); OK(!nextPin(p, n, at, pos));
        for (int cut = 0; cut < n; cut++) { at = 0; int k = 0; while (nextPin(p, cut, at, pos)) k++; OK(k == (cut >= 28) + (cut >= 13)); }  // cut short
        srand(1); for (int i = 0; i < 200000; i++) { uint8_t q[29]; memcpy(q, p, n); for (int j = 0; j < 3; j++) q[rand() % n] = (uint8_t)rand(); at = 0; int k = 0; while (nextPin(q, n, at, pos)) { OK(pos >= 5 && at <= n && at > pos); k++; } OK(k <= 4); }
        const wchar_t* up = L"C:\\Users\\a\\AppData\\Local\\Discord\\Update.exe";
        OK(inFolderOf(L"c:\\users\\A\\appdata\\local\\discord\\app-1.0\\Discord.exe", up)); OK(!inFolderOf(L"C:\\Users\\a\\AppData\\Local\\DiscordX\\a.exe", up)); OK(!inFolderOf(L"C:\\x.exe", L"C:\\y.exe")); OK(!inFolderOf(L"", up));
    }
    {   // smaller by averaging: one color stays the same, and half black and half white becomes gray
        static uint32_t big[48 * 48], sm[26 * 26];
        for (auto& p : big) p = 0x80402010;
        shrink(big, 48, sm, 26); for (uint32_t p : sm) OK(p == 0x80402010);
        for (int i = 0; i < 48 * 48; i++) big[i] = i % 48 % 2 ? 0xffffffff : 0xff000000;
        shrink(big, 48, sm, 24); for (int i = 0; i < 24 * 24; i++) OK(sm[i] == 0xff808080);
    }
    OK(over(0xff112233, 0) == 0xff112233); OK(over(0xff112233, 0xff445566) == 0xff445566); OK(over(0, 0x80404040) == 0x80404040);
    for (int i = 0; i < 100000; i++) {  // premultiplisert farge må aldri overstige alfa
        uint32_t d = premul(rand(), (rand() % 256) / 255.f), q = premul(rand(), (rand() % 256) / 255.f), r = over(d, q), A = r >> 24;
        OK(((r >> 16) & 255) <= A + 1 && ((r >> 8) & 255) <= A + 1 && (r & 255) <= A + 1);
    }
    // Window cards: inside the card, no overlaps, titles have room, and large sets shrink until they fit.
    for (int n = 1; n <= 24; n++) for (int m = 0; m < 3; m++) {
        float asp[24], W, H, mw = m == 2 ? 700 : 1700, mh = m == 1 ? 170 : 860; Cell d[24];
        for (int i = 0; i < n; i++) asp[i] = i % 5 == 3 ? .3f : i % 7 == 6 ? 4.f : 1.2f + i % 3 * .3f;
        deckLayout(n, asp, m == 1 ? 210 : 240, 14, 26, mw, mh, d, &W, &H);
        OK(n > 16 || (W <= mw + 1 && H <= mh + 1));
        for (int i = 0; i < n; i++) {
            Cell f = deckFit(d[i], asp[i]); OK(d[i].x >= 13.5f && d[i].x + d[i].w <= W - 13.5f && d[i].y >= 39 && d[i].y + d[i].h <= H - 13);
            OK(f.w <= d[i].w + .1f && f.h <= d[i].h + .1f && fabsf(f.w / f.h - asp[i]) < .01f);
            for (int j = 0; j < i; j++) OK(d[i].x >= d[j].x + d[j].w + 13 || d[j].x >= d[i].x + d[i].w + 13 || d[i].y - 26 >= d[j].y + d[j].h || d[j].y - 26 >= d[i].y + d[i].h);
        }
    }
    {   // Wallpaper color: the vivid part wins over gray, gray stays gray, and the glass keeps text readable.
        uint32_t q[100]; for (int i = 0; i < 100; i++) q[i] = i < 25 ? 0xff2050d0 : 0xff707274;
        uint32_t a = pickColor(q, 100); OK((a & 255) > 180 && (a >> 16 & 255) < 60);
        for (auto& e : q) e = 0xff606060; a = pickColor(q, 100); OK(a == 0x606060);
        for (int i = 0; i < 20000; i++) { uint32_t c0 = rand() & 0xffffff; for (int l = 0; l < 2; l++) { uint32_t t = glassTint(c0, l); float y = .3f * (t >> 16 & 255) + .59f * (t >> 8 & 255) + .11f * (t & 255); OK(l ? y > 198 : y < 80); } }
    }
    {   // Reflection: fades downward and never writes above the line.
        uint32_t im[16 * 16], out[40 * 40] = {}; for (auto& e : im) e = 0xffffffff; Canvas o2 = {out, 40, 40};
        blitMirror(o2, im, 16, 5, 20, 16, 10, .5f); OK(!out[19 * 40 + 10]); int last = 256; for (int y = 20; y < 30; y++) { int A = out[y * 40 + 10] >> 24; OK(A <= last); last = A; } OK(out[20 * 40 + 10] >> 24 > 90 && !(out[31 * 40 + 10] >> 24));
    }
    // Bilde: dokk med forstørring og genie på tre tidspunkter
    const int W = 1000, H = 720; Canvas cv = {(uint32_t*)malloc(W * H * 4), W, H};
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) cv.px[y * W + x] = 0xff000000 | (40 + x / 12) << 16 | (50 + y / 14) << 8 | (150 - x / 14);
    float tt[3] = {.25f, .5f, .75f};
    for (int k = 0; k < 3; k++) { GenieGeo h = {40.f + 320 * k, 60, 280, 300, 500, 660, 14};
        for (int i = 0; i < N; i++) { GenieStrip q = genieStrip(h, i, N, tt[k]); fillRound(cv, q.l, q.t, q.r, q.b, 0, i < 10 ? 0x202020 : i / 8 % 2 ? 0xe8e8e8 : 0xc8d4e8, .95f); } }
    fillRound(cv, 0, H - 48, W, H, 0, 0x202020, .4f);
    const int S = 39; uint32_t ic[5][S * S]; uint32_t col[] = {0x4cc2ff, 0xf3b63f, 0x3f7de0, 0x4caf73, 0xd9574a};
    memset(ic, 0, sizeof ic);
    for (int i = 0; i < 5; i++) { Canvas t = {ic[i], S, S}; fillRound(t, 2, 2, S - 2, S - 2, 9, col[i], 1); fillRound(t, 11, 11, S - 11, S - 11, 4, 0xffffff, .85f); }
    for (int i = 0; i < 5; i++) c[i] = 500 + 46 * (i - 2);
    dockTargets(5, c, 46, 500, 1.5f, 130, 1, 0, 1, s, o);
    for (int i = 0; i < 5; i++) { float z = 26 * s[i], x = c[i] + o[i]; blit(cv, ic[i], S, x - z / 2, H - 11 - z, z); fillRound(cv, x - 3, H - 5, x + 3, H - 2, 1.5f, 0x60cdff, 1); }
    if (v[1]) { FILE* f = fopen(v[1], "wb"); unsigned char h[54] = {'B', 'M'}; int sz = 54 + W * H * 4, off = 54, hs = 40, w = W, nh = -H; memcpy(h + 2, &sz, 4); memcpy(h + 10, &off, 4); memcpy(h + 14, &hs, 4); memcpy(h + 18, &w, 4); memcpy(h + 22, &nh, 4); h[26] = 1; h[28] = 32; fwrite(h, 1, 54, f); fwrite(cv.px, 4, W * H, f); fclose(f); }
    printf(bad ? "%d feil\n" : "alle tester ok\n", bad); return bad != 0;
}
