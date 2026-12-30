# Building and surfacing Future Everest

## Level geometry

The campaign still uses the survey in `polar.hpp` and `sectors.inc` for the route, objectives and save IDs. Each pair of stations defines the edges of a floor. The renderer sweeps the eleven-point section in `game/envelope.hpp` along these edges. The section carries the plinth, recessed wall, fascia, sloping soffit, outer wall and roof return. Outdoor portals use the same opening coordinates as collision. Lobby, pool and gallery openings are handled in their respective area modules.

`game/fabrication.hpp` builds closed decks, sloping ramps and bevelled equipment cases. The ramp surface varies linearly along the span. Use the same endpoints for the render mesh and the walking surface. The narrow bands on ramps and escalators are visual only. The cinema seating tiers are raised banks beside level aisles.

The game still generates these meshes in C++ at runtime. The campaign is not a set of imported building GLBs. Custom annexes, furniture and character assets retain parts of their earlier geometry. Collision uses the gameplay footprint, so decorative bevels and exterior trim do not require extra collision bodies.

## Runtime dependencies

* [Jolt Physics v5.3.0](https://github.com/jrouwe/JoltPhysics/tree/v5.3.0) continues to provide rigid bodies in `dynamics.cpp`.
* [Recast Navigation v1.6.0](https://github.com/recastnavigation/recastnavigation/tree/v1.6.0/Recast) builds a local compact heightfield for alerted ground units. A breadth-first search follows connected cells using the current collision and door state. This covers a 12.5 m square around a unit. It does not plan multi-storey journeys or replace air and water movement.
* [Effekseer 1808](https://github.com/effekseer/Effekseer/tree/1808/Dev/Cpp/Effekseer/Effekseer) supplies SIMD Perlin noise for a cached density volume. The High Street pipe rupture uses a depth-clipped, twelve-sample ray march. There is no Effekseer editor file loader.
* [Terrain3D v1.1.0-stable](https://github.com/TokisanGames/Terrain3D/blob/v1.1.0-stable/src/terrain_3d_mesher.cpp) supplies the alternating-diagonal grid algorithm ported in `vendor/Terrain3D/grid.hpp`. Terrain3D itself requires Godot. The native renderer samples a shared artistic height field beyond the walkable paths. This is fictional terrain without surveyed Everest elevations.

Licences for the integrated components are in `vendor/`.

## Asset formats

* `assets/everest.r16` is a 512 by 512 unsigned little-endian height field at one metre per sample. Height is the unsigned value divided by 1024 in metres. In `game/massif.hpp`, each district has a row origin. Heights blend outward from the walkable boundary so the artist can change the peaks without moving gameplay.
* `assets/surfaces.png` is a 512 by 512 linear data atlas. Each of 256 material IDs occupies a 32 by 32 cell in row-major order. Red controls roughness, green metallic response and blue emission. The lightweight GGX approximation computes scalar illumination for the existing albedo path. Bloom runs before the HUD. The renderer packs source tiles into a larger internal GPU atlas. Cinematics, fonts and menu art have separate size budgets.
* `assets/light/*.png` are 320 by 512 irradiance maps. Rebuild with `./build/phreak --bake-lighting` after changing collision. The tool writes next to the executable in `build/assets/light/`.
* Reflections reproject visible opaque depth across the main pool plane at 13.93 m. Hidden and off-camera surfaces cannot appear. Soft shadow edges use depth taps toward the active light. Both techniques depend on the visible scene.

The following commands regenerate the **default** surface and terrain data from the repository root. They overwrite any custom files at those paths.

```sh
c++ -std=c++20 -I. tools/surfaces.cpp -o build/surfaces && ./build/surfaces
c++ -std=c++20 tools/relief.cpp -o build/relief && ./build/relief
cmake --build build --target refresh_assets
```
