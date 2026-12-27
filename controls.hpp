#pragma once
#include <SDL.h>
#include <algorithm>
#include <cmath>
struct Pad {
  SDL_GameController *handle = nullptr;
  bool active = false, trigger = false;
  int sensitivity = 5;
  struct Stick {
    float x, y;
  };
  static Stick curve(float x, float y, bool aim) {
    float length = std::hypot(x, y);
    if (length <= .18f)
      return {};
    float a = (std::min(length, 1.f) - .18f) / .82f;
    float gain = a * (aim ? .22f + .78f * a : 1.f) / length;
    return {x * gain, y * gain};
  }
  void connect() {
    for (int i = 0; !handle && i < SDL_NumJoysticks(); i++)
      if (SDL_IsGameController(i))
        handle = SDL_GameControllerOpen(i);
  }
  void close() {
    if (handle)
      SDL_GameControllerClose(handle);
    handle = nullptr;
    trigger = active = false;
  }
  bool owns(SDL_JoystickID id) const {
    return handle &&
           SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(handle)) == id;
  }
  float axis(SDL_GameControllerAxis a) const {
    return handle ? SDL_GameControllerGetAxis(handle, a) / 32768.f : 0;
  }
  bool held(SDL_GameControllerButton b) const {
    return handle && SDL_GameControllerGetButton(handle, b);
  }
  Stick move() const {
    return curve(axis(SDL_CONTROLLER_AXIS_LEFTX),
                 axis(SDL_CONTROLLER_AXIS_LEFTY), false);
  }
  Stick look() const {
    return curve(axis(SDL_CONTROLLER_AXIS_RIGHTX),
                 axis(SDL_CONTROLLER_AXIS_RIGHTY), true);
  }
  bool shot() {
    float a = axis(SDL_CONTROLLER_AXIS_TRIGGERRIGHT);
    bool edge = a > .42f && !trigger;
    if (edge)
      trigger = true;
    if (a < .2f)
      trigger = false;
    return edge;
  }
  SDL_Keycode key(int b, bool game) {
    switch (b) {
    case SDL_CONTROLLER_BUTTON_A:
      return game ? SDLK_SPACE : SDLK_RETURN;
    case SDL_CONTROLLER_BUTTON_LEFTSHOULDER:
      return game ? SDLK_LEFT : SDLK_UNKNOWN;
    case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER:
      return game ? SDLK_RIGHT : SDLK_UNKNOWN;
    case SDL_CONTROLLER_BUTTON_RIGHTSTICK:
      return game ? SDLK_f : SDLK_UNKNOWN;
    case SDL_CONTROLLER_BUTTON_DPAD_UP:
      return SDLK_UP;
    case SDL_CONTROLLER_BUTTON_DPAD_DOWN:
      return SDLK_DOWN;
    case SDL_CONTROLLER_BUTTON_START:
      return SDLK_ESCAPE;
    case SDL_CONTROLLER_BUTTON_Y:
      return game ? SDLK_e : SDLK_UNKNOWN;
    case SDL_CONTROLLER_BUTTON_X:
      return game ? SDLK_r : SDLK_UNKNOWN;
    case SDL_CONTROLLER_BUTTON_B:
      return game ? SDLK_c : SDLK_ESCAPE;
    default:
      return SDLK_UNKNOWN;
    }
  }
} pad;
