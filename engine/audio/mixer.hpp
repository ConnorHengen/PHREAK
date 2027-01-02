#pragma once
#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <vector>
namespace phreak_audio {
using namespace std;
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
};
extern Score score;
// Fixed voice pool. SDL serializes control changes against the audio callback.
extern SDL_AudioDeviceID device;
extern int volume, sensitivity;
struct Voice {
  int age, total;
  float hz, noise, pan, strength = 1;
  int delay = 0;
  bool speech = false;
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
          if(v.speech){
            // Short, pitched wah syllables with a sweeping vowel resonance.
            float mouth=sin(3.141593f*t);
            float phase=v.age*.00014248f*v.hz*(1-.085f*t);
            a=1650*v.strength*mouth*(sin(phase)+.47f*sin(2*phase)+
               .42f*sin(3*phase-4*mouth)+.24f*mouth*sin(5*phase));
          }
          l += a * (1 - v.pan);
          r += a * (1 + v.pan);
          v.age++;
        }
      *out++ = short(clamp(l * gain, -32000.f, 32000.f));
      *out++ = short(clamp(r * gain, -32000.f, 32000.f));
    }
  }
};
extern Mixer mixer;
inline Uint8 *filmAudio=nullptr;
inline Uint32 filmRemaining=0;
inline int filmVolume=0;
void audioCallback(void *, Uint8 *, int);
} // namespace phreak_audio
