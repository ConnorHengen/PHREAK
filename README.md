# Future Everest

On the Divide, collect the ice picks from the rental locker. If you missed them, the upper cable station issues a spare pair on arrival. Select **Ice Picks** in the bottom-right inventory slot to equip or stow them. For quick access, press **X** or hold the left stick button and click the right stick to draw or stow them. You can also cycle past the last firearm to equip the picks. Press LT for a left strike or RT for a right strike (Left Ctrl and left mouse respectively). Melee costs no ammunition. Selecting a firearm stows the picks. On steep blue ice Mira automatically plants the picks if you own them and returns to the previous selection on leaving the ice. Hold the left stick in the desired direction and alternate LT and RT to climb. Either axe can lead. Release and press again for each stroke. Flat ice stays slippery. Jump toward a ledge to catch it, move sideways to shimmy and press Jump again to climb up. Interact or crouch drops the grip.

[Replacement specifications and production checklist](docs/REPLACEMENTS.md)
[Geometry, terrain, rendering and third-party components](docs/ENVIRONMENTS.md)

Return Line is optional. Recover a Car Six tape and take it to the handset at the district entrance. Use Left and Right to tune by one step or Up and Down for five. Confirm at full signal to earn two dollars and a district reply. Check the journal for each transmission and the map for cyan marks. The final report tracks all ten.

A ten-chapter C++ third-person and first-person shooter prototype set at Mega Plaza 07, an Arctic city built around a research complex. You play a hacker trying to expose the link between Brew 9 and the specimen labs on the city news feed. Use the panel left of shutter 07, reconnect the feeder at the far end of the right tank row, cross the turbine hall, take the left ramp, restart the exchange, ride the lift behind the console and transmit from the rooftop. Breaking the relay enables a manual bypass.

[Encounter roster and locations](ENCOUNTERS.md)

The east doors beside the loading dock lead into Customs. Take the ramp up to the inspection bridge or follow the belt below. Brew 9 has a raised filler inspection deck and the Nursery has a crossover above the registry hall. Pickups, hacking, food and drinks keep the selected shoulder view.

## Car Six

Forty workers took the night tram. The city published an empty manifest. Follow Len's tip at the loading dock and climb the left stack for the first of ten optional recordings. Walk over a cassette for ammunition and a text transcript. Use Up and Down in the journal to review earlier transcripts or location hints. Amber squares on the city map mark recovered tapes. The ending changes at five and ten tapes.

On High Street, patch the cinema ticket desk before leaving. Its return line lets you bypass interference at the final mast. Otherwise destroy the two glowing fans of the rooftop interceptor. The surviving fan fires faster. Dodge the bolts and use the terminal for reserve ammo if needed.

## Vertical routes and return travel

* Use E or Y at either end of a yellow ladder. Move forward or back to climb. Use E or Y again to let go. V or D-pad Up changes view while climbing. Try the right stack in the loading dock.
* Jump toward a reachable edge and keep pushing toward it as you descend. Once hanging, shimmy with A/D or the left stick. Press Space or A/Cross to pull yourself up, or E or Y/Triangle to drop.
* Use the freight lift from either landing. At chapter airlocks, use the side panel inside the arrival cabin to go down one chapter. Return to the exit terminal to reopen the forward route, then use the up control or walk to the back of the cabin. Checkpoints retain visited areas from this build onward.
* The nursery's eight cylinders share one hall. Shoot out the glass, then jump over the metal lip between the supports. The raised base stays solid.
* Hold LT or L2 to acquire visible turrets, patrol drones and exposed interceptor fans. Push the right stick firmly toward another target to switch.

## Black Ice

Travel from Bus B toward the rescue mast to reach the Black Ice cave. The Yeti winds up before throwing ice at range or slamming at close quarters. Jump the slam. Each of the first three stands ends with a retreat. Follow to the ice lip, use E, Y or Triangle and push up to ascend with the picks. The top of each ascent is a checkpoint. Defeat the Yeti on the fourth shelf, then use the far door to resume the route to the mast. Cleared crossings stay clear.

Elsewhere, jump into low edges to scramble over them. While hanging, hold sideways to follow supported corners or jump sideways to transfer to another grip on the same face. Mobile machines occasionally leave a glowing magazine on their wreck. Walk over it to recover ammo for the current weapon.

## Camera and combat

| Action | Keyboard | Controller |
| --- | --- | --- |
| Switch third / first person | V | D-pad up |
| Swap shoulder | Z | D-pad left |
| Enter / leave low cover | Q | D-pad down |
| Peek and aim | Hold Left Ctrl | Hold LT / L2 |
| Arc caster | G | D-pad right |
| Slide while moving | Hold Left Shift and tap C | Hold left stick click and tap B or Circle |

Face a low crate or divider within one metre. Strafe along it, hold aim to expose yourself, then release to duck. Jump or pull away to disengage. Watch the flanks. Aim pulls the third-person camera in over your shoulder. Firing on the move raises the weapon without zooming. Release aim and stop firing to return to a low carry after a short delay. Interacting, consuming items and riding flumes retain your selected view. Use V or D-pad Up for first person.

Hold LT / L2 near a visible enemy. Tilt the right stick gently up for the head, down for the legs, or sideways to move across the torso. Push toward the outer edge to change enemies in that direction. Return toward centre to rearm the switch. Released aim returns to free look.

The character solver bends both legs against the local floor. Walking, running, crouching, slides and jumps use the existing GLB joints. The first-person gloves remain separate. The footstep mixer uses five concrete and five snow samples with distance-based timing.

The arc caster seeks a visible hostile near the reticle within 18 metres, then jumps twice between nearby targets. It recharges in five seconds. Later sectors have a hovering patrol at the second security mount. Dodge its slow bolt or break the drone. Headshots remain instantly lethal. The final hit determines the short reaction that feeds the ragdoll.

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

CMake downloads checksum-pinned SDL 2.32.8 and Jolt Physics 5.3.0 on first configure. Keep assets beside the executable. Rebuild after changing assets. The test renders PNG frames in the executable directory and checks hit regions, save/load, lift travel and mission completion. It bypasses window and sound device initialization.

## Controls

Use arrows and Enter or the mouse in menus. WASD moves, Shift runs, Space jumps, mouse aims, left click fires, hold Left Ctrl for precision aim, R or right click reloads and E interacts. Walk over supplies to collect them. Escape pauses. F5 and F9 save and load one local slot shared with autosaves. New Game overwrites it. Saves are local to the current build.

## Implementation and limits

* C++20 hybrid renderer with Direct3D 11 on Windows and Metal on macOS. Native shaders transform and skin visible geometry and sample the material atlas. An 800×450 software pass supplies depth, aiming IDs, light and overlay masks and fallback color. No external game engine.
* The 512×512 plaza atlas contains 16 illustrated cells. A 256×256 finishes sheet supplies district materials. Additional 256×256 PNG atlases for station props, crew, Arctic assets, patrol, the loading dock, equipment and industrial materials, the last with sixteen 64×64 cells, plus a 192×96 glyph atlas. The world and weapon use the same material set. The HUD uses atlas glyphs and solid vector bars. Impact marks recycle after 256 hits. Lift marks travel with the platform. Edges can overhang thin surfaces.
* Warden is a T-pose GLB with 22 Mixamo-style joints and rigid single-joint weights. Its PNG reference is relative. Keep joint order and bind axes when editing. Locomotion, aiming and falls are procedural. The chase camera uses the animated character rig. First person uses dedicated weapon and hand models.
* The route uses authored height and collision rules. Physics, AI sight checks, sounds and animation are provisional. The ten sectors use authored collisions and chapter transitions. Both consoles independently track display, keyboard and breaker damage.
* Optional offline C++ tools regenerate the rig and console font from the project root. The rig tool requires nlohmann json.hpp 3.11.3 on its include path. Prebuilt assets are included.
* Third-party code includes Jolt Physics (MIT, see vendor/Jolt-LICENSE.txt), SDL2 (zlib), cgltf (MIT), stb_image, stb_image_write and stb_easy_font (MIT or public domain). See source headers for notices.

## Input and visual update

SDL GameController supports one mapped controller at a time. Connect by USB or Bluetooth. Left stick moves, stick click held sprints, right stick looks. LT aims and RT fires once per squeeze. South jumps, west reloads, north interacts and east toggles crouch. Start pauses. Use D-pad up/down, south to confirm and east to back out. Xbox prompts use A for jump and Y for use. SDL-recognized PlayStation pads show Cross and Triangle. Unknown mappings default to Xbox glyphs. Keyboard additions are C for crouch and Left Ctrl for precision aim. Options provides independent stick sensitivity. Disconnect pauses gameplay.

The equipment atlas pairs intact and destroyed fronts. The upper pair shares a UV split at the keyboard. The lower pair supplies the breaker cabinet. Each station stores three bits in the checkpoint. The relay powers exhaust fans and lighting. The Orbitron title mask uses the Google Fonts face under the included SIL OFL. The smoke test uses a virtual SDL controller and renders live.png and broken.png.

## Loading dock update

Use F or click the right stick for the flashlight. In the yard, use the panel beside the shutter. Follow the right-hand tank row to the feeder, then take the ramp to the upper relay. Damaged controls remain usable through a manual override. The shutter blocks movement until raised. Fresh games begin outside. Version 2 checkpoints automatically start with the shutter and feeder enabled.

Shooting a tank vents steam from its side for nine seconds. The cloud interrupts guard sight and its hiss falls off with distance. The callback mixer layers stereo effects over wind, machinery, fans and steam. Outdoor snow uses a screen-space particle effect. The flashlight uses a depth-attenuated cone. The smoke test now checks the shutter, feeder, mixer output, tank hit and sight obstruction. It writes dock.png and steam.png beside the executable.

## Combat pass

Start with a pistol and recover the SMG and shotgun from fallen guards. Use 1 through 8, mouse wheel or controller bumpers to switch. The pistol fires once per press, the SMG repeats while held and the twin shotgun resolves nine separate pellet hits per shell. Ammunition pickups replenish the selected gun. Changing weapons cancels a reload. Space or A/Cross queues one jump per press, with a short input buffer before landing.

Hold Left Shift or click and hold the left stick to run while firing. Terminal sequences accept all four arrow keys or D-pad directions. In shoulder view, a target visible over cover can still be protected by a wall between the character and the target.

### High Street overlook

Ride the ascending escalator and face the broadcast screen. Each cyan lintel beside the screen marks a ramp to the third floor. Both flights lead to the same curved observation deck. Look down at the steam main from the glass rail. After the collapse, the ramps remain open and the route around the debris still runs through the side wings.

The test build captures the approaches in `stairways.png` and `promenade.png`. It walks both directions of the loop before and after the collapse, then checks the centre aisle in each auditorium. The loading crane and surgical lights are environmental animation and scenery. They have no player controls.

### Upper galleries

Look for the following side entrances while travelling forward. Take the ramp, climb the ladder or call the platform from either landing. Check the upper gallery for the weapon pickup.

| Area | Side | Key | Weapon |
| --- | --- | --- | --- |
| Plaza Underpass · Counterweights | Right | 4 | R6 Magnum, six-shot heavy sidearm |
| Quarantine · Observation | Left | 5 | C24 Carbine, automatic rifle |
| Echo Weather · Radiosonde | Left | 6 | S5 Longshot, scoped rifle |
| Night Shift · Dispensary | Right | 7 | Ion Driver, disrupts machines |
| Last Light · Transformers | Left | 8 | F40 Cyclone, automatic flechettes |

In Counterweights, follow the stair landing out over the winding drums. The lift drives their rotation. Observation has a curved upper walkway around the glass pressure vessel. The twin platforms in Radiosonde overlook a moving dish. A crosswalk over the pharmacy counter connects the two sides of the dispensary. The transformer service deck extends behind the weapon rack in Last Light.

Mountain snow retains nearby tracks in a rolling cache of 512 one-metre tiles. Old impressions are recycled as new ones are made.

The patrol atlas supplies clothing, hardware and impact sprites. Hits follow the animated joint, including during falls. Arm injuries slow return fire and leg injuries slow pursuit. Headshots remain lethal. The game recycles 24 wounds per guard, 48 floor stains and 192 airborne droplets. Checkpoints retain weapons, ammo, wounds and floor stains. Older saves start with the pistol selected.

The smoke test checks the jump arc, switching, shot consumption, pellet hits, limb effects, headshots, impact recycling and checkpoint restoration. It writes weapon0–7, strike0–2 and paired entry/gallery PNG frames into the build output.

## Life in Plaza 07

Spend one dollar with E, Y or Triangle. You start with two dollars and collect one to three dollars by walking over the colour-coded bills dropped by defeated enemies. Each district kiosk and each of the three concourse machines has 30 servings. The front prompt shows the remaining stock. Its breakable TV cycles between animated local news, signal loss and static. Once the item drops into your bag, open the field kit with Tab or Select, change to Inventory, scroll past the guns and confirm to use it. Fizz restores 20 HP, Brew 9 restores 25 and clears cold, and a Power Brick restores 45. PHRG checkpoints keep supplies and in-progress purchases.

Halfway through chapter 05, High Street opens into the shopping concourse. Ride the right escalator up to Cinema 7 for the looping Deep Time trailer and explore the side balconies. The left escalator returns you to the fountains. Under the cinema, three machines sell all three products while you have cash. Continue under the balcony to the brake house and the second outdoor span. The retail art and two eight-frame sequences use assets/mall.png and assets/reels.png.

Watch patrols from cover. After losing sight of you, guards investigate your last known position. Use a staffed desk after speaking to its operator to trigger a delayed PA test and draw patrols off their route.

## Plaza chapters

The rooftop link leads into Plaza Underpass. Meet Dr Sen, override the bore lift and enter quarantine. In Live Culture, get Dr Vale’s genome key and purge the specimen archive. After Last Light, contact Kim in Skyline Pirate TV, repoint the dish and broadcast the evidence. Follow the cyan distance and amber bearing indicator. At a console, use Up and Down or the D-pad to match the sequence. An incorrect input restarts it. Escape or controller B/Circle disconnects.

Masked Arctic raiders rush or throw at range. Friendly climbers provide access. Use E, Y or Triangle near a fallen armed guard to equip their gun and recover a magazine. Chapters carry ammunition forward and autosave on entry. Heated sections reverse cold buildup. A full exposure meter costs five health per second. Boots compact the snow surface as you move. Running and later outdoor sections leave deeper marks. A shared cache holds 512 one-metre patches at 64 samples per metre. Each footfall rebuilds local normals from the combined pressure and pushed-up edges. The oldest patches are recycled. Loading a checkpoint reconstructs the last 80 contacts in that district at walking pressure. The relief is visual and does not change collision height.

## Sound and exposure

The title screen plays an original ambient acid-house loop. Starting a session crossfades into the exploration cue. Encounter zones and intact tanks introduce suspense before gunfire, damage or nearby loose specimens bring the danger cue forward. The mixer holds the peak for four seconds after danger and releases over about six seconds. Airlocks and side rooms let the music settle. The three 44.1 kHz mono WAVs loop with one second of overlap.

Ice cracks sound at each eighth of the exposure meter. At high exposure the visor frosts inward and melting sounds mark recovery as warmth returns. The sightline and HUD stay readable.

The optional rig generator accepts a hands argument to export assets/glove.glb. Both hands instance this 17-joint glove with procedural finger curls. The tread generator writes assets/tread.png. All ten levels share the hybrid renderer, with hand-authored sloped sections and individual props in the later levels. The smoke test checks route continuity at quarter-metre intervals and separately exercises objective interactions, glyph selection, loot, cold and warming.

## Target tracking and ragdolls

Hold LT/L2 while facing a visible hostile within 19 degrees and 28 metres. Flick the right stick toward another visible enemy to switch, centering it between flicks. Cyan brackets mark the selected chest. Release LT/L2 to free look. Mouse aim remains manual. Scientists, dead enemies, cover and steam are excluded. Lock selection uses the previous rendered world pass.

A 14-point constrained ragdoll starts from the animated pose on death. Hits transfer directional impulses and bodies collide with the authored collision bounds. PHR6 saves preserve body positions and velocities. Older checkpoints still load, with their existing fallen enemies retaining the old pose.

## Station stories and feedback

Look for lit signs over paired doorways. Each chapter has an optional passage that loops back into the main route. The wall panel in each room is single use and creates a checkpoint. Decisions carry across chapter transitions and affect subsequent conversations and the final radio report.

* Dead Air — Enter Pump 3 along the right-hand wall to vent the tank row. Steam interrupts sight lines.
* Plaza Underpass — Check the Med Bay on the left after the ice tunnel for a trauma kit.
* Live Culture — Search the Isolation ward on the right for a control that slows the raiders in this chapter.
* Skyline Pirate TV — Find Rescue on the left in the heated station. Contact the pilot to reduce the rate of heat loss.

Shooting marked windowpanes lets freezing air into the immediate area. Shooting ceiling fixtures reduces local illumination. The PHR8 checkpoint stores broken panels and room decisions. Gunfire extends hostile detection range for three seconds. Scientists recoil from gunfire, then gesture after you speak with them.

Options → Vibration toggles SDL controller rumble for this session. Weapon patterns vary by gun. Damage pulses take priority over shooting. Cold damage has a separate short pulse. Availability depends on the controller, driver and connection. Smoke tests use a virtual controller rumble callback. The game remains single-player.

### Chapter 01 freight stores

At the top of the ramp turn left at the amber lintel. Aim at a wooden crate and press E, Y or Triangle to carry it. Press use again to drop it, or fire to throw it. Set a crate down on the striped pad beside the shutter. The green light confirms the latch. Inside, use the medical chest for up to 35 health and one magazine of reserve ammunition. Leave through either opening to return to the relay.

Seven cargo bodies run at 90 Hz in a local Jolt simulation. Cargo stays inside the freight hall. Pressure, angular motion, gun impacts, contact shadows and positional impact sounds use the simulated transforms. The player uses the existing movement controller with horizontal crate pushes. PHR9 saves preserve the cargo, door and claimed supplies. Older saves initialize the room on load. The smoke test writes freight.png.

## Continuous play

Use the last terminal in each of the first nine sectors, walk around it, then follow the striped sill into the airlock. You can turn back until you reach the inner trigger. When the rear door seals, the game prepares the next sector's guards and simulation using resident map data. The closed cabin preserves your position relative to the doors, view direction, health, exposure, weapon and ammo across the handoff. Travel between sectors is one-way. After the final transmission, wait for the pilot's response and interact with the terminal again when ready to evacuate.

Open the steel gear vault door in each signed side room with E, Y or Triangle. Ten hidden records vaults contain field reports and spare ammunition. In the med bay, isolation wing and six middle sectors, reading the log unlocks a second exit behind the control station. Doors use the same E, Y or Triangle interaction as terminals.

The audio mixer crossfades two original loops as you move between shelter and threat volumes. The airlock and secret panels use a pneumatic seal sample. The CRT sweep uses local glass coordinates, leaving the housing and broken display static. PHRB checkpoints include airlock and records-room state and can load PHRA and older saves.

## Between Live Culture and Skyline Pirate TV

| Sector | Contact | Required side objective | Optional supply route |
|---|---|---|---|
| 04 Brew 9 Brewery | Ortiz | Open the malt valve | Inspection sump |
| 05 High Street | Lin | Arm the cable brake | Winch shelter |
| 06 Echo Weather | Basu | Isolate the return | Listening post |
| 07 Night Shift | Reed | Transfer oxygen | Laundry |
| 08 The Nursery | Mori | Cut nutrient flow | Cold storage |
| 09 Last Light | Okafor | Disconnect bus B | Spare transformer |

Talk to the contact and follow the bearing indicator to the side panel before hacking the main terminal. Each supply route rejoins the main path and grants up to 20 health and a spare magazine. Watch for red targeting beams from marksmen, dodge the crested aliens’ projectiles and shoot the sentries before their warning tone ends.

For an older checkpoint already in Last Light or Skyline Pirate TV, load a save from Night Shift or earlier, or start a new run to reach the inserted sectors. Skyline Pirate TV keeps its original internal save ID.

The four pipe finishes in assets/pipe.png are generated by tools/pipe.cpp. The horizontal axis follows the cylinder length, with a separate radial mapping for the end caps.

## The Nursery

Follow the airlock out of Night Shift. Dr Mori warns you about the tanks ahead. Six pressurized cylinders hold two strains of non-humanoid specimens. Two more are already loose. Glass blocks rounds until a shot ruptures the cylinder. Released specimens tumble out with the water, recover and crawl toward you. The plated six-legged strain is slower and tougher than the eight-legged strain. Aim at the eye cluster for an immediate kill. LT/L2 can acquire them once they recover. Cutting the nutrient flow in Perfusion reduces movement speed by 39 percent.

The spill uses animated translucent sheets, spray, fragments and a persistent puddle. Checkpoints preserve tank breaches, release progress, creature health and location. The smoke test records nursery.png, rupture.png and crawler.png.

## Field kit and service lines

Press Tab or M, controller Back / View, or the PlayStation touchpad button during free movement. Use Q/E or the bumpers to cycle pages. Arrows or the D-pad navigate. Enter, A or Cross selects a category, equips a piece or uses an inventory item. R, Y or Triangle rotates the gear preview. Escape or cancel backs out.

Mira starts in thermal layers with one available outer item per category. Select an equipped piece again to remove it. After opening the first shutter look to the right for Pump 3. Enter the side room, use the steel vault door with a light strip and check both walls just inside. Open or close lockers using E, Y or Triangle. Opening one transfers its gear immediately. The first pair contains two sets and each remaining district holds one set, split between upper and lower gear lockers. All 55 additional pieces are cosmetic. Checkpoints and chapter travel retain your finds and selections. Talk to the shaman near the loading dock for a route hint.

The wardrobe uses one permanent mesh, three thermal meshes and 60 interchangeable parts on a shared skeleton in assets/mira.glb. The offline tools/alpine.cpp compiler generates the rig and fabric atlas. Run phreak --icons to render wardrobe thumbnails into the runtime assets/icons directory. Inventory uses a fixed portrait. Gear displays the animated model.

The map follows each district's survey path. Amber shows your position and facing, cyan the explored route, and white elevated segments. It records distance along the route rather than individual rooms. PHRE saves preserve explored segments and calls. Earlier checkpoints begin recording from the load position.

Stand to the left of a concession to use its handset, or at the front to buy supplies. Call twice for the resident's tip. Calls are text transmissions. The TV can be shot independently.

## New interiors

* In Brew 9, enter the west doors near the long green-tiled hall. Follow the linked fermentation vessels to the canning line. Use the small control beside the first filler to stop or restart it. A second doorway leads back to the main aisle.
* At Cinema 7, take the upper west doorway beside the box office. The foyer leads to two auditoriums with separate looping short animations. The cinema news relay remains at the original box office.
* In Palm Springs, choose either open slide or the faster centre tube. Go east from the landing pool through the tiled arch to the river. Swim with the current or cross to the palm island.

## High Street service loop

Walk past Cinema 7 toward the tram to trigger the steam-main failure. The game checkpoints the closure. Face the debris and take the brake house on the left or enter Palm Springs on the right. Follow the edge of the pool to the far door, or go through the boiler bays and follow the storm drain. All routes return to the tram approach.

Approach a resident and use E, Y or Triangle to speak. Return for a second line. Nearby gunfire interrupts browsing and work routines. At Deli Corner, two dollars buys a pair of bars for the inventory. The wallet, resident conversations, and closure persist across transfers. The pool leads to the flume hall through the Palm Springs arch.


## Traversal and encounters

* At the loading dock, face the gate and jump toward the low crate on your left. Jump again toward the next crate to reach the cash and ammunition case. Forward movement on a rising jump helps clear the lip. Crate tops and cover islands support landing. This is a short mantle, not free climbing.
* In chapter 03, Live Culture, look for the cylinder on the laboratory floor near Dr Vale. Shoot the glass to release the specimen. The six additional tanks in chapter 08 are still present.
* Shield wardens advance into close range. Three pistol hits to the shield or one shotgun blast disables it. A headshot above the plate still kills instantly. Fast hunters pause and then rush. The larger crested strain spits from range.
* In High Street enter Palm Springs to the right of the collapsed passage. Turn left beneath the pool sign, then climb the stairs against the left wall. Stand at a flume entrance and press E, Y or Triangle. Move across the surface to swim and push against the pool rim to climb out. Guns are lowered during the ride and surface swim.
* The audio mix adds a water ambience loop, splash and tank rupture recordings. The regression test renders live-tank.png, released.png, shopper.png, waterpark.png and ride.png in the build folder.

## Renderer checks

Future Everest uses C and C++ only for host code. On macOS CMake downloads Apple’s pinned metal-cpp headers. SDL manages native windows and input. Shader source targets Metal and Direct3D 11.

Use F3 in windowed mode to see the backend, frame rate, CPU draw time and triangle counts in the title bar. Set PHREAK_REFERENCE=1 before launching to compare against software rendering. Run the executable with --gpu-smoke on a native desktop for a single presented frame or --render-check for a headless submission test.

After changing level geometry, run the rebuilt executable with --bake-lighting and copy its assets/light PNGs back into the source assets/light directory. See [engine progress](docs/PROGRESS.md) and [verification limits](docs/KNOWN_ISSUES.md).

### Mountain campaign playtesting

On the map, Active Time is accumulated simulation time in the loaded checkpoint. Reloading restores that value. It excludes paused menus and does not count attempts discarded on death. For a full playthrough measurement also record wall time, retries and optional rescues separately.

Set `EVEREST_PROFILE30=1` when launching a native build. The existing profiler logs 300-frame windows with p50, p95, p99, worst frame and number over 33.33 ms. Mountain area identifiers are 20 for the station group and approaches, 21 for Crown, 22 for the icefall and 23 for South Col. Remain in each region for a full sample window. Record the backend, hardware and settings alongside the output. Headless tests do not establish Metal or DirectX 11 performance.

## Native expedition frame test

Run a Release build in a visible window with `./build/phreak --profile-expedition` on macOS or `.\build\Release\phreak.exe --profile-expedition` on Windows with a multi-configuration build. Record the device, OS, display mode and refresh rate alongside stderr. The test sweeps the camera at four locations, discards 60 warm-up frames per location and reports median, p95, p99, maximum and missed 30 FPS deadlines for 300 frames each. Exit 7 indicates missing native rendering or skinning, 8 indicates a missed deadline and 0 indicates all measured frames met budget.

Times cover host-side scene rendering through presentation, including any blocking on display sync. They exclude normal gameplay updates and audio. This test cannot establish GPU execution time or sustained gameplay performance. Check traversal, combat and streaming separately on both hardware targets.

## Expedition landings and snow

Fall damage uses net height lost from takeoff to the
landing surface. Drops through 3 m are safe. A 4 m drop costs 9 HP, a 6 m
drop costs 32 HP and 10 m or more costs 100 HP before mitigation. A successful
shoulder roll halves damage, rounded down with a minimum of 1 HP for a
damaging fall. Grabbing a ledge interrupts the fall. Deep water and swimming
landings remain exempt.

Run `python3 art/camp/firn.py` from the repository root with NumPy and Pillow
to rebuild `assets/divide/firn.png`. The 128×128 texture fills the native snow
material slot without atlas borders. The bake checks wrap discontinuity in
both directions. Run the CMake target `refresh_assets` after rebaking.

### Expedition conversations

Approach a team member and face them. Use E, Xbox Y or PlayStation Triangle to talk, reveal the rest of a line or close it. Escape, Xbox B or PlayStation Circle skips the line. Radio calls and conversations leave the world running. The panel closes automatically after the text finishes. Return after a rescue or relay repair for follow-up dialogue.
