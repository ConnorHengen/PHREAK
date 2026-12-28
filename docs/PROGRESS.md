# Phase 01 • Engine modernization

Implementation in place. Performance and native visual acceptance remain open.

- Gameplay, world construction and UI live under game. Animation, streaming, rendering and the independently compiled mixer live under engine. Gameplay and rendering still share one translation unit and the existing simulation state.
- Metal and Direct3D 11 draw visible opaque geometry using an atlas, skeletal matrices and a per-sample visibility and light buffer. The reference rasterizer retains depth, targeting, effects and fallback color. Workers process disjoint screen bands. View rejection and visibility compaction reduce draw submissions.
- Eleven baked lighting and occlusion maps cover the ten districts and Black Ice. Runtime lighting includes screen-space shadows. Water and glass are sorted separately. Impact droplets and shards fade against scene depth.
- Airlock transfers prepare destination state and lighting asynchronously. Shared models, textures and sounds remain resident.
- Video options persist display mode, shadows, dithering, vertical sync and performance readout. F3 toggles frame rate, CPU draw time, culling and GPU submission counts.

## Exit checks

Run CTest for campaign simulation and render packets. Run phreak --gpu-smoke on each native display, then compare against PHREAK_REFERENCE=1 in both camera modes. Inspect aiming, silhouettes, water, shadows and overlay alignment at each display size. Time the full route including transfers and crowded fights on identified Mac and Windows hardware. Require sustained 60 FPS before closing this phase.
