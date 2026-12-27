// Section 7: SURFACE. Section 8: YOUR CALL. Section 9: TITLE.
#pragma once
#include "s_fix.hpp"
static const char* MINUS = "for (let i = 0; i <= items.length; i++) {"; static const char* PLUS = "for (let i = 0; i < items.length; i++) {";
constexpr float PG = 2.9f, PGX = 129, PGZ = 146; // file page: px per city unit and its centre
static const V3 PAPER = CREAM, PAPER2 = hex(0xE4DCCC), MUTE = hex(0x6B6458), DARK2 = hex(0x25221E);
inline const vector<string>& totalJs() { static vector<string> L{"import { round } from '../lib/money.js';", "", "export function cartTotal(items) {", "  let total = 0;", "  for (let i = 0; i < items.length; i++) {", "    total += items[i].price * items[i].qty;", "  }", "  return round(total);", "}", "", "export function amountDue(cart, discount) {", "  const total = cartTotal(cart.items);", "  const off = discount ? discount(total) : 0;", "  return round(Math.max(0, total - off));", "}"}; return L; }
// cursor in flat scenes: same body language, two dimensions
inline void hero2(UI& u, float cx, float cy, float w, float h, float vx = 0, float vy = 0, float sq = 0) { float s = 1 + min(6.f, fabsf(vx) * .03f), sy = 1 + min(6.f, fabsf(vy) * .03f); w *= s / sqrtf(sy) * (1 + .7f * sq); h *= sy / powf(s, .45f) * (1 - sq); u.rect(cx - w / 2, cy - h / 2 + h * 0, w, h, CLAY); }

inline void pullback(SCENE) { // f1632-1715: from one rooftop to the whole file
  float p = seg(t, 1632, 1712); auto P = [](double t) { float p = seg(t, 1632, 1712); return whip(p, .52f, 2.0f); }; auto HS = [](double t) { return mix(1, .012f, whip(seg(t, 1656, 1710), .5f, 2.2f)); };
  auto cam = [&](double t) { float e = P(t); float s = 46 * powf(PG / 46, e), fov = mix(66, 16, powf(e, .8f)), foc = .5f / tanf(fov * PI / 360); float d = foc * 1080 / s; float k1 = 1 - outPow(seg(t, 1632, 1651), 3.5f); s *= 1 + 19 * powf(k1, 1.5f); d = foc * 1080 / s; Cam c = Cam::ypr({mix(mix(121.5f, 129.2f, min(1.f, k1 * 1.6f)), PGX, smooth(0, .5f, e)), 150 * HS(t) + d + 2.6f * k1, mix(mix(87, 85.5f, k1), PGZ, smooth(.1f, .8f, e))}, 0, -PI / 2 + .0001f, .30f * powf(1 - e, 1.6f), fov); float k = kick(t - 1632, .15f); c.shake(.006f * k * vnoise(t * .7f, 1), .006f * k * vnoise(t * .7f, 2), 0); return c; };
  View& v = view(vs, cam(t), cam(t + dt)); skyLight(v, 5000, 9000); v.env.shockR = 1e6; v.env.gutter = .55f; float hs = HS(t); v.env.shadowK = mix(.56f, 1, smooth(1676, 1708, t)); v.env.edge = 0; float sl = outPow(seg(t, 1650, 1664), 3);
  auto fx = [&](int i, const Bld& b) { Fx f; f.theme = 1; f.broken = 0; f.hs = hs; if (b.special == 2) f.hide = true; bool mine = b.special != 0; if (b.special && b.line == 4 && b.col > 21) f.dx = -6 * sl; if (!mine) { float gone = 1712 - 26 * clamp(b.order / 900); f.dy = -170 * hs * 0 - 4 * inPow(seg(t, gone - 22, gone), 2) - (t > gone - 1 ? 30 : 0); } return f; };
  castShadows(R, v, fx, {129, 0, 150}, 420); City::ground(v, CREAM); C().emit(v, fx, 1e9, hs > .5f ? 200 : 0);
  size_t n = v.op.size(); if (t < 1690) for (size_t i = 0; i < n; i++) if (v.op[i].mat == WALL) v.op[i].col = mix(GREEN, CREAM, 0); // the walls are still green; only the roofs face us
  Hero h; h.size = 3.3f; float roofY = 150 * hs; h.p = {129 + .2f, roofY + 1.5f, 85.5f}; if (t > 1650) h.p.x = mix(129.2f, 129.0f + 3, 0); h.squash = .25f * kick(t - 1632, .15f); drawHero(v, h); (void)p;
}
struct Lay { float ks, y0; };
constexpr float HX = 470, HY = 400, HF = 46, HW = 1220, TS = 104, HR = 82, HP = 86, HB = 57; // the hunk (row, pitch, baseline), pixel for pixel, on every surface
constexpr float DZ = 1.44f; // how much larger the diff is when it becomes a pull request
inline void fileToDiff(SCENE) { // f1716-1775
  Cam c = screenShake(t, t >= T::diff_plus ? T::diff_plus : T::diff_minus, t >= T::diff_minus ? 7 : 0, .25f); View& v = view(vs, c, c); v.env.bg = v.env.bgTop = CREAM; post.vignette = .10f; UI u{v}; float sz = 10 * PG, adv = 6 * PG; auto X = [&](float col) { return 960 + (col * 6 - PGX) * PG; }; auto Y = [&](float line) { return 540 + (line * 20 + 8.4f - PGZ) * PG; };
  const float r = sz / HF, bx = X(0) - 16 * r, top = Y(4) - HB * r, pit = HP * r, zEnd = DZ / r; // r: page pixels per pull-request pixel; from here on the two rows are the pull request's rows
  float up = spring(t - T::diff_minus, .075f, .17f), pr = outPow(seg(t, T::diff_minus, T::diff_minus + 14), 3), z = mix(1 + .02f * smooth(1716, 1728, t), zEnd, pr); UI w = u; w.k = z; float cx = bx + HW * r / 2, cy = top - pit + (HP + HR) * r / 2; w.O = {mix(cx, 960, pr) - cx * z, -(mix(cy, 540, pr) - cy * z), 0};
  auto& L = totalJs(); float dim = t >= T::diff_minus ? .32f : 1;
  for (int i = 0; i < int(L.size()); i++) { float dy = i < 4 ? -pit * up : 0; char nb[8]; snprintf(nb, 8, "%2d", i + 1); w.mono(X(0) - 22 * PG, Y(i) + dy, sz, nb, INK, .55f * dim, true); if (i == 4) continue; w.mono(X(0), Y(i) + dy, sz, L[i], INK, dim, true); }
  if (t >= T::diff_minus) { float in = outPow(seg(t, T::diff_minus, T::diff_minus + 5), 3); w.rect(bx, top - pit * up, HW * r * in, HR * r, RED); w.mono(X(0), Y(4) - pit * up, sz, string("- ") + MINUS, CREAM, in, true); }
  if (t >= T::diff_plus) { float in = outPow(seg(t, T::diff_plus, T::diff_plus + 5), 3); w.rect(bx, top, HW * r * in, HR * r, INK); w.mono(X(0), Y(4), sz, string("+ ") + PLUS, CREAM, 1, true); } else w.mono(X(2), Y(4), sz, PLUS, INK, 1, true);
  float hx = t < T::diff_minus ? X(21.5f) : mix(X(21.5f), X(42.9f), whip(seg(t, T::diff_minus + 2, T::diff_minus + 14), .3f, 2.4f)); float hv = t > T::diff_minus + 2 && t < T::diff_minus + 14 ? 30 : 0; hero2(w, hx, Y(4) - 11, adv, 26 * 1.55f, hv);
}

// ---- the same pull request on four surfaces. The hunk never moves.
inline void hunk(UI& u, bool dark) { u.rect(HX, HY, HW, HR, RED); u.mono(HX + 16, HY + HB, HF, string("- ") + MINUS, CREAM, 1, true); u.rect(HX, HY + HP, HW, HR, dark ? CREAM : INK); u.mono(HX + 16, HY + HP + HB, HF, string("+ ") + PLUS, dark ? INK : CREAM, 1, true); V3 k = dark ? CREAM : INK; u.rect(HX, HY + 2 * HP + 4, HW, 58, dark ? DARK2 : hex(0xDDD4C3)); u.mono(HX + 16, HY + 2 * HP + 44, 34, "src/checkout/receipt.js", k, .85f, true); u.text(1, HX + HW - 24 - UI::width(1, 40, "same fix"), HY + 2 * HP + 46, 40, "same fix", k); }
inline void checkRow(UI& u, float x, float y, bool on, V3 ink, float s = 1) { if (on) { u.rect(x, y, 52 * s, 52 * s, GREEN); u.text(1, x + 7 * s, y + 42 * s, 54 * s, "✓", INK); } else u.rect(x + 2, y + 2, 48 * s, 48 * s, ink, .5f, 0, 4 * s); u.text(1, x + 74 * s, y + 40 * s, 40 * s, "All tests passed", ink, on ? 1 : 0); }
inline void prHead(UI& u, V3 ink) { u.text(1, HX - 5, 292, TS, "Fix checkout crash", ink); u.text(1, HX, 362, 42, "Opened by Claude Code", ink, .92f); u.mono(HX + HW - 21 * .6f * 34 - 4, 361, 34, "src/checkout/total.js", ink, .85f, true); }
inline void prSurface(SCENE) { // f1776-1919
  int f0 = t < T::checks ? T::pr : t < T::terminal ? T::checks : t < T::desktop ? T::terminal : t < T::phone ? T::desktop : t < T::web ? T::phone : T::web; int kind = f0 == T::pr || f0 == T::checks ? 0 : f0 == T::terminal ? 1 : f0 == T::desktop ? 2 : f0 == T::phone ? 3 : 4;
  Cam c = screenShake(t, f0, kind ? 10 : 6, .28f); if (kind == 0) { float e = 1 - outPow(seg(t, T::pr, T::pr + 11), 2.6f); c.p.z = 1000 / mix(1, DZ, e); c.p.x += (HX + HW / 2 - 960) * e; c.p.y += (540 - HY - (HP + HR) / 2) * e; } else c.p.z = 1000 - 34 * (1 - outPow(seg(t, f0, f0 + 9), 3)); View& v = view(vs, c, c); UI u{v}; post.vignette = .08f;
  bool dk = kind == 2 || kind == 4; V3 bg = kind == 0 ? CREAM : dk ? INK : PAPER2; v.env.bg = v.env.bgTop = bg; V3 lab = dk ? CREAM : INK; float cb = int(t / 16) % 2 == 0 ? 1.f : 1.f;
  auto cur = [&](float x, float y, float h) { if (cb > 0) hero2(u, x + h * .26f, y - h * .34f, h * .56f, h * 1.1f, 0, 0, .3f * kick(t - f0, .3f)); };
  const float cy0 = HY + 272, TW = UI::width(1, TS, "Fix checkout crash"); auto chk = [&](V3 ink, bool on = true) { checkRow(u, HX, cy0, on, ink, 1.15f + .25f * (kind == 0 && on) * kick(t - T::checks, .3f)); }; auto cur0 = [&] { cur(HX + TW + 16, 292, 90); };
  if (kind == 0) { prHead(u, INK); hunk(u, false); chk(INK, t >= T::checks); cur0(); return; }
  float X0 = HX - 80, X1 = HX + HW + 80;
  if (kind == 1) { u.shadow(X0, 60, X1 - X0, 800, 60, .35f); u.rect(X0, 60, X1 - X0, 800, INK); u.rect(X0, 60, X1 - X0, 56, DARK2); u.mono(X0 + 24, 98, 28, "~/shop", CREAM, .7f, true); u.mono(HX, 192, 41, "> checkout is crashing. find out why and fix it.", CREAM, .8f, true); u.text(1, HX, 334, 64, "Two loops ran one item too far. Fixed both.", CREAM); hunk(u, true); chk(CREAM); u.mono(HX, 808, 41, "Pull request opened.", CREAM, .8f, true); cur(HX + 20.6f * 24.6f, 808, 46); }
  if (kind == 2) { const float x0 = 60; u.rect(x0, 70, X1 - x0, 790, PAPER); u.rect(x0, 70, 340, 790, PAPER2); u.rect(x0, 70, X1 - x0, 60, hex(0xCFC5B4)); for (int i = 0; i < 3; i++) u.rect(x0 + 24 + i * 34, 90, 20, 20, INK, .7f); u.text(1, x0 + 26, 206, 40, "Sessions", INK); u.rect(x0 + 16, 236, 308, 62, INK); u.text(1, x0 + 32, 278, 32, "Fix checkout crash", CREAM); u.text(1, x0 + 32, 346, 32, "Add gift cards", INK, .6f); u.text(1, x0 + 32, 410, 32, "Tidy cart tests", INK, .6f); prHead(u, INK); hunk(u, false); chk(INK); cur0(); }
  if (kind == 3) { const float px = HX - 56, pw = HW + 112, cx = px + pw / 2; u.shadow(px, 24, pw, 1200, 60, .35f, 120); u.rect(px, 24, pw, 1300, INK, 1, 130); u.rect(px + 20, 44, pw - 40, 1300, PAPER, 1, 112); u.rect(cx - 110, 70, 220, 48, INK, 1, 24); u.text(1, px + 116, 118, 44, "9:41", INK); u.rect(px + pw - 190, 88, 68, 32, INK, 1, 6, 4); u.rect(px + pw - 183, 95, 42, 18, INK); prHead(u, INK); hunk(u, false); chk(INK); u.rect(HX, 780, HW, 130, INK, 1, 20); u.text(1, HX + HW / 2 - UI::width(1, 66, "Review changes") / 2, 868, 66, "Review changes", CREAM); cur0(); }
  if (kind == 4) { const float x0 = 390, w0 = 1380; u.rect(x0, 40, w0, 830, PAPER); u.rect(x0, 40, w0, 58, hex(0xCFC5B4)); u.rect(x0 + 22, 50, 340, 48, PAPER); u.text(1, x0 + 44, 85, 30, "Fix checkout crash", INK); u.rect(x0, 98, w0, 66, PAPER2); u.rect(x0 + 100, 110, w0 - 200, 42, PAPER, 1, 21); u.mono(x0 + 126, 140, 28, "shop / pull request", INK, .8f, true); u.text(1, x0 + 28, 145, 38, "→", INK); prHead(u, INK); hunk(u, false); chk(INK); u.rect(HX + HW - 330, cy0 - 12, 330, 108, INK); u.text(1, HX + HW - 165 - UI::width(1, 64, "Merge") / 2, cy0 + 63, 64, "Merge", CREAM); cur0(); }
  static const char* nm[5] = {"", "TERMINAL", "DESKTOP", "PHONE", "WEB"}; float in = outPow(seg(t, f0, f0 + 5), 3); u.text(0, 44 - 60 * (1 - in), 1020, 140, nm[kind], lab);
}

// ------------------------------------------------------------------ section 8
inline V3 pointerAt(double t) { // a hand, not a spline: overshoot, drift, doubt, decision
  static Path p{{{1932, {2020, 1010, 0}}, {1950, {1480, 820, 0}}, {1962, {1170, 716, 0}}, {1974, {1056, 690, 0}}, {1984, {1040, 704, 0}}, {1994, {1088, 742, 0}}, {2002, {1078, 736, 0}}, {2011, {1012, 692, 0}}, {2016, {1010, 690, 0}}, {2060, {1010, 690, 0}}, {2078, {1070, 760, 0}}, {2092, {1420, 1180, 0}}}}; return p.at(t);
}
constexpr float TT = 250; // title size; the line the cursor draws is exactly as wide as the words it opens into
inline float titleW() { return UI::width(1, TT, "Claude Code"); } inline float titleX() { return 960 - (titleW() + 100) / 2; }
inline void sceneCall(SCENE) {
  Cam c = Cam::screen(); c.p.z = 1000 - 26 * seg(t, 1920, 2090); float k = kick(t - T::click, .22f) * (t >= T::click); c.p.y += 5 * k * cosf(float(t - T::click) * .8f); View& v = view(vs, c, c); v.env.bg = v.env.bgTop = CREAM; post.vignette = .08f; UI u{v}; bool m = t >= T::click;
  float in = 1 - outPow(seg(t, 1920, 1930), 3); u.text(1, 250, 330, 132, "Fix checkout crash", INK); checkRow(u, 254, 400, true, INK, 1.15f); u.text(1, 770, 446, 46 * 1.15f, "Merging is up to you.", INK);
  float bx = 250, by = 580, bw = 900, bh = 210; float hov = t >= T::hover && !m ? outPow(seg(t, T::hover, T::hover + 6), 3) : 0; float press = t >= T::click - 1 && t < T::click ? 1 : 0; press += m ? -.0f + kick(t - T::click, .35f) * .8f : 0; float d = 14 * press - 8 * hov * (1 - press); float grow = inPow(seg(t, T::swallow, T::S_title - 2), 2.3f);
  u.rect(bx + 0, by + 16, bw, bh, hex(0xB9AF9F), 1 - grow); if (m && t < T::click + 14) { float r = outPow(seg(t, T::click, T::click + 22), 3); u.rect(bx - 90 * r, by - 90 * r, bw + 180 * r, bh + 180 * r, INK, 1 - .5f * r, 0, 9 * (1 - r)); }
  float gx0 = mix(bx, -40, grow), gy0 = mix(by + d, -40, grow), gx1 = mix(bx + bw, 1960, grow), gy1 = mix(by + bh + d, 1120, grow); u.rect(gx0, gy0, gx1 - gx0, gy1 - gy0, INK);
  string s = m ? "Merged" : "Merge"; float ts = 140; u.text(1, bx + 60, by + d + 154, ts, s, CREAM, t < T::swallow + 10 ? 1 : 0); if (m && t < T::swallow + 10) u.text(1, bx + 60 + UI::width(1, ts, "Merged") + 30, by + d + 154, ts, "✓", CREAM);
  // the cursor waits at the end of its own sentence
  float ex = 250 + UI::width(1, 132, "Fix checkout crash") + 20; float cw = 62, ch = 122; bool on = t > T::swallow - 24 || int((t - 1920) / 24) % 2 == 0 || m; float hop = m ? 34 * kick(t - T::click - 3, .1f) * fabsf(sinf(float(t - T::click - 3) * .19f)) * (t > T::click + 3) : 0; float go = whip(seg(t, T::S_title - 8, T::S_title), .5f, 2.2f); float x = mix(ex + cw / 2, titleX() + 8, go), y = mix(286, 540, go) - hop - 40 * sinf(PI * go); float vx = t > T::S_title - 8 && t < T::S_title ? 34 * sinf(PI * go) : 0; if (on) hero2(u, x, y, mix(cw, 44, go), mix(ch, 96, go), vx, 0, .22f * kick(t - T::click, .3f) * m);
  if (t >= T::pointer_in && t < T::swallow + 2) { V3 p = pointerAt(t); float s = 150 * (1 - .10f * (press > .5f)); const Glyph& G = F().title.g[A().glyphOf[0x27A4]]; auto ptr = [&](V3 col, float e) { Prim& q = u.base(FSANS, p.x + G.left * s - .02f * s, p.y - G.top * s + .8f * s, G.wem * s, G.hem * s, col, 1); q.tex = A().glyphOf[0x27A4]; q.atlas = 1; q.p[0] = s; q.p[1] = e; }; ptr(CREAM, 8); ptr(INK, 0); } (void)in;
}
// ------------------------------------------------------------------ section 9
inline void sceneTitle(SCENE) {
  Cam c = Cam::screen(); if (t < T::alone) c.p.z = 1000 - 22 * seg(t, T::open, T::alone); View& v = view(vs, c, c); UI u{v}; post.vignette = 0; if (t >= T::black) { post.grain = 0; return; }
  const char* ttl = "Claude Code"; float S = TT, W = titleW(), x0 = titleX(), base = 548, mid = 470; float cw = 92, chh = 190; float hx = x0 + W + 22 + cw / 2, hy = base - 88;
  if (t >= T::alone) { bool on = t < T::blink2_off || t >= T::blink2_on; float g = 1 + .03f * sinf(float(t - T::alone) * .13f); if (on) u.rect(hx - cw / 2, hy - chh * g / 2, cw, chh * g, CLAY); return; }
  float lp = whip(seg(t, T::line, T::open), .42f, 2.6f), oq = max(0.f, float(t - T::open)), op = 1 - expf(-.30f * oq) * cosf(.17f * oq); // it snaps open on the beat and settles
   float close = inPow(seg(t, T::alone - 10, T::alone), 2.4f); op *= 1 - close; float half = 168 * op; float lx0 = x0 + 8, lx1 = mix(lx0, x0 + W, lp); 
  if (t >= T::open) { vs.emplace_back(); View& a = vs.back(); a.cam = a.cam2 = c; a.y0 = max(0.f, (mid - half) / 1080); a.y1 = min(1.f, (mid + half) / 1080); if (a.y1 > a.y0) { UI q{a}; q.text(1, x0, base, S, ttl, CREAM); } }
  View& o = vs[0]; UI w{o}; float th = 7; float shr = outPow(seg(t, T::title_full + 14, T::say - 6), 3); float hw = t < T::open ? 0 : shr; (void)hw;
  auto lineAt = [&](UI& q, float y) { float a = mix(lx0, hx, shr), b = mix(lx1, hx, shr); if (b - a > 1) q.rect(a, y - th / 2, b - a, th, CLAY); };
  if (t < T::open) { lineAt(w, mid + 0); } else { lineAt(w, mid - half - th); lineAt(w, mid + half + th); }
  float ax = t < T::open ? lx1 : mix(x0 + W, hx, whip(seg(t, T::open, T::open + 20), .3f, 2.4f)); float ay = t < T::line ? 540 : t < T::open ? mix(540, mid, outPow(seg(t, T::line, T::line + 8), 2)) : mix(mid, hy, whip(seg(t, T::open, T::open + 20), .3f, 2.4f)); float g = smooth(T::open, T::open + 20, t); float vx = t < T::open ? 60 * sinf(PI * clamp(lp)) : 26 * sinf(PI * seg(t, T::open, T::open + 20));
  vs.emplace_back(); View& hv = vs.back(); hv.cam = hv.cam2 = c; if (t < T::open) { hv.y0 = 0; hv.y1 = 1; UI q{hv}; lineAt(q, mid); hero2(q, ax, ay, 44, 96, vx); } else { hv.x0 = clamp((ax - 260) / 1920); hv.x1 = clamp((ax + 260) / 1920); hv.y0 = max(0.f, (mid - half - 14) / 1080); hv.y1 = min(1.f, (mid + half + 14) / 1080); UI q{hv}; q.text(1, x0, base, S, ttl, CREAM); lineAt(q, mid - half - th); lineAt(q, mid + half + th); hero2(q, ax, ay, mix(44, cw, g), mix(96, chh, g), vx, 0, .16f * kick(t - T::say, .25f) * (t >= T::say) + .16f * kick(t - T::ship, .25f) * (t >= T::ship)); }
  if (t < T::alone - 6) { if (t >= T::say) u.text(1, x0 + 8, 790, 92, "Say it.", CREAM); if (t >= T::ship) u.text(1, x0 + 8 + UI::width(1, 92, "Say it. "), 790, 92, "Ship it.", CREAM); if (t >= T::title_full) u.text(2, x0 + 10, 990, 36, "Unofficial concept trailer", CREAM, .82f, .01f); }
}
