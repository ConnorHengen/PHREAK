#include "movie.h"
namespace cinema {
int pending;
void play(SDL_Renderer *renderer, SDL_Texture *tex) {
  string stem = pending == 1 ? "assets/movies/opening" : "assets/movies/ending";
  pending = 0;
  unique_ptr<Movie, decltype(&movieClose)> movie(
      movieOpen((stem + ".mp4").c_str()), movieClose);
  double duration = 0;
  auto frame = movieNext(movie.get(), &duration);
  if (!frame) {
    SDL_Log("Cannot decode %s.mp4", stem.c_str());
    return;
  }
  SDL_AudioSpec spec{};
  Uint8 *audio = nullptr;
  Uint32 bytes = 0;
  if (device && SDL_LoadWAV((stem + ".wav").c_str(), &spec, &audio, &bytes) &&
      spec.freq == 44100 && spec.format == AUDIO_S16SYS && spec.channels == 2) {
    SDL_LockAudioDevice(device);
    filmAudio = audio;
    filmRemaining = bytes;
    filmVolume = volume;
    SDL_UnlockAudioDevice(device);
  }
  bool skip = false;
  Uint64 start = SDL_GetTicks64();
  double due = 0;
  while (frame && running && !skip) {
    SDL_UpdateTexture(tex, nullptr, frame, W * 4);
    SDL_RenderClear(renderer);
    SDL_RenderCopy(renderer, tex, nullptr, nullptr);
    SDL_RenderPresent(renderer);
    due += clamp(duration, .001, 1.) * 1000;
    do {
      SDL_Event ev;
      while (SDL_PollEvent(&ev)) {
        if (ev.type == SDL_QUIT)
          running = false;
        if (ev.type == SDL_CONTROLLERDEVICEADDED ||
            ev.type == SDL_CONTROLLERDEVICEREMOVED)
          pad.connect();
        if ((ev.type == SDL_KEYDOWN && !ev.key.repeat &&
             (ev.key.keysym.sym == SDLK_ESCAPE ||
              ev.key.keysym.sym == SDLK_RETURN ||
              ev.key.keysym.sym == SDLK_SPACE)) ||
            (ev.type == SDL_CONTROLLERBUTTONDOWN &&
             (ev.cbutton.button == SDL_CONTROLLER_BUTTON_START ||
              ev.cbutton.button == SDL_CONTROLLER_BUTTON_A)))
          skip = true;
      }
      SDL_Delay(1);
    } while (!skip && running && SDL_GetTicks64() - start < due);
    frame = movieNext(movie.get(), &duration);
  }
  if (device) {
    SDL_LockAudioDevice(device);
    filmAudio = nullptr;
    filmRemaining = 0;
    SDL_UnlockAudioDevice(device);
  }
  if (audio)
    SDL_FreeWAV(audio);
}
} // namespace cinema
