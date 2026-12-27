// Sections 1-2: BREAK, ONE SENTENCE. Section 3: DIVE.
#pragma once
#include <array>
#include "world.hpp"
struct ShotSpec { int spp = 16; float shutter = .6f; };
struct Post { V3 flash = CREAM; float flashA = 0, vignette = .22f, grain = 1.7f; };
#define SCENE double t, double dt, vector<View>& vs, Renderer& R, Post& post
inline View& view(vector<View>& vs, Cam a, Cam b) { vs.emplace_back(); View& v = vs.back(); v.cam = a; v.cam2 = b; return v; }
inline Cam screenShake(double t, double t0, float amp, float decay = .16f, u32 seed = 1) { Cam c = Cam::screen(); float k = amp * kick(t - t0, decay); c.p.x += k * vnoise(float(t) * .55f, seed); c.p.y += k * vnoise(float(t) * .55f, seed + 1); return c; }

static const char* ERRL[5] = {"TypeError: Cannot read properties of undefined", "    at cartTotal (shop/src/checkout/total.js:6:23)", "    at amountDue (shop/src/checkout/total.js:12:17)", "    at checkout (shop/src/checkout/checkout.js:10:15)", "    at async post (shop/src/api/routes.js:21:19)"};

inline void sceneBreak(SCENE) {
  if (t < T::err_floor) {
    double last = t < T::err_first ? T::err_slam : t < T::err_ten ? T::err_first : T::err_ten; for (int f : T::L_ten) if (t >= f) last = f; Cam c = t < T::err_slam ? Cam::screen() : screenShake(t, last, t < T::err_first ? 34 : t < T::err_ten ? 26 : 15); View& v = view(vs, c, c); UI u{v};
    if (t < T::blink_off) { float br = 1 + .025f * sinf(float(t) / 24 * PI); float h = 760 * br, w = h * .5f; u.rect(420 - w / 2, 540 - h / 2, w, h, CLAY); return; } // the first frame of the film: one monolith
    if (t < T::blink_on) return;
    float cx = 154;
    if (t < T::err_slam) { float q = float(t - T::blink_on), h = 760 * (1 - .10f * inPow(q / 6, 2)), w = 380 * (1 + .10f * inPow(q / 6, 2)); u.rect(420 - w / 2, 920 - h, w, h, CLAY); return; }
    if (t < T::err_first) { // the error lands where the cursor stood, at the cursor's own height, and knocks it out of the frame
      static float w1 = sansWidth(F().disp, "TypeError", 1); float q = float(t - T::err_slam), S = 2140 / w1, s = 1 + .16f * powf(1 - clamp(q / 5), 3) + .0016f * q; UI b = u; b.k = s; b.O = {90 - 90 * s, -(540 - 540 * s), 0}; b.text(0, 70, 540 + S * .345f, S, "TypeError", RED);
      float x = 420 + 210 * q + 26 * q * q, sp = 210 + 52 * q; if (x < 2600) u.rect(x - 190 - sp * .2f, 160 + 40 * q, 380 + sp * .4f, 760 - 70 * q, CLAY); return; }
    if (t < T::err_ten) { double q = t - T::err_first; float s = 1 + .35f * powf(1 - clamp(float(q) / 5), 3); UI b = u; b.k = s; b.O = {cx - cx * s, -(560 - 560 * s), 0}; string e(ERRL[0]); b.mono(cx, 440, 117, e.substr(0, 22), RED, 1, true); b.mono(cx, 592, 117, e.substr(23), RED, 1, true); float fl = kick(q, .2f); u.rect(cx + 30 * fl, 664 + 20 * fl, 70, 152 * (1 - .3f * fl), CLAY); return; }
    int n = 1; for (int f : T::L_ten) if (t >= f) n++; for (int i = 0; i < n; i++) u.mono(cx, 118 + i * 96, 52.f, ERRL[i % 5], RED, i % 5 ? .78f : 1, true);
    float fl = kick(t - last, .4f); u.rect(cx + 10 * fl, 118 + n * 96 - 62, 35, 84 * (1 - .25f * fl), CLAY); return;
  }
  if (t >= T::red_full) { if (t < T::cut_black) { Cam c = Cam::screen(); view(vs, c, c).env.bg = RED; vs.back().env.bgTop = RED; post.vignette = 0; } else { Cam c = Cam::screen(); view(vs, c, c); } return; }
  // A corridor of logs. Four planes slam in on four beats, then close on the cursor.
  auto camAt = [&](double t) { float sh = 0; for (int f : {T::err_floor, T::err_ceiling, T::err_left, T::err_right, T::err_close, T::err_close + 24, T::err_close + 36, T::err_close + 48}) sh += kick(t - f, .18f); float p = seg(t, 96, 252); Cam c = Cam::ypr({0, 1.5f, 30 - 22 * p}, 0, -.02f, .10f * sinf(p * 2.2f) , 62); c.shake(.018f * sh * vnoise(t * .5f, 3), .022f * sh * vnoise(t * .5f, 4), .02f * sh * vnoise(t * .4f, 5)); return c; };
  View& v = view(vs, camAt(t), camAt(t + dt)); v.env.fog0 = 60; v.env.fog1 = 620; float cl = inPow(seg(t, T::err_close - 30, T::red_full), 2.6f); float w = mix(44, 1.6f, cl), h = mix(25, 1.4f, cl); float zf = -560, inv = inPow(seg(t, 138, 246), 1.7f), sc = float(t - 96) * (.10f + .0035f * float(t - 96));
  struct Pl { int f; V3 O, U, V; }; float zn = 34; Pl pl[4] = {{T::err_floor, {-w, -h, zf}, {2 * w, 0, 0}, {0, 0, zn - zf}}, {T::err_ceiling, {-w, h, zn}, {2 * w, 0, 0}, {0, 0, zf - zn}}, {T::err_left, {-w, h, zn}, {0, 0, zf - zn}, {0, -2 * h, 0}}, {T::err_right, {w, h, zf}, {0, 0, zn - zf}, {0, -2 * h, 0}}};
  for (int i = 0; i < 4; i++) if (t >= pl[i].f - (i ? 6 : 0)) { // each wall accelerates in and arrives on the beat
    float in = i ? inPow(seg(t, pl[i].f - 6, pl[i].f), 2.4f) : 1; V3 off = i == 0 ? V3{0, -60 * (1 - in), 0} : i == 1 ? V3{0, 60 * (1 - in), 0} : i == 2 ? V3{-90 * (1 - in), 0, 0} : V3{90 * (1 - in), 0, 0}; Prim& p = quad(v.op, LOG, pl[i].O + off, pl[i].U, pl[i].V); p.two = true; p.tex = F().nfile - 1; p.str = i; float cw = i < 2 ? 88.f / 64 : 1.5f, rh = cw * 2.0f; float L0 = len(pl[i].U), L1 = len(pl[i].V);
    if (i < 2) { p.p[0] = 32 - L0 / cw * .5f; p.p[1] = L0 / cw; p.p[2] = (i ? 1 : -1) * sc * 2 + 20 * i; p.p[3] = L1 / rh; } else { p.p[0] = (i == 2 ? 1 : -1) * sc * 3 + 640; p.p[1] = L0 / cw; p.p[2] = 40.f * i - L1 / rh * .5f; p.p[3] = L1 / rh; }
    p.p[4] = inv; p.p[5] = .30f; p.p[6] = smooth(228, 250, t); }
  { float k = inPow(seg(t, 150, 250), 2); Prim& p = quad(v.op, FLAT, {-60, 40, zf + 1}, {120, 0, 0}, {0, -80, 0}, mix(BLACK, RED, k)); (void)p; }
  Hero he; float fl = 0; for (int f : {96, 120, 144, 168, 192, 216, 228, 240}) fl += kick(t - f, .16f); he.p = {4.5f * vnoise(t * .11f, 6) * fl, -2 + 1.2f * vnoise(t * .13f, 7), -26}; he.size = 3.6f * mix(1, .55f, cl); he.roll = .32f * fl * vnoise(t * .3f, 8); he.squash = .18f * fl; drawHero(v, he);
}

// ------------------------------------------------------------------ section 2
constexpr float PY = 640, PX = -30, PZ = 1480, PK = .04f; // the prompt is a ceiling over the edge of the city: 1 px = .04 units
constexpr float TX = 160, SW = 1560; // left edge and width of everything set in the prompt
constexpr float TY = 276, TL = 150, CH = 65; constexpr int WRAP = 22; // the request wraps after the first full stop: two lines, as wide as the words under it
struct XY { float x, y; }; inline XY chAt(int i) { return i < WRAP ? XY{TX + i * CH, TY} : XY{TX + (i - WRAP) * CH, TY + TL}; }
inline V3 pt2w(float x, float y, float up = 0) { return {PX + (x - 960) * PK, PY + up, PZ + (y - 540) * PK}; }
inline Cam promptCam(double t) { Cam c = Cam::ypr({PX, PY + 1483.7f * PK, PZ}, 0, -PI / 2, 0, 40); c.r = {1, 0, 0}; c.u = {0, 0, -1}; c.f = {0, -1, 0}; float p = float(t - 288); c.p.y -= p * .012f; return c; }
struct Tile { V3 off; float rx, rz; bool gone; };
inline Tile shatter(V3 p, double t, V3 hit) { // everything on the ceiling breaks outwards from where the cursor went through
  float d = hypotf(p.x - hit.x, p.z - hit.z); int a = int(floorf(p.x * 3 + 5000)), b = int(floorf(p.z * 3 + 5000)); double q = t - T::launch - d * .16f; Tile r{{0, 0, 0}, 0, 0, false}; if (q <= 0) return r; float s = float(q) + 3.5f * (1 - expf(-float(q) * .9f)), h = hash1(a, b), g = hash1(b, a); // a burst first, then ballistics
  V3 out = norm(V3{p.x - hit.x, 0, p.z - hit.z} + V3{(h - .5f) * 2, 0, (g - .5f) * 2}); r.off = out * (s * (.55f + .8f * h)) + V3{0, s * (1.1f + 1.2f * g) - s * s * .02f, 0}; r.rx = s * (h - .5f) * .25f; r.rz = s * (g - .5f) * .25f; return r;
}
inline void drawPrompt(View& v, double t, V3 hit, bool showHero) {
  bool brk = t >= T::launch; int typed = 0; for (int f : T::L_typing) if (t >= f) typed++; string s(T::sentence); UI u{v, pt2w(0, 0), {1, 0, 0}, {0, 0, 1}, PK};
  float sz = CH / .6f; XY caret = chAt(typed); bool vis = t >= T::prompt;
  if (!brk) { if (vis) { u.mono(TX - CH * 1.32f, TY, sz, ">", CREAM, .45f, true); if (t < T::card) { u.mono(TX, TY, sz, s.substr(0, min(typed, WRAP)), CREAM, 1, true); if (typed > WRAP) u.mono(TX, TY + TL, sz, s.substr(WRAP, typed - WRAP), CREAM, 1, true); } else for (int i = 0; i < typed; i++) { float j = t < T::coil ? .8f * kick(t - T::card, .34f) : .9f + 2.4f * kick(t - T::coil, .30f); XY c = chAt(i); UI w = u; w.O = w.O + V3{(hash1(i, 41) - .5f) * .30f * j, 0, (hash1(i, 42) - .5f) * .62f * j}; w.mono(c.x, c.y, sz, s.substr(i, 1), CREAM, 1, true); } } }
  else for (int i = 0; i < int(s.size()); i++) { XY c = chAt(i); V3 p = pt2w(c.x + CH * .5f, c.y - 38); Tile q = shatter(p, t, hit); UI w = u; w.O = w.O + q.off; w.mono(c.x, c.y, sz, s.substr(i, 1), CREAM, 1, true); }
  auto hero = [&] { if (!showHero || !vis) return;
    Hero h; h.size = 2.5f; float cx = caret.x + CH * .5f, cy = caret.y - 38; double lastKey = T::prompt; for (int f : T::L_typing) if (t >= f) lastKey = f; bool on = t < T::L_typing[0] ? t < 296 || true : (t - lastKey < 16 || t >= T::coil - 10 || int((t - lastKey) / 11) % 2 == 0); float tap = (kick(t - lastKey, .5f) + 1.6f * kick(t - T::card, .3f)) * (typed ? 1 : 0); h.squash = .10f * tap;
    float co = t >= T::coil ? 1 - .22f * kick(t - T::coil, .5f) * cosf(float(t - T::coil) * 1.3f) : 0; h.squash += .52f * co; h.roll = -.0f; h.p = pt2w(cx + 2.5f * co * sinf(float(t) * 2.4f), cy + 46 * co, 1.0f); if (on) drawHero(v, h); };
  static float size1 = sansWidth(F().disp, "ONE SENTENCE.", 1); float S = SW / size1, base = 842; float slam = kick(t - T::card, .42f); if (t < T::card) return hero();
  auto g = glyphs("ONE SENTENCE."); vector<float> gx; float x = 0; for (size_t i = 0; i < g.size(); i++) { gx.push_back((x + F().disp.g[g[i]].adv * .5f) * S); x += F().disp.g[g[i]].adv + (i + 1 < g.size() ? F().disp.kern[g[i] * F().disp.n + g[i + 1]] : 0); }
  extrude(v, "ONE SENTENCE.", false, pt2w(TX, base, 2.2f), {1, 0, 0}, {0, 0, -1}, S * PK, 1.5f, CREAM, CREAM * .17f, [&](int i) { LetterFx f; if (!brk && t < T::coil) f.off = V3{0, 9 * slam * cosf(float(t - T::card) * .5f), 0} + V3{(hash1(i, 45) - .5f) * .5f * slam, 0, (hash1(i, 46) - .5f) * 1.4f * slam}; if (!brk && t >= T::coil) { float j = .45f + 1.5f * kick(t - T::coil, .30f); f.off = {(hash1(i, 43) - .5f) * .5f * j, 0, (hash1(i, 44) - .5f) * 1.5f * j}; } if (brk) f.off = shatter(pt2w(TX + gx[i], base - S * .35f), t, hit).off * 1.25f; return f; });
  hero();
}
inline void enterKey(SCENE) {
  float press = t < T::key_hit ? inPow(seg(t, T::key_hit - 7, T::key_hit), 2.6f) : 1; if (t >= T::key_hit) press = 1 - .06f * (spring(t - T::key_hit, .11f, .25f)); float dy = -11 * press - 90 * inPow(seg(t, T::key_hit + 5, T::coil), 2.2f);
  auto cam = [&](double t) { float p = seg(t, T::key_cut, T::key_hit); Cam c = Cam::look({-10 + 6 * p, 62 - 9 * p, 58 - 8 * p}, {2, -4, -1}, -.06f, 44); float k = kick(t - T::key_hit, .2f); c.shake(.03f * k * vnoise(t * .7f, 1), -.05f * k * cosf(float(t - T::key_hit) * .9f), .02f * k * vnoise(t * .7f, 2)); return c; };
  View& v = view(vs, cam(t), cam(t + dt)); v.env.fog0 = 70; v.env.fog1 = 170;
  auto key = [&](float x, float z, float w, float d, float y, V3 c, const char* label, float ls, bool main) { Frame3 b; slab(v, {x, y - 9, z}, b, w, 18, d, c, main ? .50f : .55f, 1); UI u{v, {x - w / 2, y + .02f, z - d / 2}, {1, 0, 0}, {0, 0, 1}, .1f}; u.z = true; V3 ink = main ? INK : CREAM; if (main) { u.rect(14, 14, w * 10 - 28, d * 10 - 28, INK, .10f, 0, 3); u.text(1, 52, d * 10 - 62, ls, label, ink); u.mono(w * 10 - 250, d * 10 - 70, 330, "⏎", ink, 1, true); } else u.text(1, 40, d * 10 - 50, ls, label, ink, .32f); };
  V3 dk = hex(0x25221E); key(0, 0, 92, 40, dy, CREAM, "enter", 170, true); key(-68, 0, 40, 40, 0, dk, "'", 150, false); key(-111, 0, 40, 40, 0, dk, ";", 150, false); key(-52, -43, 40, 40, 0, dk, "]", 130, false); key(-95, -43, 40, 40, 0, dk, "[", 130, false); key(10, -43, 80, 40, 0, dk, "\\", 130, false); key(74, 0, 50, 40, 0, dk, "4", 130, false); key(-16, 43, 124, 40, 0, dk, "shift", 110, false); key(-104, 43, 48, 40, 0, dk, "/", 130, false); key(76, 43, 50, 40, 0, dk, "1", 130, false); key(78, -43, 50, 40, 0, dk, "7", 130, false);
}
inline void sceneSentence(SCENE) {
  if (t >= T::key_cut && t < T::coil) { enterKey(t, dt, vs, R, post); return; }
  auto cam = [&](double t) { Cam c = promptCam(t); if (t >= T::coil) { float q = seg(t, T::coil, T::launch); c.p.y -= 2.5f * inPow(q, 2); c.shake(.0012f * q * vnoise(t * .9f, 4), .0012f * q * vnoise(t * .9f, 5), 0); } return c; };
  View& v = view(vs, cam(t), cam(t + dt)); drawPrompt(v, t, {}, true);
}

// ------------------------------------------------------------------ section 3: one unbroken move
static const V3 HIT = pt2w(chAt(46).x + CH * .5f, chAt(46).y - 38);
inline const Path& divePath() {
  static Path p{{{480, HIT + V3{0, 1, 0}}, {486, HIT + V3{0, -36, -6}}, {498, {-8, PY - 76, 1432}}, {512, {-20, PY - 112, 1374}}, {524, {-30, PY - 196, 1318}}, {536, {-34, 318, 1258}}, {548, {-35, 176, 1192}}, {560, {-34, 70, 1130}}, {574, {-34, 20, 1068}}, {600, {-26, 12, 925}}, {612, {-30, 34, 848}}, {625, {-33, 82, 762}}, {637, {-31, 52, 680}}, {648, {-30, 14, 605}}, {660, {-45, 8, 524}}, {674, {-13, 7, 431}}, {686, {-24, 11, 352}}, {696, {-30, 14, 285}}, {708, {-26, 17, 208}}, {720, {2, 24, 158}}, {736, {92, 50, 154}}, {752, {150, 170, 150}}, {768, {168, 330, 128}}}}; return p;
}
inline V3 hero3(double t) { return divePath().at(t); }
inline Cam diveCam(double t) {
  // chase: sit a fixed distance back along the cursor's own path
  float D = mix(34, 30, smooth(560, 600, t)); D = mix(D, 46, smooth(728, 768, t)); V3 h = hero3(t); double a = t - 40, b = t; for (int i = 0; i < 24; i++) { double m = (a + b) / 2; if (len(hero3(m) - h) > D) a = m; else b = m; } V3 p = hero3(b); V3 at = hero3(t + 2.5) ;
  float lev = smooth(558, 582, t) * (1 - smooth(726, 746, t)); p += V3{0, 5.5f * lev, 0}; p += V3{4.5f * sinf(float(t - 576) * .045f) * lev, 0, 0};
  { // out over the skyline first, the horizon held; then the plunge, and level again on the street
    static Path off{{{480, {0, 30, 12}}, {490, {0, 22, 34}}, {500, {3, 14, 42}}, {513, {5, 13, 40}}, {524, {4, 27, 33}}, {536, {-3, 37, 20}}, {548, {-4, 34, 22}}, {560, {-2, 21, 29}}, {574, {0, 8, 30}}}}, look{{{480, {0, -40, -3}}, {490, {0, -22, -46}}, {500, {0, -7, -60}}, {513, {0, -12, -56}}, {524, {0, -32, -32}}, {536, {0, -32, -13}}, {548, {0, -27, -22}}, {560, {0, -12, -36}}, {574, {0, -2, -44}}}};
    float w = 1 - smooth(557, 576, t); p = mix(p, h + off.at(t), w); at = mix(at, h + look.at(t), w); }
  { float k = smooth(70, 330, h.y) * (t > 700); float k2 = smooth(724, 740, t); V3 side = h + mix(V3{-24, -4, 5}, V3{-20, 15, 84}, k); p = mix(p, side, k2); at = mix(at, h + V3{0, 0, 0}, k2); }
  if (t < 497) { Cam s = promptCam(480); float k = smooth(481, 497, t); V3 q = s.p; V3 thru = HIT + V3{-1.0f, PY + 59.3f - HIT.y, .6f}; float w = whip(seg(t, 480, 493), .30f, 1.5f); q = mix(s.p, thru, w); q.y = mix(s.p.y, PY - 40, inPow(seg(t, 481, 500), 1.9f)); p = mix(q, p, k * k); at = mix(q + V3{0, -40, 0}, at, k); }
  V3 f = norm(at - p); float dn = smooth(-.55f, -.95f, f.y); V3 up = norm(mix(V3{0, 1, 0}, V3{0, 0, -1}, dn)); if (f.y > .3f) up = norm(up - V3{f.x, 0, f.z} * smooth(.3f, 1, f.y)); Cam c; c.p = p; c.f = f; c.r = norm(cross(f, up)); c.u = cross(c.r, f); float fov = mix(40, 74, smooth(482, 520, t)); fov = mix(fov, 80, smooth(576, 600, t)); fov = mix(fov, 66, smooth(730, 768, t)); c.foc = .5f / tanf(fov * PI / 360);
  { float spin = .30f * smooth(510, 534, t) * (1 - smooth(546, 578, t)); c.r = rotAxis(c.r, c.f, spin); c.u = cross(c.r, c.f); }
  V3 lat = divePath().vel(t + 4) - divePath().vel(t - 4); float roll = clamp(dot(lat, c.r) * -.055f, -.6f, .6f) * smooth(560, 600, t); float sh = 0; for (int g : T::L_gates) sh += kick(t - g, .16f); sh += .9f * kick(t - T::launch, .10f) + 1.1f * kick(t - T::pullout, .13f) + .10f; c.shake(.016f * sh * vnoise(t * .42f, 11), .020f * sh * vnoise(t * .42f, 12), roll + .02f * sh * vnoise(t * .35f, 13)); return c;
}
inline float brokenRed(int, const Bld&) { return 0; } // red is only ever the failure itself
// a folder stands across the avenue; the cursor goes through it on the beat
inline void gate(View& v, Renderer& R, double t, int hitF, float z, const char* name, V3 hit, int mode = 0) {
  if (t < hitF - (hitF < 620 ? 104 : 60) || t > hitF + 40) return; const int NX = mode == 2 ? 6 : 12, NY = mode == 2 ? 4 : 9; float W = 57, H = 46, x0 = -58.5f; int id = R.addStr(name); float em = min(24.f, W / (strlen(name) * .6f + .6f)); double q = t - hitF; V3 c0 = CREAM;
  auto piece = [&](float x, float y, float w, float h, int a, int b) {
    V3 c{x + w / 2, y + h / 2, z}; Frame3 fr; V3 off;
    if (q > 0 && mode == 1) { bool L = c.x < x0 + W * .5f; float hinge = L ? x0 : x0 + W, rel = c.x - hinge, an = 1.95f * (1 - expf(-.30f * float(q))), sg = L ? 1.f : -1.f; off = V3{rel * cosf(an) - rel, 0, -fabsf(rel) * sinf(an)}; float s = max(0.f, float(q) - 5); off += V3{-sg * .9f * s, .10f * s * (hash1(b, 3) - .3f), -1.6f * s}; fr.r = rotAxis(fr.r, {0, 1, 0}, sg * an); fr.f = cross(fr.r, fr.u); } // doors, thrown open
    else if (q > 0 && mode == 2) { float r1 = hash1(a, b, hitF), r2 = hash1(b, a, hitF + 1), s = float(q) + 2.5f * (1 - expf(-float(q))); V3 d = c - V3{hit.x, hit.y, z}, out = norm(d + V3{(r1 - .5f) * 8, (r2 - .5f) * 8, 0}); off = out * (s * (1.5f + 1.1f * r1)) + V3{0, -.02f * s * s, s * (.6f + 2.4f * r2)}; V3 ax = norm({r1 - .5f, r2 - .5f, .25f}); float an = s * (r2 - .5f) * .42f; fr.r = rotAxis(fr.r, ax, an); fr.u = rotAxis(fr.u, ax, an); fr.f = cross(fr.r, fr.u); } // a wall, blown back at the lens
    else if (q > 0) { V3 d = c - V3{hit.x, hit.y, z}; float dist = len(d), s = max(0.f, float(q) - dist * .035f); float r1 = hash1(a, b, hitF), r2 = hash1(b, a, hitF + 1); V3 out = norm(d + V3{(r1 - .5f) * 5, (r2 - .5f) * 5, 0}); float sp = 3.1f / (1 + dist * .045f) + .5f; off = out * (s * sp * 1.6f) + V3{0, -.012f * s * s, -s * (2.2f + 2.6f * r1) / (1 + dist * .05f)}; float an = s * (r2 - .5f) * .55f; V3 ax = norm({r1 - .5f, r2 - .5f, .3f}); fr.r = rotAxis(fr.r, ax, an); fr.u = rotAxis(fr.u, ax, an); fr.f = cross(fr.r, fr.u); }
    V3 cc = c + off; slab(v, cc, fr, w, h, 2.2f, c0 * .9f, .42f, .8f); V3 o = cc - fr.r * (w / 2) + fr.u * (h / 2) + fr.f * 1.13f; Prim& p = quad(v.op, LABEL, o, fr.r * w, fr.u * -h, c0 * .9f); p.col2 = INK; p.atlas = 1; p.theme = 1; p.str = id; p.p[2] = em; p.p[0] = (x0 + (W - em * .6f * strlen(name)) / 2) - x; p.p[1] = (y + h) - (H * .5f + em * .62f); };
  for (int i = 0; i < NX; i++) for (int j = 0; j < NY; j++) piece(x0 + W * i / NX, H * j / NY, W / NX, H / NY, i, j);
  for (int i = 0; i < 5; i++) piece(x0 + W * i / NX, H, W / NX, 5, i, 20); // the folder tab
}
inline void darkCity(View& v, double t, float ink = 1) { v.env.t = t; v.env.traffic = 1; v.env.gutter = .16f; City::ground(v, hex(0x0E0D0B)); (void)ink; }
inline void sceneDive(SCENE) {
  View& v = view(vs, diveCam(t), diveCam(t + dt)); float alt = v.cam.p.y; v.env.fog0 = 50; v.env.fog1 = 820; v.env.mist = .75f * smooth(60, 300, alt); v.env.inkMul = mix(1.9f, t > 700 ? 3.0f : 3.4f, smooth(80, 260, alt)); if (t < 590) for (int i = 0; i < 9; i++) v.env.lights.push_back({{-30, 26, 1090.f - 34 * i}, 80, .8f * smooth(498, 530, t) * (1 - smooth(572, 590, t))}); { float k = smooth(60, 260, alt); v.env.fog0 = mix(v.env.fog0, 420, k); v.env.fog1 = mix(v.env.fog1, 4600, k); } darkCity(v, t);
  v.env.lights.push_back({hero3(t), 62, 1.15f}); C().emit(v, [&](int i, const Bld& b) { Fx f; f.red = brokenRed(i, b); return f; }, 1e9, 230); C().dress(v, R, [&](int i, const Bld& b) { return Fx(); }, 520, true);
  static const char* names[3] = {"shop/", "src/", "checkout/"}; for (int i = 0; i < 3; i++) gate(v, R, t, T::L_gates[i], hero3(T::L_gates[i]).z, names[i], hero3(T::L_gates[i]), i);
  if (t < 540) { // the ceiling itself, in plates
    for (int i = -14; i < 14; i++) for (int j = -9; j < 9; j++) { float s = 5.2f; V3 c{HIT.x + (i + .5f) * s, PY - .4f, HIT.z + (j + .5f) * s}; Tile q = shatter(c, t, HIT); if (len(q.off) > 70) continue; Frame3 b; b.f = rotAxis(b.f, {1, 0, 0}, q.rx); b.u = rotAxis(b.u, {1, 0, 0}, q.rx); b.r = rotAxis(b.r, {0, 0, 1}, q.rz); b.u = cross(b.f, b.r); bool still = len(q.off) < .001f; slab(v, c + q.off, b, s * (still ? 1.001f : .985f), .6f, s * (still ? 1.001f : .985f), still ? BLACK : hex(0x2B2722), .5f, 1); }
    drawPrompt(v, t, HIT, false); }
  Hero h; h.p = hero3(t); h.vel = divePath().vel(t); h.acc = {0, 0, 0}; h.size = mix(mix(2.5f, 4.2f, smooth(484, 506, t)), 2.0f, smooth(562, 592, t)) * mix(1, 1.9f, smooth(724, 764, t)); if (t < 484) h.vel = h.vel * .4f; drawHero(v, h); float tw = mix(mix(1.1f, 3.9f, smooth(486, 502, t)), 2.1f, smooth(560, 585, t)); drawTrail(v, hero3, t, 481, mix(9, 24, smooth(560, 585, t)), tw, tw * 1.6f, 300, {0, 1, 0}, .3f, mix(6, 4, smooth(574, 600, t)), mix(44, 24, smooth(574, 600, t)), 2);
}
