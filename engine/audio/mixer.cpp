#include "mixer.hpp"
namespace phreak_audio {
Score score;
Mixer mixer;
SDL_AudioDeviceID device;
int volume = 6, sensitivity = 5;
void audioCallback(void *, Uint8 *data, int bytes) {
  mixer.mix(reinterpret_cast<short *>(data), bytes / 4);
}
} // namespace phreak_audio
