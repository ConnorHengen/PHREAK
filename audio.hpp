struct Score {
  vector<short> tracks[11];
  size_t head[3]{}, frostHead = 0;
  int frostClip = 9;
  float titleMix = 1, titleTarget = 1;
  unsigned hold = 0;
  struct Step {
    int track = 6, start = 0;
    float phase = 17640, gain = 0, speed = 1;
  } steps[3];
  unsigned foot = 0;
  size_t water = 0, splash = 0, smash = 0;
  float wet = 0, waterTarget = 0;
  size_t fx = 0;
  float blend = 0, target = 0;
  bool load() {
    int i = 0;
    for (auto path :
         {"assets/trail.wav", "assets/danger.wav", "assets/seal.wav",
          "assets/natatorium.wav", "assets/splash.wav", "assets/shatter.wav",
          "assets/soles.wav", "assets/snowstep.wav", "assets/title.wav",
          "assets/crack.wav", "assets/thaw.wav"}) {
      SDL_AudioSpec spec{};
      Uint8 *data = nullptr;
      Uint32 bytes = 0;
      if (!SDL_LoadWAV(path, &spec, &data, &bytes))
        return false;
      bool valid = spec.freq == 44100 && spec.channels == 1 &&
                   spec.format == AUDIO_S16SYS && bytes > 44100;
      if (valid)
        tracks[i++].assign((short *)data, (short *)data + bytes / 2);
      SDL_FreeWAV(data);
      if (!valid)
        return false;
    }
    if (tracks[6].size() != 88200 || tracks[7].size() != 88200)
      return false;
    splash = tracks[4].size();
    smash = tracks[5].size();
    fx = tracks[2].size();
    frostHead = tracks[9].size();
    return tracks[0].size() > 88200 && tracks[1].size() > 88200 &&
           tracks[8].size() > 88200;
  }
  float sample() {
    if (tracks[0].empty())
      return 0;
    if (target > .9f)
      hold = 44100 * 4;
    else if (hold)
      --hold;
    float goal = hold && titleTarget == 0 ? 1.f : target;
    blend += clamp(goal - blend, -.0000036f, .00001f);
    titleMix += clamp(titleTarget - titleMix, -.000008f, .000008f);
    auto loop = [&](int i) {
      auto &t = tracks[i];
      auto &cursor = head[i == 8 ? 2 : i];
      constexpr size_t overlap = 44100;
      size_t end = t.size() - overlap;
      float a = t[cursor];
      if (cursor >= end)
        a += (t[cursor - end] - a) * float(cursor - end) / overlap;
      if (++cursor == t.size())
        cursor = overlap;
      return a;
    };
    float field = loop(0) * (1 - blend) + loop(1) * blend;
    float v = .082f * (field * (1 - titleMix) + loop(8) * titleMix);
    if (frostHead < tracks[frostClip].size())
      v += .18f * tracks[frostClip][frostHead++];
    constexpr size_t fade = 11025;
    if (fx < tracks[2].size())
      v += .15f * tracks[2][fx++];
    wet += clamp(waterTarget - wet, -.000018f, .000018f);
    const auto &pool = tracks[3];
    size_t end = pool.size() - fade;
    float w = pool[water];
    if (water >= end)
      w += (pool[water - end] - w) * float(water - end) / fade;
    if (++water == pool.size())
      water = fade;
    v += w * wet * .115f;
    if (splash < tracks[4].size())
      v += tracks[4][splash++] * .18f;
    if (smash < tracks[5].size())
      v += tracks[5][smash++] * .16f;
    for (auto &s : steps)
      if (s.phase < 17640) {
        v += tracks[s.track][s.start + int(s.phase)] * s.gain;
        s.phase += s.speed;
      }
    return v;
  }
} score;
// Fixed voice pool. SDL serializes control changes against the audio callback.
SDL_AudioDeviceID device;
int volume = 6, sensitivity = 5;
struct Voice {
  int age, total;
  float hz, noise, pan, strength = 1;
  int delay = 0;
};
struct Mixer {
  Voice voices[16]{};
  int next = 0;
  unsigned rng = 47;
  float pulse = 0, hiss = 0, wind = 0, motor = 0, fan = 0, gain = 0, pan = 0,
        low = 0;
  double phase = 0;
  float randomSample() {
    rng = 1664525 * rng + 1013904223;
    return float(rng >> 8) / 8388608.f - 1;
  }
  void mix(short *out, int frames) {
    for (int i = 0; i < frames; i++) {
      phase += 6.28318530718 / 44100;
      if (phase > 6.28318530718)
        phase -= 6.28318530718;
      float n = randomSample();
      low += .017f * (n - low);
      float air =
          score.sample() + hiss * n * 270 + (low * 2600 + n * 110) * wind;
      float hum = sin(phase * 50) * motor * 185 +
                  fan * (sin(phase * 97) * 100 + low * 400);
      float beat = fmod(phase, 3.14159265);
      hum += pulse * 740 * sin(beat * 39) *
             (exp(-beat * 9) + exp(-abs(beat - .93) * 11));
      float l = air + hum * (1 - pan), r = air + hum * (1 + pan);
      for (auto &v : voices)
        if (v.age < v.total) {
          if (v.delay > 0) {
            --v.delay;
            continue;
          }
          float t = float(v.age) / v.total;
          float a =
              1600 * v.strength * (1 - t) * (1 - t) *
              ((1 - v.noise) * sin(v.hz * v.age * .00014248f * (1 - .32f * t)) +
               v.noise * randomSample());
          l += a * (1 - v.pan);
          r += a * (1 + v.pan);
          v.age++;
        }
      *out++ = short(clamp(l * gain, -32000.f, 32000.f));
      *out++ = short(clamp(r * gain, -32000.f, 32000.f));
    }
  }
} mixer;
void audioCallback(void *, Uint8 *data, int bytes) {
  mixer.mix(reinterpret_cast<short *>(data), bytes / 4);
}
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
