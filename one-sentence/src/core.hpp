// Maths, easing, springs, seeded noise and the asset loader.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>
#include "../build/timeline.h"
using std::vector; using std::string; using std::min; using std::max;
typedef uint8_t u8; typedef uint32_t u32;
constexpr float PI = 3.14159265f;

struct V3 { float x = 0, y = 0, z = 0; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline V3 operator*(float s, V3 a) { return a * s; }
inline V3 operator*(V3 a, V3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
inline V3 operator-(V3 a) { return {-a.x, -a.y, -a.z}; }
inline V3& operator+=(V3& a, V3 b) { a = a + b; return a; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float len(V3 a) { return std::sqrt(dot(a, a)); }
inline V3 norm(V3 a) { float l = len(a); return l > 1e-9f ? a * (1 / l) : V3{0, 0, 1}; }
inline float clamp(float x, float a = 0, float b = 1) { return x < a ? a : x > b ? b : x; }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline V3 mix(V3 a, V3 b, float t) { return a + (b - a) * t; }
inline float smooth(float a, float b, float x) { float t = clamp((x - a) / (b - a)); return t * t * (3 - 2 * t); }
// progress of t through [a,b], clamped
inline float seg(double t, double a, double b) { return clamp(float((t - a) / (b - a))); }
inline V3 rotAxis(V3 v, V3 k, float a) { float c = cosf(a), s = sinf(a); return v * c + cross(k, v) * s + k * (dot(k, v) * (1 - c)); }

// ---- custom easing: every move in the film goes through one of these
inline float outExpo(float x) { return x >= 1 ? 1 : 1 - powf(2, -10 * x); }
inline float inExpo(float x) { return x <= 0 ? 0 : (powf(2, 10 * x) - 1) / 1023.f; }
inline float outQuint(float x) { x = 1 - x; return 1 - x * x * x * x * x; }
inline float outPow(float x, float p) { return 1 - powf(1 - clamp(x), p); }
inline float inPow(float x, float p) { return powf(clamp(x), p); }
// asymmetric S-curve: k is where the fastest point sits
inline float whip(float x, float k = .35f, float p = 3.f) { x = clamp(x); return x < k ? k * powf(x / k, p) : 1 - (1 - k) * powf((1 - x) / (1 - k), p); }
// damped spring, step response. t in frames, f in cycles per beat-ish, d damping
inline float spring(double t, float freq = .06f, float damp = .12f) {
  if (t <= 0) return 0; float x = float(t); return 1 - expf(-damp * x) * (cosf(2 * PI * freq * x) + damp / (2 * PI * freq) * sinf(2 * PI * freq * x));
}
// decaying impulse for shakes and recoils
inline float kick(double t, float decay = .12f) { return t < 0 ? 0 : expf(-decay * float(t)); }

// ---- seeded noise
inline u32 hashu(u32 x) { x ^= x >> 16; x *= 0x7feb352dU; x ^= x >> 15; x *= 0x846ca68bU; x ^= x >> 16; return x; }
inline float hash1(u32 a, u32 b = 0, u32 c = 0) { return hashu(a * 73856093u ^ hashu(b * 19349663u + 77u) ^ hashu(c * 83492791u + 1234567u)) * (1.f / 4294967296.f); }
inline float vnoise(float x, u32 seed) { float f = floorf(x), t = x - f; t = t * t * t * (t * (t * 6 - 15) + 10); int i = int(f); return mix(hash1(u32(i + 100000), seed), hash1(u32(i + 100001), seed), t) * 2 - 1; }

// ---- colour. Everything is composited in linear light.
inline float toLin(float s) { return s <= .04045f ? s / 12.92f : powf((s + .055f) / 1.055f, 2.4f); }
inline V3 hex(u32 h) { return {toLin(((h >> 16) & 255) / 255.f), toLin(((h >> 8) & 255) / 255.f), toLin((h & 255) / 255.f)}; }
static const V3 BLACK = hex(0x11100E), CREAM = hex(0xF3EEE3), CLAY = hex(0xD97757), RED = hex(0xFF3B30), GREEN = hex(0x5FD38D), INK = hex(0x11100E);

// ---- assets
struct Arr { int type = 0, dim[4] = {0, 0, 0, 0}; vector<u8> raw; const u8* u() const { return raw.data(); } const int* i() const { return (const int*)raw.data(); } const float* f() const { return (const float*)raw.data(); } };
struct Assets {
  std::map<string, Arr> a; int glyphOf[70000];
  void load(const char* path) {
    FILE* f = fopen(path, "rb"); if (!f) { fprintf(stderr, "missing %s: run tools/bake.py\n", path); exit(1); }
    u32 n; if (fread(&n, 4, 1, f) != 1) exit(1);
    for (u32 k = 0; k < n; k++) { char nm[33] = {0}; u32 h[6]; if (fread(nm, 32, 1, f) != 1 || fread(h, 4, 6, f) != 6) exit(1); Arr& r = a[nm]; r.type = h[0]; size_t s = 1; for (int j = 0; j < 4; j++) { r.dim[j] = h[2 + j]; s *= h[2 + j]; } r.raw.resize(s * (h[0] ? 4 : 1)); if (fread(r.raw.data(), 1, r.raw.size(), f) != r.raw.size()) exit(1); }
    fclose(f); memset(glyphOf, 0, sizeof glyphOf); Arr& cm = a["charmap"]; for (int i = 0; i < cm.dim[0]; i++) glyphOf[cm.i()[i]] = i;
  }
  Arr& operator[](const char* s) { auto it = a.find(s); if (it == a.end()) { fprintf(stderr, "no asset %s\n", s); exit(1); } return it->second; }
};
inline Assets& A() { static Assets x; return x; }
// UTF-8 string -> glyph indices
inline vector<int> glyphs(const string& s) {
  vector<int> r; for (size_t i = 0; i < s.size();) { u8 c = s[i]; int cp, n; if (c < 128) cp = c, n = 1; else if (c < 224) cp = c & 31, n = 2; else if (c < 240) cp = c & 15, n = 3; else cp = c & 7, n = 4; for (int k = 1; k < n; k++) cp = cp << 6 | (s[i + k] & 63); r.push_back(cp < 70000 ? A().glyphOf[cp] : 0); i += n; } return r;
}
struct Glyph { int off, w, h; float left, top, adv, wem, hem; };
struct Sans { const u8* sdf; const float* kern; vector<Glyph> g; int n; };
struct Mono { const u8* sdf; int n, h, w; };
struct Rip { const u8* p[9][11]; };
struct Fonts {
  Sans disp, title, ui; Mono m5, m8; vector<Rip> rip; vector<vector<u8>> store; const u8 *fg, *fl; int nfile;
  static Sans sans(const char* nm) { string s(nm); Sans r; r.sdf = A()[(s + "_sdf").c_str()].u(); Arr& k = A()[(s + "_kern").c_str()]; r.kern = k.f(); r.n = k.dim[0]; Arr& m = A()[(s + "_meta").c_str()]; for (int i = 0; i < m.dim[0]; i++) { const float* q = m.f() + i * 8; r.g.push_back({int(q[0]), int(q[1]), int(q[2]), q[3], q[4], q[5], q[6], q[7]}); } if (s == "disp") { float* K = const_cast<float*>(r.kern); for (int i = 0; i < r.n; i++) K[i] = K[i * r.n] = 0; r.g[0].adv *= 1.45f; } return r; } // display words need air between them
  static Mono mono(const char* nm) { Arr& a = A()[nm]; return {a.u(), a.dim[0], a.dim[1], a.dim[2]}; }
  void init() {
    disp = sans("disp"); title = sans("title"); ui = sans("ui"); m5 = mono("mono5"); m8 = mono("mono8"); fg = A()["file_glyph"].u(); fl = A()["file_lum"].u();
    Arr& t = A()["file_tex"]; nfile = t.dim[0]; int H = t.dim[1], W = t.dim[2]; rip.resize(nfile);
    for (int f = 0; f < nfile; f++) for (int lu = 0; lu < 9; lu++) for (int lv = 0; lv < 11; lv++) {
      int w = W >> lu, h = H >> lv; if (!lu && !lv) { rip[f].p[0][0] = t.u() + size_t(f) * W * H; continue; }
      store.emplace_back(size_t(w) * h); u8* d = store.back().data(); rip[f].p[lu][lv] = d;
      if (lu) { const u8* s = rip[f].p[lu - 1][lv]; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) d[y * w + x] = (s[y * w * 2 + x * 2] + s[y * w * 2 + x * 2 + 1] + 1) >> 1; }
      else { const u8* s = rip[f].p[0][lv - 1]; for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) d[y * w + x] = (s[y * 2 * w + x] + s[(y * 2 + 1) * w + x] + 1) >> 1; }
    }
  }
};
inline Fonts& F() { static Fonts x; return x; }
