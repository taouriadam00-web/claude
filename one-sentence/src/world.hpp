// The code city, the hero cursor, extruded lettering, and flat UI panels.
#pragma once
#include "raster.hpp"

// ================================================================= builders
inline Prim& quad(vector<Prim>& L, Mat m, V3 O, V3 U, V3 V, V3 col = CREAM) { L.emplace_back(); Prim& p = L.back(); p.mat = m; p.O = O; p.U = U; p.V = V; p.col = col; p.col2 = CREAM; return p; }
struct Frame3 { V3 r{1, 0, 0}, u{0, 1, 0}, f{0, 0, 1}; }; // f points out of the front face
// oriented box from its centre; per-face shade so an unlit box still reads as a solid
inline void slab(View& v, V3 c, const Frame3& b, float w, float h, float d, V3 col, float side = .78f, float top = .9f, u8 lit = 0) {
  V3 R = b.r * w, U = b.u * h, D = b.f * d; V3 o = c - R * .5f + U * .5f + D * .5f; auto q = [&](V3 O, V3 a, V3 e, float k) { Prim& p = quad(v.op, FLAT, O, a, e, col * k); p.lit = lit; };
  q(o, R, -U, 1); q(o + R - D, -R, -U, side); q(o + R, -D, -U, side); q(o - D, D, -U, side); q(o - D, R, D, top); q(o - U, R, -D, side * .8f);
}

// ================================================================= the city
struct Floor { float y, h, inset, ox, oz, rot, r0, ink; };
struct Bld { float x, z, w, d, h; int file, line, col, special, ix; int f0, nf; float seed, order; };
struct Fx { float ink = 1, hs = 1, dx = 0, dy = 0, dz = 0, broken = 1, red = 0; int theme = 0; bool hide = false; float cut = 1e9; float drop = 0; }; // per-building state for one instant
struct Bridge { float x0, x1, y, z; const char* s; }; struct Sign { float x, y, z; int file; float side; };
struct City {
  vector<Bridge> br; vector<Sign> sg; int nameStr0 = 0;
  vector<Bld> b; vector<Floor> fl; int bugLt = -1, bugEq = -1; V3 bug;
  void init(Renderer& R) {
    Arr &B = A()["b"], &W = A()["b_word"], &brk_ = A()["file_breaks"]; int n = B.dim[0]; R.strs.resize(n); memcpy(R.strs.data(), W.u(), size_t(n) * 56); R.baseStrs = n;
    for (int i = 0; i < n; i++) {
      const float* q = B.f() + i * 9; Bld k; k.x = q[0]; k.z = q[1]; k.w = q[2]; k.d = q[3]; k.file = int(q[4]); k.line = int(q[5]); k.col = int(q[6]); k.special = int(q[7]); k.ix = int(q[8]); k.seed = hash1(i, 1);
      float cx = k.x + k.w * .5f, r = hypotf(cx - 129, k.z - 86); float cl = vnoise(cx / 150 + 7, 31) * vnoise(k.z / 120 + 40, 32); float s = k.seed; k.h = 24 + 62 * s * s + 60 * max(0.f, cl + .15f) + (hash1(i, 5) > .93f ? 70 * hash1(i, 6) + 40 : 0); k.h *= mix(1.45f, .85f, smooth(0, 900, r)); if (k.w < 8) k.h *= mix(.7f, 1.5f, hash1(i, 8));
      if (cx > -60 && cx < 40) k.h = max(k.h, 46.f); // the avenue the hero flies down gets proper canyon walls
      if (k.special == 1) k.h = 150, bugLt = i, bug = {k.x + 9, 0, k.z + 5.5f}; if (k.special == 2) k.h = 150, bugEq = i;
      k.order = r; k.f0 = fl.size(); float y = 0; const int* bk = brk_.i() + k.file * 40; int bi = int(hash1(i, 3) * 6);
      while (y < k.h - .1f) { Floor f; float cs = cell(k); f.r0 = bk[bi % 40] >= 127 ? 0 : bk[bi % 40]; float rows = max(4, min(bk[(bi + 1) % 40], 128) - int(f.r0)); f.h = clamp(rows * cs * 2.083f, 9, 34) * mix(.8f, 1.3f, hash1(i, 20, bi)); if (y + f.h > k.h - 6) f.h = k.h - y; f.y = y; f.inset = hash1(i, 21, bi) < .4f ? hash1(i, 22, bi) * min(1.1f, k.w * .12f) : 0; f.ink = hash1(i, 23, bi); f.ink = f.ink > .86f ? .85f : .10f + .34f * f.ink;
        float br2 = hash1(i, 24, bi) < .38f ? 1 : .12f; f.ox = (hash1(i, 25, bi) - .5f) * 7.5f * br2; f.oz = (hash1(i, 26, bi) - .5f) * 6.5f * br2; f.rot = (hash1(i, 27, bi) - .5f) * .30f * br2 * min(1.f, 14 / k.w); fl.push_back(f); y += f.h; bi = (bi + 1) % 6; if (bk[bi] >= 127) bi = 0; }
      k.nf = fl.size() - k.f0; if (b.empty() || b.back().file != k.file || b.back().ix != k.ix || abs(b.back().line - k.line) > 6) { bool nearGate = false; for (float g : {925.f, 605.f, 285.f}) if (k.ix == 0 && k.z > g - 40 && k.z < g + 120) nearGate = true; if (!nearGate) sg.push_back({k.x, 25.f + 9 * hash1(i, 41), k.z + 9.5f, k.file, 1}); } b.push_back(k);
    }
    nameStr0 = R.strs.size(); Arr& nm = A()["file_names"]; R.strs.resize(nameStr0 + nm.dim[0]); for (int i = 0; i < nm.dim[0]; i++) { memset(R.strs[nameStr0 + i].data(), 0, 56); memcpy(R.strs[nameStr0 + i].data(), nm.u() + i * 48, 48); }
    static const char* im[6] = {"import { round } from '../lib/money.js';", "import { charge } from './payment.js';", "import { retry } from '../lib/retry.js';", "import { amountDue } from './total.js';", "import { addItem } from './cart.js';", "import { send, readJson } from './http.js';"};
    for (int ix = -3; ix <= 4; ix++) for (int k = 0; k < 13; k++) { float z = -1150 + k * 190 + 60 * hash1(ix + 9, k, 51); if (ix == 0) { bool near = false; for (float g : {925.f, 605.f, 285.f}) if (z < g + 16 && z > g - 34) near = true; if (near) z -= 52; } br.push_back({ix * 360 - 74.f, ix * 360 + 3.f, 27 + 30 * hash1(ix + 9, k, 52), z, im[int(hash1(ix + 9, k, 53) * 6)]}); }
  }
  static float cell(const Bld& k) { return clamp(k.w / 56, .5f, 1.15f); }
  static V3 wallCol(int theme, float seed) { return theme == 0 ? hex(0x221F1B) * mix(.75f, 1.25f, seed) : theme == 1 ? CREAM * mix(.93f, 1.f, seed) : GREEN; }

  // fx(i, building) -> Fx. Emits only what the camera can see. When shadow != null, casts instead.
  template <class FN> void emit(View& v, FN fx, float maxDist = 1e9, float ledgeDist = 260, Renderer* shadow = nullptr) const {
    const Cam& c = v.cam; float hx = .5f * 16 / 9 / c.foc, nx = 1 / sqrtf(1 + hx * hx), hy = .5f / c.foc, ny = 1 / sqrtf(1 + hy * hy);
    for (size_t i = 0; i < b.size(); i++) {
      const Bld& k = b[i]; V3 g = V3{k.x + k.w * .5f, k.h * .5f, k.z + k.d * .5f} - (shadow ? shadow->sh.c : c.p); float rad = .5f * sqrtf(k.w * k.w + k.d * k.d + k.h * k.h) + 24, dist = len(g);
      if (dist - rad > maxDist) continue; if (!shadow) { V3 q{dot(g, c.r), dot(g, c.u), dot(g, c.f)}; if (q.z < -rad || (fabsf(q.x) - q.z * hx) * nx > rad || (fabsf(q.y) - q.z * hy) * ny > rad) continue; }
      Fx s = fx(int(i), k); if (s.hide) continue; float cs = cell(k); V3 wc = wallCol(s.theme, k.seed);
      for (int j = 0; j < k.nf; j++) {
        const Floor& f = fl[k.f0 + j]; float y0 = f.y * s.hs + s.dy, y1 = (f.y + f.h) * s.hs + s.dy - (s.hs > .5f ? .35f : 0); if (f.y * s.hs > s.cut) break; float in = f.inset;
        if (s.drop > 0) { float q = s.drop * (j + 1) * 26; y0 += q; y1 += q; }
        float bx = f.ox * s.broken, bz = f.oz * s.broken, rot = f.rot * s.broken; V3 ctr{k.x + k.w * .5f + s.dx + bx, 0, k.z + k.d * .5f + s.dz + bz}; float cr = cosf(rot), sr = sinf(rot); V3 R{cr, 0, sr}, Z{-sr, 0, cr}; R = R * (k.w - 2 * in - .5f); Z = Z * (k.d - 2 * in);
        V3 o = ctr - R * .5f - Z * .5f; V3 a{o.x, y1, o.z}, up{0, y1 - y0, 0};
        if (shadow) { shadow->shadowQuad(a, R, Z); shadow->shadowQuad(a + Z, R, -up); shadow->shadowQuad(a, Z, -up); shadow->shadowQuad(a + R, Z, -up); continue; }
        auto wall = [&](V3 O, V3 U, float w, float off) { Prim& p = quad(v.op, WALL, O, U, -up, wc); p.tex = k.file; p.p[0] = off - .8f; p.p[1] = w / cs; p.p[2] = f.r0 - .4f; p.p[3] = (y1 - y0) / (cs * 2.083f) / max(.25f, s.hs); p.theme = s.theme; p.str = i * 7 + j; if (s.theme) { p.col2 = mix(INK, wc, .12f); p.p[4] = s.theme == 1 ? 1.7f : 1.1f; } else { p.p[4] = f.ink * s.ink; p.p[6] = s.red; } };
        float W = len(R), Dd = len(Z); wall(a + Z, R, W, 0); wall(a + R, -R, W, 0); wall(a + R + Z, -Z, Dd, 0); wall(a, Z, Dd, 0);
        bool top = j == k.nf - 1; Prim& r = quad(v.op, ROOF, a, R, Z, s.theme == 0 ? hex(0x2B2722) * mix(.8f, 1.2f, k.seed) : CREAM); r.theme = s.theme; r.atlas = 1; r.col2 = s.theme ? INK : CREAM;
        if (top) { r.str = i; r.p[2] = 10; r.p[0] = -in - .1f; r.p[1] = -in - .9f; r.p[4] = s.theme ? 1 : .22f + .3f * s.ink * k.seed; } if (s.theme == 2) r.col = CREAM;
        if (y0 > 2 && s.broken > .05f) { Prim& q = quad(v.op, FLAT, a + Z - up, R, -Z, wc * .5f); (void)q; }
        if (dist < ledgeDist && s.hs > .5f && !top) { float e = .45f; V3 Rn = norm(R), Zn = norm(Z); V3 t = a - Rn * e - Zn * e; V3 RR = Rn * (W + 2 * e), ZZ = Zn * (Dd + 2 * e), h{0, .55f, 0}; V3 lc = s.theme == 0 ? hex(0x3A352E) : wc * .92f; auto q = [&](V3 O, V3 A1, V3 B1, float m) { Prim& p = quad(v.op, FLAT, O, A1, B1, lc * m); p.lit = s.theme ? 255 : 0; }; q(t, RR, ZZ, 1); q(t + ZZ, RR, -h, .8f); q(t + RR + ZZ, -ZZ, -h, .62f); q(t, ZZ, -h, .62f); q(t + RR, -RR, -h, .5f); }
      }
    }
  }
  // imports are bridges, file names are street signs
  template <class FN> void dress(View& v, Renderer& R, FN fx, float maxDist, bool signs = true) const {
    auto fx1 = [&](float x, float z) { Bld k; k.x = x; k.z = z; k.w = 1; k.d = 1; k.h = 40; k.special = 0; k.order = hypotf(x - 129, z - 86); k.seed = .5f; k.ix = 9; k.line = 999; k.col = 0; return fx(0, k); };
    for (auto& q : br) { float cx = (q.x0 + q.x1) / 2; if (len(V3{cx, q.y, q.z} - v.cam.p) > maxDist) continue; Fx f = fx1(cx, q.z); if (f.drop > 0) continue; int th = f.theme; bool brk = th == 0 && f.broken > .5f && hash1(int(q.z + 5000), 3) < .4f; float w = (q.x1 - q.x0) * (brk ? .43f : 1), y = q.y + f.dy; V3 base = th == 0 ? hex(0x3A342C) : th == 1 ? CREAM : GREEN; int id = R.addStr(brk ? string(q.s).substr(0, 17) : string(q.s)); Frame3 b; if (brk) { b.r = rotAxis(b.r, {0, 0, 1}, -.13f); b.u = rotAxis(b.u, {0, 0, 1}, -.13f); }
      V3 c{q.x0 + w / 2, y, q.z}; slab(v, c, b, w, 4.4f, 5, base * .85f, .6f, 1.05f, th ? 255 : 0); for (int s = 0; s < 2; s++) { V3 X = s ? -b.r : b.r; Prim& p = quad(v.op, LABEL, c - X * (w / 2) + b.u * 2.2f + b.f * (s ? -2.55f : 2.55f), X * w, b.u * -4.4f, base * .85f); p.str = id; p.atlas = 1; p.theme = th; p.col2 = th ? INK : CREAM; p.p[2] = 3.1f; p.p[0] = 1.2f; p.p[1] = .35f; p.p[4] = .85f; } }
    if (signs) for (auto& q : sg) { if (len(V3{q.x, q.y, q.z} - v.cam.p) > maxDist) continue; Fx f = fx1(q.x, q.z); if (f.drop > 0) continue; int th = f.theme; const u8* s = R.strs[nameStr0 + q.file].data(); float em = 3.6f, w = s[0] * em * .6f + 2.4f, h = 6.2f; V3 c{q.x - w / 2 - .5f, q.y + f.dy, q.z}; Frame3 b; V3 col = th == 0 ? CREAM * .78f : th == 1 ? INK : INK, ink = th == 0 ? INK : CREAM; slab(v, c, b, w, h, .8f, col, .5f, .8f);
      for (int k = 0; k < 2; k++) { V3 X = k ? -b.r : b.r; Prim& p = quad(v.op, LABEL, c - X * (w / 2) + b.u * (h / 2) + b.f * (k ? -.45f : .45f), X * w, b.u * -h, col); p.str = nameStr0 + q.file; p.atlas = 1; p.theme = 0; p.col2 = ink; p.p[4] = 1; p.p[2] = em; p.p[0] = 1.2f; p.p[1] = .9f; } }
  }
  static void ground(View& v, V3 col) { quad(v.op, GROUND, {-5000, 0, -5000}, {10000, 0, 0}, {0, 0, 10000}, col); }
};
inline City& C() { static City c; return c; }

// ================================================================= paths
struct Key { float t; V3 p; };
struct Path { // cubic Hermite with finite-difference tangents: smooth speed, passes through every key
  vector<Key> k;
  V3 at(double t) const {
    int n = k.size(); if (t <= k[0].t) return k[0].p; if (t >= k[n - 1].t) return k[n - 1].p; int i = 0; while (k[i + 1].t < t) i++; float h = k[i + 1].t - k[i].t, s = float(t - k[i].t) / h;
    auto tan = [&](int j) { if (j == 0) return (k[1].p - k[0].p) * (1 / (k[1].t - k[0].t)); if (j == n - 1) return (k[j].p - k[j - 1].p) * (1 / (k[j].t - k[j - 1].t)); V3 a = (k[j].p - k[j - 1].p) * (1 / (k[j].t - k[j - 1].t)), b = (k[j + 1].p - k[j].p) * (1 / (k[j + 1].t - k[j].t)); auto lim = [](float a, float b) { return a * b <= 0 ? 0.f : 2 * a * b / (a + b); }; V3 m = (a + b) * .5f; V3 l{lim(a.x, b.x), lim(a.y, b.y), lim(a.z, b.z)}; return mix(m, l, .5f); };
    V3 a = tan(i) * h, b = tan(i + 1) * h; float s2 = s * s, s3 = s2 * s; return k[i].p * (2 * s3 - 3 * s2 + 1) + a * (s3 - 2 * s2 + s) + k[i + 1].p * (-2 * s3 + 3 * s2) + b * (s3 - s2);
  }
  V3 vel(double t) const { return (at(t + .25) - at(t - .25)) * 2.f; }
};
struct Track { vector<std::pair<float, float>> k; float at(double t) const { Path p; for (auto& q : k) p.k.push_back({q.first, {q.second, 0, 0}}); return p.at(t).x; } };

// ================================================================= the hero
// The cursor faces the camera, leans into its acceleration and stretches with its speed.
struct Hero { V3 p, vel, acc; float size = 1, squash = 0, roll = 0, face = 0; };
inline void drawHero(View& v, const Hero& h, V3 col = CLAY) {
  const Cam& c = v.cam; float sp = len(h.vel); V3 toCam = norm(c.p - h.p); Frame3 b; V3 up{0, 1, 0}; if (fabsf(c.f.y) > .8f) up = c.u; else if (h.face > 0) up = norm(mix(up, c.u, h.face)); up = norm(up + h.acc * 1.1f + h.vel * .02f); b.f = norm(toCam - up * dot(toCam, up)); b.r = cross(up, b.f); b.u = up;
  if (h.roll != 0) { b.r = rotAxis(b.r, b.f, h.roll); b.u = cross(b.f, b.r); }
  float s = h.size, st = 1 + min(2.2f, sp * .16f / s), sq = 1 - h.squash; V3 d = sp > 1e-4f ? h.vel * (1 / sp) : V3{0, 1, 0};
  float w = 1.15f * s * (1 + .8f * h.squash) / sqrtf(mix(1, st, .5f)), hh = 2.3f * s * sq / sqrtf(mix(1, st, .35f)), dd = .42f * s; // stretch along the direction of travel
  w *= 1 + (st - 1) * fabsf(dot(d, b.r)); hh *= 1 + (st - 1) * fabsf(dot(d, b.u)); dd *= 1 + (st - 1) * 4 * fabsf(dot(d, b.f)); slab(v, h.p - b.f * (dd * .5f - .2f * s), b, w, hh, dd, col, .74f, .88f);
}
// The trail is the cursor extruded along its own path; it narrows with age instead of fading.
template <class FN> void drawTrail(View& v, FN pos, double t, double t0, float life, float w, float h, int steps, V3 up0 = {0, 1, 0}, float gap = 0, float n0 = 3, float n1 = 15, float bias = 1) {
  V3 P0, S0, U0; bool have = false; w *= .60f; h *= .60f; gap = min(gap, .35f * w / max(.01f, len(pos(t) - pos(t - .5)) * 2)); // never let go of the cursor
  for (int i = 0; i <= steps; i++) {
    double q = t - gap - life * powf(float(i) / steps, bias); if (q < t0) q = t0; V3 p = pos(q), d = norm(pos(q + .2) - pos(q - .2)); V3 s = cross(d, up0); if (len(s) < .05f) s = {1, 0, 0}; s = norm(s); V3 u = norm(cross(s, d)); float age = clamp(float((t - q) / life)); float k = powf(1 - age, .8f) * smooth(n0, n1, len(p - v.cam.p)); s = s * (w * k); u = u * (h * k);
    if (have) { // each face is a tapering strip: two parallelograms, one held to either edge, cover it exactly, so the silhouette never steps
      float dim = mix(1, .62f, age); V3 sm = len(s) < len(S0) ? s : S0, um = len(u) < len(U0) ? u : U0; auto Q = [&](V3 O, V3 A1, V3 B1, float m) { Prim& r = quad(v.op, FLAT, O, A1, B1, CLAY * (m * dim)); r.two = true; };
      auto cor = [&](float x, float y, bool n) { return n ? p + s * (.5f * x) + u * (.5f * y) : P0 + S0 * (.5f * x) + U0 * (.5f * y); };
      auto face = [&](float xa, float ya, float xb, float yb, V3 w0, float m) { V3 a = cor(xa, ya, false), b = cor(xb, yb, false); Q(a, w0, cor(xa, ya, true) - a, m); Q(b, -w0, cor(xb, yb, true) - b, m); };
      face(-1, 1, 1, 1, sm, .92f); face(-1, 1, -1, -1, -um, .7f); face(1, 1, 1, -1, -um, .7f); face(-1, -1, 1, -1, sm, .6f); }
    P0 = p; S0 = s; U0 = u; have = true; if (q <= t0) break;
  }
}

// ================================================================= extruded letters
// Basis: x = reading direction, y = letter up, z = towards the viewer; depth goes to -z.
struct LetterFx { V3 off; float face = 1; bool hide = false; V3 col = CREAM; bool useCol = false; };
inline float sansWidth(const Sans& S, const string& s, float size, float track = 0) { auto g = glyphs(s); float w = 0; for (size_t i = 0; i < g.size(); i++) { w += (S.g[g[i]].adv + track) * size; if (i + 1 < g.size()) w += S.kern[g[i] * S.n + g[i + 1]] * size; } return w - track * size; }
template <class FN> void extrude(View& v, const string& s, bool mono, V3 O, V3 X, V3 Y, float size, float depth, V3 face, V3 side, FN fx, float track = 0, u8 lit = 0) {
  auto g = glyphs(s); const Sans& S = F().disp; V3 Z = cross(X, Y); float x = 0; const float* sg = A()[mono ? "mono8_segs" : "disp_segs"].f(); const int* ix = A()[mono ? "mono8_segidx" : "disp_segidx"].i();
  for (size_t i = 0; i < g.size(); i++) {
    int c = g[i]; LetterFx f = fx(int(i)); float adv = mono ? .6f : S.g[c].adv + track; if (!f.hide && c) {
      V3 o = O + X * (x * size) + f.off; V3 fc = f.useCol ? f.col : face; Prim& p = quad(v.op, CUT, o, X, Y, mix(BLACK, fc, f.face)); p.tex = c; p.lit = lit;
      if (mono) { p.atlas = 3; p.O = o + Y * (.93f * size); p.U = X * (.6f * size); p.V = Y * (-1.25f * size); } else { const Glyph& G = S.g[c]; p.atlas = 0; p.O = o + X * (G.left * size) + Y * (G.top * size); p.U = X * (G.wem * size); p.V = Y * (-G.hem * size); }
      if (depth > 0) for (int k = 0; k < ix[c * 2 + 1]; k++) { const float* q = sg + (ix[c * 2] + k) * 4; V3 a = o + X * (q[0] * size) + Y * (q[1] * size), b = o + X * (q[2] * size) + Y * (q[3] * size); V3 n = norm(cross(b - a, Z)); float sh = .55f + .30f * n.x * .7f + .35f * dot(n, Y); Prim& r = quad(v.op, FLAT, a, b - a, Z * -depth, mix(BLACK, side * clamp(sh, .2f, 1), f.face)); r.two = true; r.lit = lit; }
    }
    x += adv; if (!mono && i + 1 < g.size()) x += S.kern[c * S.n + g[i + 1]];
  }
}

// ================================================================= flat panels (UI). Units are 1080p pixels, y down.
struct UI {
  View& v; V3 O{0, 0, 0}, X{1, 0, 0}, Y{0, -1, 0}; float k = 1; float alpha = 1; bool z = false;
  V3 at(float x, float y) const { return O + X * (x * k) + Y * (y * k); }
  Prim& base(Mat m, float x, float y, float w, float h, V3 c, float a) { Prim& p = quad(v.fw, m, at(x, y), X * (w * k), Y * (h * k), c); p.a = a * alpha; p.lit = z; return p; }
  void rect(float x, float y, float w, float h, V3 c, float a = 1, float r = 0, float stroke = 0) { float e = 2; Prim& p = base(FRECT, x - e, y - e, w + 2 * e, h + 2 * e, c, a); p.p[0] = r * k; p.p[1] = stroke * k; p.p[3] = e * k; }
  void shadow(float x, float y, float w, float h, float soft, float a, float r = 0) { Prim& p = base(FRECT, x - soft, y - soft, w + 2 * soft, h + 2 * soft, INK, a); p.p[0] = r * k + soft * k * .5f; p.p[2] = soft * k * 1.6f; p.p[3] = soft * k; }
  // font: 0 display, 1 title, 2 ui. y is the baseline
  float text(int font, float x, float y, float size, const string& s, V3 c, float a = 1, float track = 0) {
    const Sans& S = font == 0 ? F().disp : font == 1 ? F().title : F().ui; auto g = glyphs(s); for (size_t i = 0; i < g.size(); i++) { const Glyph& G = S.g[g[i]]; if (g[i]) { Prim& p = base(FSANS, x + G.left * size, y - G.top * size, G.wem * size, G.hem * size, c, a); p.tex = g[i]; p.atlas = font; p.p[0] = size * k; } x += (G.adv + track) * size; if (i + 1 < g.size()) x += S.kern[g[i] * S.n + g[i + 1]] * size; } return x;
  }
  static float width(int font, float size, const string& s, float track = 0) { return sansWidth(font == 0 ? F().disp : font == 1 ? F().title : F().ui, s, size, track); }
  // monospace; y is the baseline; bold = JetBrains Mono ExtraBold
  float mono(float x, float y, float size, const string& s, V3 c, float a = 1, bool bold = false, int from = 0, int to = 9999) { auto g = glyphs(s); for (size_t i = from; i < g.size() && int(i) < to; i++) if (g[i]) { Prim& p = base(FMONO, x + i * .6f * size, y - .93f * size, .6f * size, 1.25f * size, c, a); p.tex = g[i]; p.atlas = bold; p.p[0] = size * k; } return x + g.size() * .6f * size; }
};
