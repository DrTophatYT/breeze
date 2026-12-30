// Ren matematikk og tegning uten Windows-kall, slik at det kan testes hvor som helst.
#pragma once
#include <math.h>
#include <stdint.h>

static inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

// --- Ikonforstørring -------------------------------------------------------
static inline float dockFalloff(float q, int curve) {
    if (q >= 1) return 0;
    if (curve == 1) return 1 - q;
    if (curve == 2) return (1 - q) * (1 - q) * (1 - q);
    return (cosf(q * 3.14159265f) + 1) / 2;
}

// Målverdier for skala og sideveis flytting. mag er 1.0 eller mer, k er 0..1 (inn/ut).
static inline void dockTargets(int n, const float* center, float slot, float mouse, float mag,
                               float radius, float spacing, int curve, float k, float* scale, float* off) {
    float sum = 0, cum = 0;
    for (int i = 0; i < n; i++) {
        scale[i] = 1 + (mag - 1) * dockFalloff(fabsf(mouse - center[i]) / radius, curve) * k;
        sum += (scale[i] - 1) * slot * spacing;
    }
    for (int i = 0; i < n; i++) {
        float e = (scale[i] - 1) * slot * spacing;
        off[i] = cum + e / 2 - sum / 2;
        cum += e;
    }
}

// --- Genie -----------------------------------------------------------------
struct GenieGeo { float L, T, W, H, dx, dy, neck; };  // vindu, målpunkt og halsbredde
struct GenieStrip { int l, t, r, b; };

static inline float genieMorph(float v, float tt) {
    const float S = .65f;
    float m = clampf(tt * (1 + S) - (1 - v) * S, 0, 1);
    return m * m * (3 - 2 * m);
}
static inline int iround(float v) { return (int)floorf(v + .5f); }

// Stripe i av n. Naboer deler kant, så det blir aldri glipper.
static inline GenieStrip genieStrip(const GenieGeo& g, int i, int n, float tt) {
    float v0 = (float)i / n, v1 = (float)(i + 1) / n, vm = (v0 + v1) / 2;
    float y0 = g.T + g.H * v0, y1 = g.T + g.H * v1;
    y0 += (g.dy - y0) * genieMorph(v0, tt);
    y1 += (g.dy - y1) * genieMorph(v1, tt);
    float m = genieMorph(vm, tt), w = g.W + (g.neck - g.W) * m, c = g.L + g.W / 2;
    c += (g.dx - c) * m;
    GenieStrip s = {iround(c - w / 2), iround(y0), iround(c + w / 2), iround(y1)};
    return s;
}
static inline float genieAlpha(float tt) { return tt > .8f ? (1 - tt) / .2f : 1; }

// --- Tegning, forhåndsmultiplisert BGRA ------------------------------------
struct Canvas { uint32_t* px; int w, h; };

static inline uint32_t premul(uint32_t rgb, float a) {
    uint32_t A = (uint32_t)(clampf(a, 0, 1) * 255 + .5f);
    uint32_t r = ((rgb >> 16) & 255) * A / 255, g = ((rgb >> 8) & 255) * A / 255, b = (rgb & 255) * A / 255;
    return A << 24 | r << 16 | g << 8 | b;
}
static inline uint32_t over(uint32_t d, uint32_t s) {
    uint32_t ia = 255 - (s >> 24);
    uint32_t rb = (d & 0xff00ff) * ia + 0x800080, ag = ((d >> 8) & 0xff00ff) * ia + 0x800080;
    rb = ((rb + ((rb >> 8) & 0xff00ff)) >> 8) & 0xff00ff;
    ag = (ag + ((ag >> 8) & 0xff00ff)) & 0xff00ff00;
    return s + (rb | ag);
}
static inline uint32_t mix(uint32_t a, uint32_t b, uint32_t t) {  // t 0..256
    uint32_t rb = (((a & 0xff00ff) * (256 - t) + (b & 0xff00ff) * t) >> 8) & 0xff00ff;
    uint32_t ag = (((a >> 8) & 0xff00ff) * (256 - t) + ((b >> 8) & 0xff00ff) * t) & 0xff00ff00;
    return rb | ag;
}
static inline void fillRound(Canvas& c, float x0, float y0, float x1, float y1, float r, uint32_t rgb, float a) {
    for (int y = (int)clampf(floorf(y0), 0, c.h); y < (int)clampf(ceilf(y1), 0, c.h); y++) {
        // Midten av raden er alltid helt dekket, så bare kantene trenger å regnes ut.
        bool full = y >= y0 + 1 && y + 1 <= y1 - 1;
        float in = y >= y0 + r + 1 && y + 1 <= y1 - r - 1 ? 0 : r;  // between the corners only the outermost points are partly covered
        int m0 = full ? (int)ceilf(x0 + in + 1) : 1 << 30, m1 = (int)floorf(x1 - in - 1);
        uint32_t solid = premul(rgb, a);
        for (int x = (int)clampf(floorf(x0), 0, c.w); x < (int)clampf(ceilf(x1), 0, c.w); x++) {
            if (x >= m0 && x < m1) {
                uint32_t* d = c.px + y * c.w; int e = m1 < c.w ? m1 : c.w;
                if (solid >> 24 == 255) for (; x < e; x++) d[x] = solid; else for (; x < e; x++) d[x] = over(d[x], solid);
                x--; continue;
            }
            float px = x + .5f, py = y + .5f;
            float qx = fabsf(px - (x0 + x1) / 2) - (x1 - x0) / 2 + r, qy = fabsf(py - (y0 + y1) / 2) - (y1 - y0) / 2 + r;
            float ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0;
            float d = sqrtf(ox * ox + oy * oy) + (qx > qy ? (qx < 0 ? qx : 0) : (qy < 0 ? qy : 0)) - r;
            float cov = clampf(.5f - d, 0, 1);
            if (cov > 0) c.px[y * c.w + x] = over(c.px[y * c.w + x], premul(rgb, a * cov));
        }
    }
}
// A thin light edge just inside a rounded shape, brighter at the top than at the bottom, as on real glass.
static inline void rimRound(Canvas& c, float x0, float y0, float x1, float y1, float r, float w, uint32_t rgb, float top, float bottom) {
    for (int y = (int)clampf(floorf(y0), 0, c.h); y < (int)clampf(ceilf(y1), 0, c.h); y++) {
        float py = y + .5f, a = top + (bottom - top) * clampf((py - y0) / (y1 - y0), 0, 1), keep = fmaxf(r, w) + 1;
        bool mid = py > y0 + w + 1 && py < y1 - w - 1;  // nothing to draw between the sides
        for (int x = (int)clampf(floorf(x0), 0, c.w); x < (int)clampf(ceilf(x1), 0, c.w); x++) {
            if (mid && x > x0 + keep && x + 1 < x1 - keep) { x = (int)(x1 - keep) - 1; mid = false; continue; }
            float qx = fabsf(x + .5f - (x0 + x1) / 2) - (x1 - x0) / 2 + r, qy = fabsf(py - (y0 + y1) / 2) - (y1 - y0) / 2 + r;
            float ox = qx > 0 ? qx : 0, oy = qy > 0 ? qy : 0, d = sqrtf(ox * ox + oy * oy) + fminf(fmaxf(qx, qy), 0) - r;
            float cov = clampf(.5f - d, 0, 1) - clampf(.5f - d - w, 0, 1);
            if (cov > 0) c.px[y * c.w + x] = over(c.px[y * c.w + x], premul(rgb, a * cov));
        }
    }
}
// Skalert bilde (bilineært) til et flytende rektangel. src er s x s punkter.
static inline void blit(Canvas& c, const uint32_t* src, int s, float x0, float y0, float size) {
    if (size < 1 || s < 2) return;
    int xa = (int)clampf(floorf(x0), 0, c.w), xb = (int)clampf(ceilf(x0 + size), 0, c.w);
    int ya = (int)clampf(floorf(y0), 0, c.h), yb = (int)clampf(ceilf(y0 + size), 0, c.h);
    float f = s / size;
    for (int y = ya; y < yb; y++) {
        float v = clampf((y + .5f - y0) * f - .5f, 0, s - 1.001f);
        int vi = (int)v; uint32_t vt = (uint32_t)((v - vi) * 256);
        float cy = clampf(y + 1 - y0, 0, 1) * clampf(y0 + size - y, 0, 1);
        const uint32_t *r0 = src + vi * s, *r1 = r0 + s;
        uint32_t* d = c.px + y * c.w;
        for (int x = xa; x < xb; x++) {
            float u = clampf((x + .5f - x0) * f - .5f, 0, s - 1.001f);
            int ui = (int)u; uint32_t ut = (uint32_t)((u - ui) * 256);
            uint32_t p = mix(mix(r0[ui], r0[ui + 1], ut), mix(r1[ui], r1[ui + 1], ut), vt);
            float cov = cy * clampf(x + 1 - x0, 0, 1) * clampf(x0 + size - x, 0, 1);
            if (cov < .999f) p = mix(0, p, (uint32_t)(cov * 256));
            if (p >> 24) d[x] = over(d[x], p);
        }
    }
}

// Makes a square picture smaller by averaging, so thin lines survive. a and b are the sides.
static inline void shrink(const uint32_t* src, int a, uint32_t* dst, int b) {
    float f = (float)a / b;
    for (int y = 0; y < b; y++) for (int x = 0; x < b; x++) {
        float y0 = y * f, y1 = y0 + f, x0 = x * f, x1 = x0 + f, sum[4] = {}, all = 0;
        for (int j = (int)y0; j < a && j < y1; j++) for (int i = (int)x0; i < a && i < x1; i++) {
            float w = (fminf(y1, j + 1.f) - fmaxf(y0, (float)j)) * (fminf(x1, i + 1.f) - fmaxf(x0, (float)i));
            uint32_t p = src[j * a + i]; all += w;
            for (int k = 0; k < 4; k++) sum[k] += w * (p >> (8 * k) & 255);
        }
        uint32_t o = 0; for (int k = 0; k < 4; k++) o |= (uint32_t)(sum[k] / all + .5f) << (8 * k);
        dst[y * b + x] = o;
    }
}

// The list of taskbar pins Windows keeps: for every pin a 0, the length in four bytes and a shell ID list, and 0xFF at the end.
// Finds the next ID list at or after `at` and checks that it is whole, so a list in another format is simply not used.
static inline bool nextPin(const uint8_t* p, int n, int& at, int& pos) {
    if (at + 5 > n || p[at]) return false;
    uint32_t len = p[at + 1] | p[at + 2] << 8 | p[at + 3] << 16 | (uint32_t)p[at + 4] << 24, o = 0;
    pos = at + 5;
    if (len < 4 || len > (uint32_t)(n - pos)) return false;
    for (;;) {
        if (o + 2 > len) return false;
        uint32_t w = p[pos + o] | p[pos + o + 1] << 8;
        if (!w) break;
        if (w < 3) return false;
        o += w;
    }
    if (!o || o + 2 != len) return false;
    at = pos + (int)len;
    return true;
}
// Is the file in the folder of the other one, or deeper? Upper and lower case count as the same.
static inline bool inFolderOf(const wchar_t* file, const wchar_t* other) {
    int e = -1; for (int i = 0; other[i]; i++) if (other[i] == '\\') e = i;
    if (e < 3) return false;
    for (int i = 0; i <= e; i++) { wchar_t a = file[i], b = other[i]; if (a >= 'A' && a <= 'Z') a += 32; if (b >= 'A' && b <= 'Z') b += 32; if (a != b) return false; }
    return true;
}

// Mirrored copy below y0 that fades out over `depth` points. Used by Reflections.
static inline void blitMirror(Canvas& c, const uint32_t* src, int s, float x0, float y0, float size, float depth, float alpha) {
    if (size < 1 || s < 2 || depth < 1) return;
    int xa = (int)clampf(floorf(x0), 0, c.w), xb = (int)clampf(ceilf(x0 + size), 0, c.w);
    float f = s / size;
    for (int y = (int)clampf(ceilf(y0), 0, c.h); y < c.h && y < y0 + depth; y++) {
        float d = (y + .5f - y0) / depth, v = clampf(s - (y + .5f - y0) * f - .5f, 0, s - 1.001f);
        uint32_t a = (uint32_t)(clampf(alpha * (1 - d) * (1 - d), 0, 1) * 256);
        int vi = (int)v; uint32_t vt = (uint32_t)((v - vi) * 256);
        const uint32_t *r0 = src + vi * s, *r1 = r0 + s;
        for (int x = xa; x < xb; x++) {
            float u = clampf((x + .5f - x0) * f - .5f, 0, s - 1.001f);
            int ui = (int)u; uint32_t ut = (uint32_t)((u - ui) * 256);
            uint32_t p = mix(0, mix(mix(r0[ui], r0[ui + 1], ut), mix(r1[ui], r1[ui + 1], ut), vt), a);
            if (p >> 24) c.px[y * c.w + x] = over(c.px[y * c.w + x], p);
        }
    }
}

// The color that stands out in a small picture: the strongest of 12 hues, or the average if it is mostly gray.
static inline uint32_t pickColor(const uint32_t* px, int n) {
    float w[12] = {}, c[12][3] = {}, all[3] = {}, total = 0; int seen = 0;
    for (int i = 0; i < n; i++) {
        if (px[i] >> 24 < 128) continue;
        float r = (px[i] >> 16 & 255) / 255.f, g = (px[i] >> 8 & 255) / 255.f, b = (px[i] & 255) / 255.f;
        float hi = fmaxf(r, fmaxf(g, b)), lo = fminf(r, fminf(g, b)), d = hi - lo;
        all[0] += r; all[1] += g; all[2] += b; seen++;
        if (d < .08f) continue;
        float h = hi == r ? (g - b) / d : hi == g ? 2 + (b - r) / d : 4 + (r - g) / d; if (h < 0) h += 6;
        int k = (int)(h * 2) % 12; float q = d * (.35f + hi);
        w[k] += q; total += q; c[k][0] += r * q; c[k][1] += g * q; c[k][2] += b * q;
    }
    if (!seen) return 0x808080;
    int best = 0; for (int k = 1; k < 12; k++) if (w[k] > w[best]) best = k;
    float o[3]; for (int j = 0; j < 3; j++) o[j] = total < seen * .03f ? all[j] / seen : c[best][j] / w[best];
    return (uint32_t)iround(o[0] * 255) << 16 | (uint32_t)iround(o[1] * 255) << 8 | (uint32_t)iround(o[2] * 255);
}
// The same color made calm enough for glass that white (dark theme) or black (light theme) text sits on.
static inline uint32_t glassTint(uint32_t rgb, bool light) {
    float c[3] = {(rgb >> 16 & 255) / 255.f, (rgb >> 8 & 255) / 255.f, (rgb & 255) / 255.f}, l = .3f * c[0] + .59f * c[1] + .11f * c[2];
    float hi = fmaxf(c[0], fmaxf(c[1], c[2])), to = light ? .8f : .3f; uint32_t o = 0;
    for (float& v : c) {
        if (l > to) v *= to / l; else if (light) v += (1 - v) * (to - l) / (1 - l + 1e-4f); else if (hi > 0) v *= fminf(to / (l + 1e-4f), .85f / hi);
        o = o << 8 | (uint32_t)iround(clampf(v, 0, 1) * 255);
    }
    return o;
}

// Places n windows in centered rows on a card. asp: width / height. head: room for the title above each picture.
struct Cell { float x, y, w, h; };
static inline void deckLayout(int n, const float* asp, float size, float gap, float head, float maxW, float maxH, Cell* c, float* W, float* H) {
    for (;; size *= .92f) {
        float ph = size * .62f, x = gap, y = gap, wide = 0; int row = 0;
        auto close = [&](int end) { float w = x - gap; wide = fmaxf(wide, w); for (int i = row; i < end; i++) c[i].x -= w / 2; row = end; };
        for (int i = 0; i < n; i++) {
            float w = clampf(ph * asp[i], ph * .75f, size * 1.1f);
            if (i > row && x + w + gap > maxW) { close(i); x = gap; y += head + ph + gap; }
            c[i] = Cell{x - gap, y + head, w, ph}; x += w + gap;
        }
        close(n);
        *W = wide + gap; *H = y + head + ph + gap;
        for (int i = 0; i < n; i++) c[i].x += *W / 2 + gap / 2;
        if ((*W <= maxW && *H <= maxH) || size < 60) return;
    }
}
// The picture inside its cell, with the window's own proportions.
static inline Cell deckFit(const Cell& c, float asp) {
    float w = fminf(c.w, c.h * asp), h = w / asp;
    return Cell{c.x + (c.w - w) / 2, c.y + (c.h - h) / 2, w, h};
}
