# PHREAK / Dead Air

A single-level native FPS prototype. Use the panel left of shutter 07, reconnect the feeder at the far end of the right tank row, cross the turbine hall, take the left ramp, restart the exchange, ride the lift behind the console and transmit from the rooftop. Breaking the relay enables a manual bypass.

## macOS

Install Xcode Command Line Tools and CMake 3.20 or later. With Homebrew, use `brew install cmake`. From this checkout run

```sh
cmake -S . -B build -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release &&
cmake --build build --parallel "$(sysctl -n hw.logicalcpu)" &&
ctest --test-dir build --output-on-failure &&
./build/phreak
```

## Windows

From a Visual Studio 2022 x64 developer shell with Desktop development with C++ and a Windows SDK installed, run

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\Release\phreak.exe
```

CMake downloads checksum-pinned SDL 2.32.8 on first configure. Keep assets beside the executable. Rebuild after changing assets. The test renders PNG frames in the executable directory and checks hit regions, save/load, lift travel and mission completion. It bypasses window and sound device initialization.

## Controls

Use arrows and Enter or the mouse in menus. WASD moves, Shift runs, Space jumps, mouse aims, left click fires, R reloads and E interacts. Walk over supplies to collect them. Escape pauses. F5 and F9 save and load one local slot shared with autosaves. New Game overwrites it. Saves are local to the current build.

## Implementation and limits

* C++20, custom 800×450 CPU triangle rasterizer with SDL Direct3D 11 presentation on Windows and Metal on Mac. The backend is checked at startup. Geometry uses software depth, perspective-correct UVs and a material and entity buffer for aiming. No external game engine.
* Three 256×256 PNG atlases for the loading dock, equipment and industrial materials, the last with sixteen 64×64 cells, plus a 192×96 glyph atlas. The world and weapon use the same material set. The HUD uses atlas glyphs and solid vector bars. Impact marks recycle after 256 hits. Lift marks travel with the platform. Edges can overhang thin surfaces.
* Warden is a T-pose GLB with 22 Mixamo-style joints and rigid single-joint weights. Its PNG reference is relative. Keep joint order and bind axes when editing. Locomotion, aiming and falls are procedural. The first-person player has a weapon and hand representation only.
* The route uses authored height and collision rules. Physics, AI sight checks, sounds and animation are provisional. No rigid-body sandbox or full campaign. Both consoles independently track display, keyboard and breaker damage.
* Optional offline C++ tools regenerate the rig and console font from the project root. The rig tool requires nlohmann json.hpp 3.11.3 on its include path. Prebuilt assets are included.
* Third-party code includes SDL2 (zlib), cgltf (MIT), stb_image, stb_image_write and stb_easy_font (MIT or public domain). See source headers for notices.

## Input and visual update

SDL GameController supports one mapped controller at a time. Connect by USB or Bluetooth. Left stick moves, stick click held sprints, right stick looks. LT aims and RT fires once per squeeze. South interacts, west reloads, north jumps and east toggles crouch. Start pauses. Use D-pad up/down, south to confirm and east to back out. Prompts use Xbox labels. Keyboard additions are C for crouch and right mouse for precision aim. Options provides independent stick sensitivity. Disconnect pauses gameplay.

The equipment atlas pairs intact and destroyed fronts. The upper pair shares a UV split at the keyboard. The lower pair supplies the breaker cabinet. Each station stores three bits in the checkpoint. The relay powers exhaust fans and lighting. The Orbitron title mask uses the Google Fonts face under the included SIL OFL. The smoke test uses a virtual SDL controller and renders live.png and broken.png.

## Loading dock update

Use F or click the right stick for the flashlight. In the yard, use the panel beside the shutter. Follow the right-hand tank row to the feeder, then take the ramp to the upper relay. Damaged controls remain usable through a manual override. The shutter blocks movement until raised. Fresh games begin outside. Version 2 checkpoints automatically start with the shutter and feeder enabled.

Shooting a tank vents steam from its side for nine seconds. The cloud interrupts guard sight and its hiss falls off with distance. The callback mixer layers stereo effects over wind, machinery, fans and steam. Rain is a screen effect outdoors. The flashlight uses a depth-attenuated cone. The smoke test now checks the shutter, feeder, mixer output, tank hit and sight obstruction. It writes dock.png and steam.png beside the executable.

## Combat pass

All three weapons are available at spawn. Use 1 / 2 / 3, mouse wheel or controller bumpers to switch. The pistol fires once per press, the SMG repeats while held and the twin shotgun resolves nine separate pellet hits per shell. Ammunition pickups replenish the selected gun. Changing weapons cancels a reload. Space or Y/Triangle queues one jump per press, with a short input buffer before landing.

The patrol atlas supplies clothing, hardware and impact sprites. Hits follow the animated joint, including during falls. Arm injuries slow return fire and leg injuries slow pursuit. Headshots remain lethal. The game recycles 24 wounds per guard, 48 floor stains and 192 airborne droplets. Checkpoints retain weapons, ammo, wounds and floor stains. Older saves start with the pistol selected.

The smoke test checks the jump arc, switching, shot consumption, pellet hits, limb effects, headshots, impact recycling and checkpoint restoration. It writes weapon0–2 and strike0–2 PNG frames into the build output.
