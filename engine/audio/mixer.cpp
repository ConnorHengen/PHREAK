#include "mixer.hpp"
namespace phreak_audio {
Score score;
Mixer mixer;
SDL_AudioDeviceID device;
int volume = 6, sensitivity = 5;
void audioCallback(void *, Uint8 *data, int bytes) {
  if (filmAudio) {
    Uint32 n = std::min(filmRemaining, Uint32(bytes));
    SDL_memset(data, 0, bytes);
    SDL_MixAudioFormat(data, filmAudio, AUDIO_S16SYS, n,
                       filmVolume * SDL_MIX_MAXVOLUME / 10);
    filmAudio += n;
    filmRemaining -= n;
    return;
  }
  mixer.mix(reinterpret_cast<short *>(data), bytes / 4);
}
} // namespace phreak_audio
