// film --from A --to B --height H --spp N  -> raw rgb24 frames on stdout
#include <array>
#include "scenes.hpp"
int main(int argc, char** argv) {
  int a = 0, b = 1, H = 1080, spp = 0; string assets = "build/assets.bin"; double mb = 1;
  for (int i = 1; i + 1 < argc; i += 2) { string s = argv[i]; if (s == "--from") a = atoi(argv[i + 1]); else if (s == "--to") b = atoi(argv[i + 1]); else if (s == "--height") H = atoi(argv[i + 1]); else if (s == "--spp") spp = atoi(argv[i + 1]); else if (s == "--assets") assets = argv[i + 1]; else if (s == "--blur") mb = atof(argv[i + 1]); }
  int W = (H * 16 / 9 + 1) / 2 * 2; A().load(assets.c_str()); F().init(); Renderer R(W, H); C().init(R); R.baseStrs = R.strs.size(); vector<u8> out(size_t(W) * H * 3);
  // gamma table: linear -> sRGB
  static float lut[4097]; for (int i = 0; i <= 4096; i++) { float x = i / 4096.f; x = x * x; lut[i] = (x <= .0031308f ? 12.92f * x : 1.055f * powf(x, 1 / 2.4f) - .055f) * 255; }
  for (int f = a; f < b; f++) {
    ShotSpec sp = shotSpec(f); int n = spp ? max(1, min(spp, sp.spp)) : sp.spp; if (spp && sp.shutter > .3f) n = max(n, min(sp.spp, spp * 2)); std::fill(R.acc.begin(), R.acc.end(), 0.f); R.sh.on = false; Post post;
    for (int k = 0; k < n; k++) {
      R.k = k; R.n = n; auto hal = [](int i, int b) { float f = 1, r = 0; for (i++; i; i /= b) f /= b, r += f * (i % b); return r; };
      float u = hal(k, 2) + .5f / n, w = hal(k, 3); auto tent = [](float x) { x = x - floorf(x); return x < .5f ? sqrtf(2 * x) - 1 : 1 - sqrtf(2 - 2 * x); }; R.jx = tent(u) * .75f; R.jy = tent(w) * .75f; R.ldj = hal(k, 5);
      double sh = sp.shutter * mb; R.t = f + sh * (k + .5) / n; R.dt = sh / n; R.strs.resize(R.baseStrs); vector<View> views; views.reserve(24); post = Post(); for (size_t i = 0; i < R.col.size(); i += 3) R.col[i] = BLACK.x, R.col[i + 1] = BLACK.y, R.col[i + 2] = BLACK.z; scene(f, R.t, R.dt, views, R, post); for (auto& v : views) R.draw(v); R.accumulate();
    }
    float inv = 1.f / n; for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
      size_t i = (size_t(y) * W + x) * 3; float vx = (x + .5f) / W - .5f, vy = (y + .5f) / H - .5f, vg = 1 - post.vignette * smooth(.30f, .95f, sqrtf(vx * vx * 1.25f + vy * vy)); float gr = (hash1(u32(i), f, 1) + hash1(u32(i), f, 2) - 1);
      for (int c = 0; c < 3; c++) { float v = R.acc[i + c] * inv * vg; v = mix(v, (&post.flash.x)[c], post.flashA); float s = lut[int(sqrtf(clamp(v)) * 4096)]; s += gr * post.grain * (.6f + .8f * (1 - fabsf(s / 127.5f - 1))) + (hash1(u32(i) + c, f, 3) - .5f); out[i + c] = u8(clamp(s + .5f, 0, 255)); }
    }
    if (fwrite(out.data(), 1, out.size(), stdout) != out.size()) return 1;
  }
}
