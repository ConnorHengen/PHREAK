#include "engine/audio/mixer.hpp"
using namespace phreak_audio;
void footfall(bool snow, bool running) {
  if (!device)
    return;
  SDL_LockAudioDevice(device);
  unsigned i = score.foot++;
  score.steps[i % 3] = {snow ? 7 : 6, int((i * 3) % 5) * 17640, 0,
                        crouch    ? .019f
                        : running ? .057f
                                  : .038f,
                        (running ? 1.08f : .97f) + .018f * (i % 4)};
  SDL_UnlockAudioDevice(device);
}
void sound(float hz, float duration, float noise = 0, float pan = 0,
           float strength = 1, float delay = 0) {
  if (!device)
    return;
  SDL_LockAudioDevice(device);
  mixer.voices[mixer.next++ % 16] = {
      0, int(44100 * duration), hz, noise, pan, strength, int(delay * 44100)};
  SDL_UnlockAudioDevice(device);
}
void soundAt(V point, float hz, float duration, float noise,
             float strength = 1) {
  V d = point - g.p - Y * 1.4f;
  sound(hz, duration, noise, .84f * d.unit().dot(X.yaw(g.angle)),
        strength / (1 + .075f * d.dot(d)));
}
void thermalCue(float old, float now) {
  if (!device)
    return;
  bool crack = int(now * 8) > int(old * 8);
  bool melt = old >= .6f && int(now * 4) < int(old * 4);
  if (!crack && !melt)
    return;
  SDL_LockAudioDevice(device);
  score.frostClip = crack ? 9 : 10;
  score.frostHead = 0;
  SDL_UnlockAudioDevice(device);
}
float intensityTarget() {
  if (g.cave.active)
    return g.cave.cleared                         ? 0.f
           : g.cave.phase == hollow::shelf(g.p.z) ? 1.f
                                                  : .28f;
  if (aboard() || inRoom(g.p))
    return 0;
  if (g.alarm > 0 || hurt > .1f || g.fear > .3f)
    return 1;
  float risk = tension() ? .45f : 0.f;
  for (int i = 0; i < organismCount(); i++) {
    auto &s = g.brood.members[i];
    if (s.hp <= 0)
      continue;
    float d = (s.p - g.p).len();
    if (s.age > 0 && d < 10)
      return 1;
    if (d < 8)
      risk = max(risk, .68f);
  }
  return max(risk, g.cold > .8f ? .57f : 0.f);
}
void ambience() {
  if (!device)
    return;
  SDL_LockAudioDevice(device);
  score.waterTarget =
      g.level == 5
          ? (bath(g.p) || shallows(g.p) || g.ride
                 ? 1.f
                 : clamp(1 - (g.p - V{18, 14, 103}).len() / 19, 0.f, .7f) +
                       .35f * clamp(1 - abs(g.p.z - 83) / 10, 0.f, 1.f))
          : 0;
  mixer.hiss = 0;
  score.titleTarget = session ? 0.f : 1.f;
  if (playing)
    score.target = intensityTarget();
  else if (!session) {
    score.target = 0;
    score.hold = 0;
  }
  for (int i = 0; i < 5; i++)
    if (g.leaks[i] > 0)
      mixer.hiss +=
          min(g.leaks[i], 1.f) * max(0.f, 1.f - (plume(i) - g.p).len() / 14);
  mixer.gain = volume * (playing ? 1.f : .45f);
  mixer.wind = (outside(g.p) || draft(g.p)) ? 1 + .23f * min(3, g.level) : .08f;
  mixer.pulse = playing ? max(g.cold, max(0.f, 1 - g.hp / 55.f)) : 0;
  mixer.motor =
      g.stage == 2 ? 2.f : clamp(1.f - abs(g.p.z - 12) / 15, 0.f, 1.f);
  mixer.fan = g.stage ? clamp(1.f - abs(g.p.z - 32) / 12, 0.f, 1.f) : 0;
  mixer.pan = .6f * (V{4, 0, 12} - g.p).unit().dot(X.yaw(g.angle));
  SDL_UnlockAudioDevice(device);
}
void sealSound() {
  if (!device)
    return;
  SDL_LockAudioDevice(device);
  score.fx = 0;
  SDL_UnlockAudioDevice(device);
}

void waterSound(int effect) {
  if (!device)
    return;
  SDL_LockAudioDevice(device);
  if (effect == 4)
    score.splash = 0;
  else
    score.smash = 0;
  SDL_UnlockAudioDevice(device);
}
