// Which scene owns which frame, and how many sub-frames each one gets.
#pragma once
#include "s_close.hpp"
inline ShotSpec shotSpec(int f) {
  if (f < T::err_first) return {12, 0}; if (f < T::err_floor) return {16, .5f}; if (f < T::err_close) return {24, .6f}; if (f < T::red_full) return {32, .6f}; if (f < T::prompt) return {1, 0};
  if (f < T::key_cut) return {16, .3f}; if (f < T::launch) return {24, .6f}; if (f < 498) return {72, .5f}; if (f < T::S_split) return {48, .5f}; if (f < T::L_cuts[1]) return {32, .5f}; if (f < T::L_cuts[10]) return {24, .6f}; if (f < T::S_found) return {44, .6f};
  if (f < T::S_fix) return {16, .4f}; if (f < T::strike_break) return {16, 0}; if (f < T::strike_break + 14) return {40, .45f}; if (f < T::shock) return {f < 1282 ? 20 : 48, .5f}; if (f < T::rebuild_cut) return {44, .6f}; if (f < 1380) return {24, .35f}; if (f < 1392) return {40, .5f}; if (f < T::L_sweep[2]) return {20, .5f}; if (f < 1632) return {20, .55f}; if (f < T::file) return {24, .6f}; if (f < T::S_call) return {20, .5f}; if (f < T::S_title) return {24, .5f}; if (f < T::black) return {16, .5f}; return {1, 0};
}
inline void scene(int f, SCENE) {
  if (f < T::S_sentence) sceneBreak(t, dt, vs, R, post); else if (f < T::S_dive) sceneSentence(t, dt, vs, R, post); else if (f < T::S_split) sceneDive(t, dt, vs, R, post); else if (f < T::S_found) sceneSplit(t, dt, vs, R, post); else if (f < T::S_fix) sceneFound(t, dt, vs, R, post); else if (f < T::S_surface) sceneFix(t, dt, vs, R, post);
  else if (f < T::file) pullback(t, dt, vs, R, post); else if (f < T::terminal) fileToDiff(t, dt, vs, R, post); else if (f < T::S_call) prSurface(t, dt, vs, R, post); else if (f < T::S_title) sceneCall(t, dt, vs, R, post); else sceneTitle(t, dt, vs, R, post);
}
