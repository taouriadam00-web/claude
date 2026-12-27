// A small deferred software renderer for planar quads: visibility buffer, analytic
// texture footprints (including the camera's own motion), sun shadows, and accumulation AA/motion blur.
#pragma once
#include "core.hpp"
#include <array>

struct Cam {
  V3 p, r{1, 0, 0}, u{0, 1, 0}, f{0, 0, -1}; float foc = 1, ox = 0; // focal length as a fraction of frame height; ox shifts the optical centre (fraction of width)
  static Cam ypr(V3 p, float yaw, float pitch, float roll, float fov) {
    Cam c; c.p = p; c.f = {sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch)}; c.r = {cosf(yaw), 0, sinf(yaw)}; c.u = cross(c.r, c.f);
    V3 r = c.r * cosf(roll) + c.u * sinf(roll); c.u = c.u * cosf(roll) - c.r * sinf(roll); c.r = r; c.foc = .5f / tanf(fov * PI / 360); return c;
  }
  static Cam look(V3 p, V3 at, float roll, float fov) { V3 d = norm(at - p); return ypr(p, atan2f(d.x, -d.z), asinf(clamp(d.y, -1, 1)), roll, fov); }
  static Cam screen() { Cam c; c.p = {960, -540, 1000}; c.foc = 1000.f / 1080; return c; } // 1 unit = 1 px of a 1080p frame at z=0
  void shake(float ax, float ay, float ar) { V3 f0 = f; f = norm(f + r * ax + u * ay); r = norm(cross(f, u)); u = cross(r, f); V3 r2 = r * cosf(ar) + u * sinf(ar); u = u * cosf(ar) - r * sinf(ar); r = r2; (void)f0; }
};

enum Mat : u8 { FLAT, WALL, ROOF, GROUND, LOG, CUT, LABEL, SKY, // opaque
  FRECT, FSANS, FMONO, FWALL }; // blended
struct Prim {
  V3 O, U, V, n; Mat mat; u8 atlas = 0, theme = 0, lit = 0; short tex = 0; int str = -1; float p[8] = {0}; V3 col, col2; float a = 1; u32 lights = 0; bool two = false;
  float q[11], q2[11]; // screen-space homography now, and one sub-frame later
};
struct Light { V3 p; float r, i; };
struct Env {
  V3 bg = BLACK, bgTop = BLACK, fog = BLACK; float fog0 = 1e9, fog1 = 2e9, fogMax = 1; V3 sun = norm({-.55f, .62f, .56f}); bool shadows = false; float shadowK = .55f;
  vector<Light> lights; double t = 0; float traffic = 0, mist = 0, inkMul = 1; // mist: how far the street level sinks into black
  V3 shockC; float shockR = -1, greenR = -1; bool twoFogs = false; float skyCut = -1; // twoFogs: unlit parts keep their black haze; skyCut: screen height below which the sky has turned cream
  float gutter = 0; float groundInk = 0; float revealX = 1e9, revealS = 1, revealLo = .05f; float edge = 1; float wire = 0;
};
struct View { Cam cam, cam2; float x0 = 0, y0 = 0, x1 = 1, y1 = 1; Env env; vector<Prim> op, fw; };

struct Shadow {
  static constexpr int N = 4096; vector<float> z; V3 r, u, d, c; float ext = 1; bool on = false;
  void begin(V3 sun, V3 center, float e) { z.assign(size_t(N) * N, -1e9f); d = sun; r = norm(cross({0, 1, 0}, d)); u = cross(d, r); c = center; ext = e; on = true; }
  float lit(V3 P, V3 n, float jx, float jy) const {
    P += n * .25f; V3 q = P - c; float x = (dot(q, r) / ext * .5f + .5f) * N + jx, y = (dot(q, u) / ext * .5f + .5f) * N + jy; int X = int(x), Y = int(y);
    if (X < 0 || Y < 0 || X >= N || Y >= N) return 1; return dot(q, d) + .35f >= z[size_t(Y) * N + X] ? 1 : 0;
  }
};

struct Renderer {
  int W, H; vector<float> dep, col, acc; vector<int> id; vector<float> L, R; Shadow sh; float jx = 0, jy = 0; int k = 0, n = 1; double t = 0, dt = 0;
  std::vector<std::array<u8, 56>> strs; int baseStrs = 0;
  Renderer(int w, int h) : W(w), H(h), dep(w * h), col(w * h * 3), acc(w * h * 3), id(w * h), L(4200), R(4200) {}
  int addStr(const string& s) { std::array<u8, 56> a{}; auto g = glyphs(s); int m = min<int>(g.size(), 55); a[0] = m; for (int i = 0; i < m; i++) a[1 + i] = g[i]; strs.push_back(a); return strs.size() - 1; }

  // ---- geometry set-up
  void setup(const Prim& P, const Cam& c, float* q) const {
    V3 o = P.O - c.p, n = cross(P.U, P.V); float on = dot(o, n); V3 a = cross(P.V, n), b = cross(n, P.U); a = a * (1 / dot(P.U, a)); b = b * (1 / dot(P.V, b));
    float f = c.foc * H; // ray(x,y) = f + r*(x-W/2)/f + u*(H/2-y)/f
    V3 dx = c.r * (1 / f), dy = c.u * (-1 / f), d0 = c.f - dx * (W * (.5f + c.ox) + jx) - dy * (H * .5f + jy);
    float in = 1 / on; q[0] = dot(d0, n) * in; q[1] = dot(dx, n) * in; q[2] = dot(dy, n) * in; q[3] = dot(d0, a); q[4] = dot(dx, a); q[5] = dot(dy, a); q[6] = dot(d0, b); q[7] = dot(dx, b); q[8] = dot(dy, b); q[9] = dot(o, a); q[10] = dot(o, b);
  }
  template <class Fn> static void fillPoly(const float (*p)[2], int m, int X0, int Y0, int X1, int Y1, float* L, float* R, Fn fn) {
    float ymin = 1e9, ymax = -1e9; for (int i = 0; i < m; i++) { ymin = min(ymin, p[i][1]); ymax = max(ymax, p[i][1]); }
    int a = max(Y0, int(ceilf(max(ymin, -1e6f) - .5f))), b = min(Y1 - 1, int(ceilf(min(ymax, 1e6f) - .5f)) - 1); if (a > b) return;
    for (int y = a; y <= b; y++) L[y] = 1e9f, R[y] = -1e9f;
    for (int i = 0; i < m; i++) {
      const float *s = p[i], *e = p[(i + 1) % m]; if (s[1] == e[1]) continue; if (s[1] > e[1]) std::swap(s, e);
      int y0 = max(a, int(ceilf(max(s[1], -1e6f) - .5f))), y1 = min(b, int(ceilf(min(e[1], 1e6f) - .5f)) - 1); double k = (double(e[0]) - s[0]) / (double(e[1]) - s[1]);
      for (int y = y0; y <= y1; y++) { float x = float(s[0] + (y + .5 - s[1]) * k); L[y] = min(L[y], x); R[y] = max(R[y], x); }
    }
    for (int y = a; y <= b; y++) { int xa = max(X0, int(ceilf(max(L[y], -1e6f) - .5f))), xb = min(X1, int(ceilf(min(R[y], 1e6f) - .5f))); if (xa < xb) fn(y, xa, xb); }
  }
  int project(const Prim& P, const Cam& c, float (*out)[2]) const {
    V3 v[4] = {P.O, P.O + P.U, P.O + P.U + P.V, P.O + P.V}, a[8]; float f = c.foc * H; int m = 0;
    for (int i = 0; i < 4; i++) { V3 d = v[i] - c.p; v[i] = {dot(d, c.r), dot(d, c.u), dot(d, c.f)}; }
    const float nz = .05f; for (int i = 0; i < 4; i++) { V3 s = v[i], e = v[(i + 1) & 3]; if (s.z > nz) a[m++] = s; if ((s.z > nz) != (e.z > nz)) { float t = (nz - s.z) / (e.z - s.z); a[m++] = s + (e - s) * t; } }
    for (int i = 0; i < m; i++) { out[i][0] = W * (.5f + c.ox) + jx + a[i].x * f / a[i].z; out[i][1] = H * .5f + jy - a[i].y * f / a[i].z; }
    return m;
  }
  void shadowQuad(V3 O, V3 U, V3 V) {
    float p[4][2], zz[4]; V3 v[4] = {O, O + U, O + U + V, O + V}; for (int i = 0; i < 4; i++) { V3 q = v[i] - sh.c; p[i][0] = (dot(q, sh.r) / sh.ext * .5f + .5f) * sh.N; p[i][1] = (dot(q, sh.u) / sh.ext * .5f + .5f) * sh.N; zz[i] = dot(q, sh.d); }
    float ax = p[1][0] - p[0][0], ay = p[1][1] - p[0][1], bx = p[3][0] - p[0][0], by = p[3][1] - p[0][1], det = ax * by - ay * bx; if (fabsf(det) < 1e-3f) return;
    float du = zz[1] - zz[0], dv = zz[3] - zz[0], zx = (du * by - dv * ay) / det, zy = (dv * ax - du * bx) / det, z0 = zz[0] - zx * p[0][0] - zy * p[0][1];
    fillPoly(p, 4, 0, 0, sh.N, sh.N, L.data(), R.data(), [&](int y, int xa, int xb) { float* z = &sh.z[size_t(y) * sh.N]; float b0 = z0 + zy * (y + .5f) + zx * .5f; for (int x = xa; x < xb; x++) { float v = b0 + zx * x; z[x] = v > z[x] ? v : z[x]; } });
  }

  // ---- texture sampling
  static float bil(const u8* t, int W, int H, float x, float y) { x -= .5f; y -= .5f; float fx = floorf(x), fy = floorf(y); int X = int(fx), Y = int(fy); fx = x - fx; fy = y - fy; int X1 = X + 1, Y1 = Y + 1; X = X < 0 ? 0 : X >= W ? W - 1 : X; X1 = X1 < 0 ? 0 : X1 >= W ? W - 1 : X1; Y = Y < 0 ? 0 : Y >= H ? H - 1 : Y; Y1 = Y1 < 0 ? 0 : Y1 >= H ? H - 1 : Y1; const u8 *a = t + Y * W, *b = t + Y1 * W; return (a[X] * (1 - fx) + a[X1] * fx) * (1 - fy) + (b[X] * (1 - fx) + b[X1] * fx) * fy; }
  static float monoD(const Mono& m, int g, float x, float y) { return (bil(m.sdf + size_t(g) * m.w * m.h, m.w, m.h, x * m.w, y * m.h) - 128) * (.12f / 127); } // signed distance in em
  float wallTex(int f, float cx, float cy, float fx, float fy) const { // cells -> luminance-weighted coverage
    if (cx < 0 || cx >= 64) return 0; float m = max(fx, fy);
    if (m < .2f) { float X = floorf(cx), Y = floorf(cy); int c = int(X), r = int(Y) & 127; size_t i = (size_t(f) * 128 + r) * 64 + c; int g = F().fg[i]; if (!g) return 0; float d = monoD(F().m5, g, cx - X, cy - Y); float w = max(fx * .6f, fy * 1.25f) + .004f; return clamp(d / w + .5f) * F().fl[i] * (1 / 255.f); }
    float lu = log2f(max(fx * 4, 1e-3f)) + ldj, lv = log2f(max(fy * 8, 1e-3f)) + ldj; int a = int(clamp(floorf(lu), 0, 8)), b = int(clamp(floorf(lv), 0, 9)); int w = 256 >> a, h = 1024 >> b; const u8* t = F().rip[f].p[a][b];
    float x = cx * 4 / (1 << a) - .5f, y = cy * 8 / (1 << b) - .5f; float X = floorf(x), Y = floorf(y); int i = int(X), j = int(Y); x -= X; y -= Y; auto at = [&](int i, int j) { return i < 0 || i >= w ? 0.f : float(t[(j & (h - 1)) * w + i]); };
    return ((at(i, j) * (1 - x) + at(i + 1, j) * x) * (1 - y) + (at(i, j + 1) * (1 - x) + at(i + 1, j + 1) * x) * y) * (1 / 255.f);
  }
  float strCov(const u8* s, const Mono& m, float cx, float cy, float fw) const { if (cx < 0 || cy < 0 || cy >= 1) return 0; int i = int(cx); if (i >= s[0]) return 0; int g = s[1 + i]; if (!g) return 0; return clamp(monoD(m, g, cx - i, cy) / (fw + .003f) + .5f); }
  float ldj = 0;

  // ---- lighting helpers
  static V3 fogged(const Env& e, V3 c, float d, bool dark = false) { if (d <= e.fog0) return c; if (dark && e.twoFogs) { float f = (d - e.fog0) / (e.fog1 - e.fog0); f = f > 1 ? 1 : f; f = f * (2 - f) * e.fogMax; return c + (BLACK - c) * f; } float f = (d - e.fog0) / (e.fog1 - e.fog0); f = f > 1 ? 1 : f; f = f * (2 - f) * e.fogMax; return c + (e.fog - c) * f; }
  static V3 shade(const Env& e, float l) { float K = e.shadowK, q = min(1.f, (1 - K) * 2.2f); return mix(V3{K * (1 + .06f * q), K * (1 - .03f * q), K * (1 - .16f * q)}, V3{1, 1, 1}, l); } // warm shadows
  float headlight(const Env& e, u32 mask, V3 P) const { float s = 0; while (mask) { int i = __builtin_ctz(mask); mask &= mask - 1; const Light& l = e.lights[i]; V3 d = P - l.p; float q = 1 - dot(d, d) / (l.r * l.r); if (q > 0) s += l.i * q * q; } return s; }

  void shadeRow(const View& vw, const Prim& P, int y, int xa, int xb, float* out) {
    const Env& e = vw.env; const float* q = P.q; float Y = y + .5f; float i0 = q[0] + q[2] * Y, b0 = q[3] + q[5] * Y, c0 = q[6] + q[8] * Y; float U = len(P.U), V = len(P.V);
    float mu = 0, mv = 0; if (dt > 0) { float X = (xa + xb) * .5f; const float* r = P.q2; float s1 = 1 / (i0 + q[1] * X), z2 = r[0] + r[2] * Y + r[1] * X; if (z2 > 1e-6f) { float s2 = 1 / z2; mu = fabsf(s2 * (r[3] + r[5] * Y + r[4] * X) - r[9] - (s1 * (b0 + q[4] * X) - q[9])); mv = fabsf(s2 * (r[6] + r[8] * Y + r[7] * X) - r[10] - (s1 * (c0 + q[7] * X) - q[10])); mu = min(mu, 4.f); mv = min(mv, 4.f); } }
    float sun = max(0.f, dot(P.n, e.sun)), foc = vw.cam.foc * H; const Cam& cam = vw.cam;
    for (int x = xa; x < xb; x++, out += 3) {
      float X = x + .5f, iz = i0 + q[1] * X, s = 1 / iz, bu = s * (b0 + q[4] * X), bv = s * (c0 + q[7] * X), u = bu - q[9], v = bv - q[10];
      V3 Pw = P.O + P.U * u + P.V * v; float ux = fabsf(s * (q[4] - bu * q[1])), uy = fabsf(s * (q[5] - bu * q[2])), vx = fabsf(s * (q[7] - bv * q[1])), vy = fabsf(s * (q[8] - bv * q[2]));
      float fu = max(ux, uy) * .8f, fv = max(vx, vy) * .8f; float dist = len(Pw - cam.p); V3 c;
      switch (P.mat) {
        case FLAT: { c = P.col; if (P.lit) { float l = sun; if (l > 0 && e.shadows) l *= sh.lit(Pw, P.n, jx * 1.6f, jy * 1.6f); c = c * mix(e.shadowK, 1, l * P.lit / 255.f + (1 - P.lit / 255.f)); } c = fogged(e, c, dist); break; }
        case CUT: { float l = 1; if (e.revealX < 1e8f) l = mix(e.revealLo, 1, smooth(e.revealX, e.revealX - e.revealS, Pw.x)); c = fogged(e, mix(BLACK, P.col, l), dist); break; }
        case SKY: { float h = clamp(v); c = mix(P.col, P.col2, h); break; }
        case LOG: { float cx = P.p[0] + u * P.p[1], cy = P.p[2] + v * P.p[3], w = fu * P.p[1], h = fv * P.p[3]; int row = int(floorf(cy)); float t = wallTex(P.tex, cx - 64 * floorf(cx / 64), cy, w + mu * P.p[1], h + mv * P.p[3]); t = min(1.f, t * 1.45f); float inv = hash1(u32(row + 5000), 9, P.str) < P.p[4] ? 1 : 0; float lvl = mix(P.p[5], 1, hash1(u32(row + 5000), 4)); c = inv ? mix(RED * mix(.8f, 1, lvl), BLACK, t * (1 - P.p[6])) : mix(BLACK, RED, t * lvl); c = fogged(e, c, dist); break; }
        case LABEL: case ROOF: {
          float em = P.p[2]; float cx = (u * U - P.p[0]) / (.6f * em), cy = (v * V - P.p[1]) / (1.25f * em), fw = max(fu * U + mu * U, fv * V + mv * V) / em; const Mono& m = P.atlas ? F().m8 : F().m5; float cov = P.str >= 0 ? strCov(strs[P.str].data(), m, cx, cy, fw) : 0; if (fw > .3f) cov = mix(cov, .24f, clamp((fw - .3f) * 3)) * (cx > 0 && P.str >= 0 && cx < strs[P.str][0]);
          float l = sun; if (P.theme && l > 0 && e.shadows) l *= sh.lit(Pw, P.n, jx * 1.6f, jy * 1.6f); V3 base = P.col, ink = P.col2;
          if (P.theme) { V3 k = shade(e, l); base = base * k; ink = ink * k; } else ink = mix(base, ink, clamp(P.p[4] + headlight(e, P.lights, Pw)));
          float bw = min(min(u, 1 - u) * U, min(v, 1 - v) * V), px = max(fu * U, fv * V); if (e.edge > 0 && !P.theme && P.mat == ROOF) base = mix(base, CREAM, .22f * e.edge * clamp((.16f - bw) / px + .5f) * min(1.f, .32f / px));
          c = mix(base, ink, cov); c = fogged(e, c, dist, !P.theme); break; }
        case WALL: {
          float cx = P.p[0] + u * P.p[1], cy = P.p[2] + v * P.p[3], w = fu * P.p[1], h = fv * P.p[3]; float t = wallTex(P.tex, cx, cy, w + mu * P.p[1], h + mv * P.p[3]); V3 base, ink; float ao = mix(.55f, 1, smooth(-4, 26, Pw.y));
          if (P.theme == 0) {
            float hl = headlight(e, P.lights, Pw); float lvl = P.p[4]; int row = int(floorf(cy)); lvl *= mix(.55f, 1.25f, hash1(u32(row & 1023), P.tex, 3)); if (P.p[6] > 0 && hash1(u32(row & 1023), P.str, 8) < P.p[6]) { ink = RED; lvl = .9f; } else ink = CREAM;
            float m = mix(1, smooth(-10, 55, Pw.y), e.mist); lvl = lvl * m * e.inkMul + hl; base = P.col * (m * mix(.7f, 1.f, sun)) + CREAM * (.018f * min(hl, 1.5f)); c = mix(base, ink, min(1.f, t * lvl * 1.15f));
            if (e.edge > 0) { float bw = min(u, 1 - u) * U, px = fu * U, bv = v * V, pv = fv * V; float k = max(clamp((.10f - bw) / px + .5f) * min(1.f, .2f / px), clamp((.14f - bv) / pv + .5f) * min(1.f, .28f / pv)); c = mix(c, CREAM, .16f * e.edge * m * k); }
          } else { float l = sun; if (l > 0 && e.shadows) l *= sh.lit(Pw, P.n, jx * 1.6f, jy * 1.6f); V3 k = shade(e, l) * ao; base = P.col * k; ink = P.col2; c = mix(base, ink, min(1.f, t * P.p[4])); }
          c = fogged(e, c, dist, !P.theme); break; }
        case GROUND: {
          float r2 = hypotf(Pw.x - e.shockC.x, Pw.z - e.shockC.z); float rf = r2; if ((e.shockR > 0 && e.shockR < 9000) || e.greenR > 0) { float cx = floorf(Pw.x / 30), cz = floorf(Pw.z / 20); rf = hypotf(cx * 30 + 15 - e.shockC.x, cz * 20 + 10 - e.shockC.z) + 90 * (hash1(u32(int(cx) + 4000), u32(int(cz) + 4000)) - .5f); } bool cream = rf < e.shockR; float px = dist / foc; // the front advances plot by plot
          if (!cream) { float hl = headlight(e, P.lights, Pw); c = P.col + CREAM * (.012f * hl);
            if (e.traffic > 0) { float z = Pw.z / 20, zi = floorf(z), zf = (z - zi) * 20; float lane = fabsf(zf - 15.5f); u32 rr = u32(int(zi) + 500); float sp = (hash1(rr, 1) < .5f ? -1 : 1) * mix(.5f, 1.6f, hash1(rr, 2)); float a = (Pw.x - sp * float(e.t)) / 34; float ai = floorf(a), af = (a - ai) * 34; if (hash1(u32(int(ai) + 9000), rr) < .34f) { float d = max(lane - .28f, fabsf(af - 10) - 3.2f); c = mix(c, CREAM, e.traffic * .75f * clamp(-d / px + .5f) * min(1.f, .5f / px)); } } }
          else { float l = sun; if (e.shadows) l *= sh.lit(Pw, P.n, jx * 1.6f, jy * 1.6f); c = (rf < e.greenR ? GREEN * .82f : CREAM * mix(.93f, 1, smooth(.8f, 1, e.shadowK))) * shade(e, l); }
          if (e.gutter > 0) { float gx = Pw.x + 22, gz = Pw.z; int ln = int(floorf(gz / 20)) + 1; float yy = (gz - (ln - 1) * 20 + 1.f) / 12.5f; if (gx >= 0 && gx < 18 && ln >= 1 && ln < 1000 && yy >= 0 && yy < 1) { int k = int(gx / 6), dg = k == 0 ? ln / 100 : k == 1 ? ln / 10 % 10 : ln % 10; bool show = k == 2 || (k == 1 && ln >= 10) || (k == 0 && ln >= 100); if (show) { float cv = clamp(monoD(F().m8, A().glyphOf['0' + dg], gx / 6 - k, yy) * 10 / px + .5f); c = mix(c, cream ? INK : CREAM, cv * e.gutter); } } }
          c = fogged(e, c, dist, !cream); break; }
        default: c = {1, 0, 1};
      }
      out[0] = c.x; out[1] = c.y; out[2] = c.z;
    }
  }

  // ---- one sub-frame of one view
  void draw(View& v) {
    int X0 = int(v.x0 * W + .5f), X1 = int(v.x1 * W + .5f), Y0 = int(v.y0 * H + .5f), Y1 = int(v.y1 * H + .5f); const Cam cam = v.cam;
    for (int y = Y0; y < Y1; y++) { std::fill(&dep[y * W + X0], &dep[y * W] + X1, 0.f); std::fill(&id[y * W + X0], &id[y * W] + X1, -1); }
    float f = cam.foc * H, hx = W * (.5f + fabsf(cam.ox)) / f, hy = H * .5f / f, nx = 1 / sqrtf(1 + hx * hx), ny = 1 / sqrtf(1 + hy * hy); int nl = min<int>(v.env.lights.size(), 32);
    for (size_t i = 0; i < v.op.size(); i++) {
      Prim& P = v.op[i]; V3 c = P.O + P.U * .5f + P.V * .5f - cam.p; float rad = .5f * (len(P.U) + len(P.V)); V3 g{dot(c, cam.r), dot(c, cam.u), dot(c, cam.f)}; if (g.z < -rad) continue; if ((fabsf(g.x) - g.z * hx) * nx > rad || (fabsf(g.y) - g.z * hy) * ny > rad) continue;
      P.n = norm(cross(P.V, P.U)); float side = -dot(P.O - cam.p, P.n); if (side <= 1e-5f) { if (!P.two || side > -1e-5f) continue; P.n = -P.n; }
      float pt[8][2]; int m = project(P, cam, pt); if (m < 3) continue; setup(P, cam, P.q); if (dt > 0) setup(P, v.cam2, P.q2);
      P.lights = 0; if (nl && (P.mat == WALL || P.mat == ROOF || P.mat == GROUND)) for (int l = 0; l < nl; l++) if (P.mat == GROUND || len(c + cam.p - v.env.lights[l].p) < rad + v.env.lights[l].r) P.lights |= 1u << l;
      const float* q = P.q; int pid = int(i);
      if (P.mat == CUT) { const Prim& Q = P; fillPoly(pt, m, X0, Y0, X1, Y1, L.data(), R.data(), [&](int y, int xa, int xb) { float Y = y + .5f; for (int x = xa; x < xb; x++) { float X = x + .5f, iz = q[0] + q[1] * X + q[2] * Y; if (iz <= dep[y * W + x]) continue; float s = 1 / iz, u = s * (q[3] + q[4] * X + q[5] * Y) - q[9], w = s * (q[6] + q[7] * X + q[8] * Y) - q[10]; if (cutD(Q, u, w) > 0) { dep[y * W + x] = iz; id[y * W + x] = pid; } } }); continue; }
      fillPoly(pt, m, X0, Y0, X1, Y1, L.data(), R.data(), [&](int y, int xa, int xb) {
        float b = q[0] + q[2] * (y + .5f) + q[1] * .5f, a = q[1]; float* __restrict d = &dep[y * W]; int* __restrict I = &id[y * W];
        for (int x = xa; x < xb; x++) { float z = b + a * x; bool g = z > d[x]; d[x] = g ? z : d[x]; I[x] = g ? pid : I[x]; }
      });
    }
    for (int y = Y0; y < Y1; y++) { const int* I = &id[y * W]; float* o = &col[y * W * 3]; for (int x = X0; x < X1;) { int a = x, p = I[x]; while (x < X1 && I[x] == p) x++; if (p >= 0) shadeRow(v, v.op[p], y, a, x, o + a * 3); else { float k = (y + .5f) / H; V3 c = mix(v.env.bgTop, v.env.bg, k); if (v.env.skyCut >= 0 && k < v.env.skyCut) c = BLACK; for (int i = a; i < x; i++) o[i * 3] = c.x, o[i * 3 + 1] = c.y, o[i * 3 + 2] = c.z; } } }
    for (Prim& P : v.fw) {
      P.n = norm(cross(P.V, P.U)); float pt[8][2]; int m = project(P, cam, pt); if (m < 3) continue; setup(P, cam, P.q); const float* q = P.q; float U = len(P.U), V = len(P.V); bool ztest = P.lit;
      fillPoly(pt, m, X0, Y0, X1, Y1, L.data(), R.data(), [&](int y, int xa, int xb) {
        float Y = y + .5f; float* o = &col[(y * W + xa) * 3];
        for (int x = xa; x < xb; x++, o += 3) {
          float X = x + .5f, iz = q[0] + q[1] * X + q[2] * Y; if (ztest && iz < dep[y * W + x] * .9995f) continue; float s = 1 / iz, bu = s * (q[3] + q[4] * X + q[5] * Y), bv = s * (q[6] + q[7] * X + q[8] * Y), u = bu - q[9], w = bv - q[10]; float a = 0; V3 c = P.col;
          float fu = max(fabsf(s * (q[4] - bu * q[1])), fabsf(s * (q[5] - bu * q[2]))) * U, fv = max(fabsf(s * (q[7] - bv * q[1])), fabsf(s * (q[8] - bv * q[2]))) * V, px = max(fu, fv);
          if (P.mat == FRECT) { float rx = P.p[0], sw = P.p[1], soft = P.p[2], pad = P.p[3]; float hx = U * .5f - pad, hy = V * .5f - pad, dx = fabsf(u * U - U * .5f) - hx + rx, dy = fabsf(w * V - V * .5f) - hy + rx; float d = min(max(dx, dy), 0.f) + hypotf(max(dx, 0.f), max(dy, 0.f)) - rx; if (sw > 0) d = fabsf(d + sw * .5f) - sw * .5f; if (soft > 0) { a = clamp(.5f - d / soft); a = a * a * (3 - 2 * a); } else a = clamp(.5f - d / px); }
          else if (P.mat == FSANS) { const Sans& S = P.atlas == 0 ? F().disp : P.atlas == 1 ? F().title : F().ui; const Glyph& g = S.g[P.tex]; float d = (bil(S.sdf + g.off, g.w, g.h, u * g.w, w * g.h) - 128) * (.12f / 127) * P.p[0] + P.p[1]; a = clamp(d / px + .5f); }
          else if (P.mat == FMONO) { float d = monoD(P.atlas ? F().m8 : F().m5, P.tex, u, w) * P.p[0]; a = clamp(d / px + .5f); }
          else if (P.mat == FWALL) { a = min(1.f, wallTex(P.tex, P.p[0] + u * P.p[1], P.p[2] + w * P.p[3], fu / U * P.p[1], fv / V * P.p[3]) * P.p[4]); }
          a *= P.a; o[0] += (c.x - o[0]) * a; o[1] += (c.y - o[1]) * a; o[2] += (c.z - o[2]) * a;
        }
      });
    }
  }
  void accumulate() { float *a = acc.data(), *c = col.data(); for (size_t i = 0; i < acc.size(); i++) a[i] += c[i]; }
  static float cutD(const Prim& P, float u, float v) { // extruded letter faces
    if (P.atlas == 3) return monoD(F().m8, P.tex, u, v); const Sans& S = P.atlas == 0 ? F().disp : F().title; const Glyph& g = S.g[P.tex]; return bil(S.sdf + g.off, g.w, g.h, u * g.w, v * g.h) - 128;
  }
};
