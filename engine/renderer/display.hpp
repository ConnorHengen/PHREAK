namespace video {
unique_ptr<gpu::Device> device;
SDL_Renderer *renderer;
string config;
bool sync = true;
constexpr int widths[] = {960, 1280, 1600, 1920, 2560};
int mode = 1;
string resolution() {
  return to_string(widths[mode]) + " X " + to_string(widths[mode] * 9 / 16);
}
const char *backend() { return device ? device->name() : "REFERENCE"; }
void resize(SDL_Window *w) {
  if (SDL_GetWindowFlags(w) & SDL_WINDOW_FULLSCREEN)
    SDL_SetWindowFullscreen(w, 0);
  SDL_SetWindowSize(w, widths[mode], widths[mode] * 9 / 16);
  SDL_SetWindowPosition(w, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
}
void init(SDL_Renderer *r, SDL_Window *w, string path) {
  renderer = r;
  config = std::move(path);
  ifstream file(config);
  int index;
  bool shade, dither, v, stats;
  if (file >> index >> shade >> dither >> v >> stats && index >= 0 &&
      index < 5) {
    mode = index;
    gpu::shadows = shade;
    gpu::dither = dither;
    gpu::diagnostics = stats;
    if (!SDL_RenderSetVSync(renderer, v))
      sync = v;
    resize(w);
  }
  if (!SDL_getenv("PHREAK_REFERENCE")) {
    gpu::materials();
    device = gpu::create(r, gpu::tiles.data());
    vector<U>().swap(gpu::tiles);
  }
  SDL_Log("Renderer: %s", backend());
}
void change(SDL_Window *w, int selection) {
  switch (selection) {
  case 0:
    mode = (mode + 1) % 5;
    resize(w);
    break;
  case 1:
    gpu::shadows = !gpu::shadows;
    break;
  case 2:
    gpu::dither = !gpu::dither;
    break;
  case 3:
    if (!SDL_RenderSetVSync(renderer, !sync))
      sync = !sync;
    break;
  case 4:
    gpu::diagnostics = !gpu::diagnostics;
    if (!gpu::diagnostics)
      SDL_SetWindowTitle(w, "FUTURE EVEREST");
    break;
  }
  ofstream(config) << mode << ' ' << gpu::shadows << ' ' << gpu::dither << ' '
                   << sync << ' ' << gpu::diagnostics;
}
void present(SDL_Window *w, SDL_Texture *tex, float dt, Uint64 begin) {
  gpu::finish(playing);
  gpu::capture = false;
  static double elapsed = 0, renderMS = 0;
  static int frames = 0;
  elapsed += dt;
  frames++;
  renderMS += 1000. * (SDL_GetPerformanceCounter() - begin) /
              SDL_GetPerformanceFrequency();
  if (elapsed >= .5) {
    if (gpu::diagnostics) {
      char title[256];
      SDL_snprintf(
          title, sizeof title,
          "FUTURE EVEREST | %s | %.1f FPS | CPU draw %.2f ms | %u triangles / "
          "%u culled | GPU %u / skin %u",
          backend(), frames / elapsed, renderMS / frames, gpu::frame.count,
          gpu::frame.culled, unsigned(gpu::frame.vertices.size() / 3),
          gpu::frame.skinned);
      SDL_SetWindowTitle(w, title);
    }
    elapsed = renderMS = frames = 0;
  }
  SDL_UpdateTexture(tex, nullptr, pixels, W * 4);
  SDL_RenderClear(renderer);
  SDL_RenderCopy(renderer, tex, nullptr, nullptr);
  if (device && !gpu::frame.vertices.empty()) {
    SDL_RenderFlush(renderer);
    int x = 0, y = 0;
    SDL_GetRendererOutputSize(renderer, &x, &y);
    float scale = min(x / float(W), y / float(H));
    if (scale > 0) {
      gpu::frame.constants.viewport = {floor((x - W * scale) / 2),
                                       floor((y - H * scale) / 2), 1 / scale,
                                       1 / scale};
      if (!device->draw(renderer, gpu::frame)) {
        SDL_Log("GPU pass unavailable, switching to reference renderer");
        device.reset();
      }
    }
  }
  SDL_RenderPresent(renderer);
  // Opt-in, end-to-end gameplay cadence including simulation and present.
  static const bool profile = SDL_getenv("EVEREST_PROFILE30") != nullptr;
  if (profile) {
    static Uint64 last = 0;
    static int area = -1;
    static vector<double> samples;
    auto now = SDL_GetPerformanceCounter();
    int next = g.cave.active ? 10 : g.level;
    if(divide::active())next=20+g.localTeam;
    if (!playing || area != next) {
      samples.clear();
      area = next;
      last = 0;
    }
    if (playing && last) {
      samples.push_back(1000. * (now - last) / SDL_GetPerformanceFrequency());
      if (samples.size() == 300) {
        sort(samples.begin(), samples.end());
        SDL_Log("%s area %d frame ms p50 %.2f p95 %.2f p99 %.2f worst %.2f "
                "over 33.33ms %d/300",
                backend(), area, samples[149], samples[284], samples[296],
                samples.back(),
                int(samples.end() -
                    upper_bound(samples.begin(), samples.end(), 1000. / 30)));
        samples.clear();
      }
    }
    last = playing ? now : 0;
  }
}
} // namespace video
