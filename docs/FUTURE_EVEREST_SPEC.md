# Future Everest | Game design and production specification

**Proposed release criteria • Revision 1 • Single-player • Mac and Windows**

This is a commissioning brief for the finished game. Counts, timings and budgets are proposed targets unless labelled as existing. A playable prototype, a placeholder or a passing compile does not satisfy an asset or content requirement.

## 01 • Product

A full-length third-person action-adventure with optional first person. A climber and systems intruder follows a distress call through a commercial settlement built into Everest. A storm has cut off the occupied lower galleries. Recover the missing crew manifest, restore three infrastructure networks and reach the summit transmitter. The climbers rescued, routes opened and evidence recovered affect the evacuation and ending.

**Art direction.** An Xbox 360-generation cinematic look on modern hardware. Use high-poly sculpted assets, painterly PBR surfaces, deliberate silhouettes and restrained specular light. Give public spaces warm terrazzo, smoked glass, cream enamel, indoor planting, polished steel and believable late-1990s retail signage. Make exposed service spaces visibly colder with frost, hydraulic oil, patched insulation and numbered conduits. Reserve saturated colours for equipment, navigational landmarks, signal lamps and the blue, chrome and red interface. Avoid parody advertising, voxel geometry, generic industrial clutter and uniformly grim colour grading.

**Scope.** Target 12–15 hours for a first completion and 17–25 hours for optional completion. Verify against at least ten new players. Exclude loading, idling and repeated deaths. Retain the eight existing weapon families, controller support, character identity, wardrobe, inventory, NPCs, enemies and hacking animation. No multiplayer requirement.

## 02 • World and campaign

One continuous physical mountain. A district name describes a place on the mountain. No separate district coordinate spaces, map selection, travel prompts or black-screen teleports on the critical path. Use the same route, shading and collision in both directions. The summit should be physically reachable from the first spawn.

| Chapter | Authored geography and playable spaces | Required progression and change | First run |
|---|---|---|---|
| 1. South Anchorage | Moraine basin, climber village, weather refuge, collapsed approach road | Learn movement, rescue a stranded climber, receive radio and open depot | 50 min |
| 2. Talus Intake | Dam across a ravine, pump galleries, intake tunnels, maintenance gantry | Reroute pressure, climb the drained shaft, reopen service lift | 70 min |
| 3. Broken Glacier | Braided ice channels, moulin, under-ice passage and suspended freight | Acquire axes, choose sheltered or exposed ascent, survive slab failure | 65 min |
| 4. Cirque Exchange | Terraced public concourse cut into rock, shops, indoor garden, cable terminus | Restore transit, reach upper balconies, evacuate shoppers or recover evidence first | 85 min |
| 5. Pressure District | Housing terraces, clinic, roof walkways, district heating and flooded sublevels | Trace missing workers, isolate a leak, drain lower loop | 70 min |
| 6. The Hollow | Natural ice cathedral, abandoned expedition, geothermal vents | Three-stage retreating Yeti encounter across interconnected shelves | 65 min |
| 7. North Array | Radio telescope, rotating service bridge, relay galleries, cliffside galleries | Restore directional power, open the return tram, defend the dish | 75 min |
| 8. Wind Slab | Knife ridge, broken cable station, refuge buried in a drift | Navigate by beacon in a whiteout, cut a rescue route, manage exposure | 55 min |
| 9. High Camp | Pressurized shelter, oxygen plant, external maintenance truss | Acquire breathing equipment, decide which evacuation system receives power | 65 min |
| 10. Summit | Final rock step, signal tower, exposed transmitter crown | Survive final pursuit, transmit manifest, witness rescue outcome and credits | 60 min |

The allocation totals 660 minutes. Test each chapter separately. Add meaningful interactions, encounter variation and route choices where it runs short. Never stretch walks or increase enemy health just to reach runtime.

**Content floor.** Ten chapters, at least twelve substantial enterable complexes, three large settlement hubs, six optional exploration sites, twelve side missions, three bespoke bosses, twenty permanent shortcuts and thirty discoverable crew records. Repeated modules count once toward the authored content floor. Each chapter needs an establishing vista, a navigation decision, a new traversal or combat problem, a quiet interval, an irreversible event and a return path.

### Construction contract

1. Start from the existing Terrain3D elevation export. Preserve metre scale, compass orientation and documented survey registration. Keep the source as a reference. Sculpt a separate gameplay mesh for ridgelines, cirques, talus, cornices, river cuts, hanging glaciers and snow accumulation. Local displacement may change the survey only with explicit art direction.
2. Author caves, undercuts, rock arches and overhangs as closed triangle meshes. A height field alone cannot represent two walkable surfaces above one another. Stitch rock portals into the terrain and remove hidden terrain triangles. An exterior roof can also be somebody else's route.
3. Block out the complete mountain in shared world coordinates. Establish sight lines from lower terraces to future destinations before detailing. Build natural choke points at actual cliffs, deep fissures and buried passages. A critical complex must have a lower approach, a navigable interior gain in elevation and an exit onto the next viable shelf.
4. Give each major complex two circulation paths, three usable vertical tiers, a recognizable public or operational purpose, a mechanical service route, roof access where exposed, working doors, lifts or ramps, and a player-operated shortcut. Connect stair visuals to smooth collision ramps. Keep the layout asymmetric. Never use a single textured cube as an entire building.
5. Place machinery against foundations, connect pipes to equipment, provide maintenance clearances and show how personnel, supplies, heat, ventilation and waste circulate. A shop needs a counter, public floor, stockroom, delivery access and visible closure mechanism. Every powered prop belongs to a circuit.
6. Require walkable render surfaces to have matching collision within 3 cm near the player. Railings, glazing, door leaves and moving platforms must block or carry actors consistently. Every visible reachable door, ladder, balcony, roof and tunnel must work. A performer must be able to stand on both sides of any opening used in a cutscene.
7. Define a world graph of physical paths separately from the story dependency graph. Test climbing, jumping, detours and reverse traversal against every mandatory barrier. If a player can bypass a puzzle, either support that solution or alter the physical geography. Avoid invisible position checks.

### Reference encounter • Talus Intake

From a debris fan the player sees light through a broken turbine housing and the eventual exit 26 m above. The straight approach crosses a flooded lower gantry. The alternative climbs a fractured buttress to a maintenance hatch. Both enter the same pump hall. The player cuts local power or negotiates a moving flywheel, restores the bypass, then crosses the exposed impeller shaft. The water level visibly drops. A stranded operator now reaches the lift. Opening the lift connects the upper spillway back to the valley. Revisit after the storm and verify the lower route remains drained, the operator has moved and the lift still runs.

## 03 • Traversal, camera and interaction

| Surface or state | Required behaviour |
|---|---|
| 0–30° | Walk, jog, sprint and shoot. Plant feet independently and maintain contact downhill. |
| 30–45° | Shorter uphill steps, more forward lean, downhill braking and material-dependent sliding. |
| 45–65° | Automatic three-point scramble when pushing uphill. Maintain sideways traversal and controlled descent. |
| 65–85° | Four-point scramble on stable rock. Use axes on hard ice, verify purchase and support a retreat. Loose snow shears under load. |
| Above 85° and overhangs | Require a valid ledge, tool placement, fixed rope or authored climbable feature. Unsupported faces reject movement physically. |
| Edges | Hand catch, hang, shimmy, inside/outside corners, directional jump, mantle, drop and catch below. |
| Water | Wading, buoyancy, swim, dive, surfacing, shore mantle and jump out where clearance permits. |

**Controller.** Use a swept capsule, approximately 1.75 m tall and 0.30 m radius, with separate standing and crouched clearance. Start with 2 m/s crouch, 4 m/s jog, 7.6 m/s sprint, 1.2 m jump apex, 95 ms coyote time and 120 ms jump buffering. Tune by playtest. Integrate at 60 Hz. Measure surface angles from a support plane across multiple contacts. Apply 3° hysteresis and 100–200 ms animation blending. Do not infer a fall from a small downhill separation.

**Animation.** Use a locomotion state machine and direction/speed blend spaces with additive breathing, aiming, recoil and injury layers. Use two-bone IK with elbow and knee pole vectors, pelvis adjustment, hand and foot sweeps, contact locking, body clearance and release blending. Foot slide during a planted step must stay below 4 cm. Reachable contacts must stay within 3 cm of the surface. Use authored root motion for mantles and finishers, warped to validated endpoints. Cancel safely on obstruction.

**Camera.** Default over-the-shoulder, 3.2 m boom, adjustable shoulder, 65–80° vertical gameplay FOV with a separate aim profile. Use sphere sweeps and damped recovery. Preserve third person through jumps, pickups, hacking, aiming, drinking, reloads and traversal. Only explicit view input changes perspective. Preserve first-person hands and hacking performance. Match sleeves, gloves, equipped weapons and dominant hand to the character.

| Action | Keyboard and mouse | Xbox / PlayStation |
|---|---|---|
| Move and look | WASD and mouse | Left and right sticks |
| Sprint | Shift | L3 |
| Jump, catch or mantle | Space | A / Cross |
| Interact, talk, take or operate | E | Y / Triangle |
| Fire and aim | Left mouse and hold Alt | RT and LT / R2 and L2 |
| Reload | Right mouse or R | X / Square |
| Crouch, slide or drop | C | B / Circle |
| Previous and next weapon | Wheel, arrows or 1–8 | LB and RB / L1 and R1 |
| Cover and release | Q | Remappable contextual input |
| Perspective and shoulder | V and Z | Separate remappable actions |
| Field menu and pause | Tab and Escape | View and Menu / Create and Options |

Detect controller family at runtime, hot-swap prompts, include Xbox and PlayStation glyph sheets, dead zones, sensitivity, inversion, hold/toggle settings, remapping and independent vibration sliders. All screens must work from a controller alone.

## 04 • Combat, enemies and simulation

- Preserve the P12 pistol, V30 SMG, M6 Twin, R6 Magnum, C24 Carbine, S5 Longshot, Ion Driver and F40 Cyclone. Each needs distinct first- and third-person meshes, handling, audio, muzzle flash, reload, dry fire, pickup, projectile or hitscan behaviour and inventory art. Give every weapon a tactical use against a specific threat.
- Support mobile firing, shoulder aim, low and high cover, peeking, blind fire and switching sides. Resolve camera intent against a muzzle ray. Near cover must give a clear obstructed-fire cue. Never force a perspective change.
- Acquire visible threats within an initial 20° cone. Include mobile robots and turrets. A small stick offset moves aim from torso to head or limbs. A deliberate flick above 80% switches targets in that direction. Rearm below 35%. Break lock gracefully on obstruction.
- Unprotected human headshots are lethal. Resolve head, torso, weapon arm and leg hits separately. Blend flinch, disarm, limp or lethal reaction into ragdoll. Freeze dead facial motion. Match decals, splatter, sparks, fragments and sound to material, weapon energy and direction. Keep wounds attached to moving bones. Use bounded decal pools with oldest-first recycling.
- Require eight ordinary archetypes spanning rifle wardens, shield wardens, hostile climbers, marksmen, crawlers, mobile robots, turrets and airborne observers. Include sound investigation, last known position, line-of-sight loss, cover search, flank selection, disengagement and retreat. Navigation must track doors, lifts and broken paths.
- Three boss encounters need bespoke arenas, readable attack tells and changes to the playable space. The Yeti climbs to three successive shelves, with weight-bearing knuckle locomotion and at least two player routes between phases.
- NPCs use job-specific schedules and props, respond to danger, shelter, flee, regroup and remember completed rescues. Provide a recurring mountain guide and at least twelve named supporting characters. Lootable enemies drop their actual weapon and small cash amounts. Mobile machines sometimes drop ammunition.
- Cold, shelter, wetness, snow depth and late-game oxygen interact. Include accumulating frost, cracking and melting audio, readable thresholds and recovery. Tracks alter trail normals, depth and resistance for players, enemies and NPCs. Avalanches have warning, escape routes, physical displacement, burial or rescue and persistent debris.
- Include working shops, lockers, radios, directional-arrow hacking, electric panels, water controls, vending machines with 30 purchases, and equip/open/drink/eat animations. Terminal faces use independent intact, damaged and failed UV regions. CRT scanlines stay inside glass. News loops use a separate screen material and break to glass and static.

## 05 • Asset production and art acceptance

**High-poly source models and PBR texturing are required.** Retain editable high-resolution source meshes. Retopologize, UV unwrap, bake and paint the ship meshes. A dense tessellation of a low-detail model is insufficient. Sculpt anatomical landmarks, fabric tension, insulated seams, tread, armour joints, machined bevels, fasteners, weathering and material transitions. Spend runtime geometry on silhouettes, deformation and useful depth. Bake small detail.

| Asset class | Suggested high-poly source | Runtime LOD0 triangles | LOD1 / LOD2 triangles | Material sets |
|---|---:|---:|---:|---:|
| Fully equipped heroine including hair | 2–8 million | 22,000–32,000 | 14,000 / 6,000 | 4–6 |
| First-person arms and hands | 1–3 million | 8,000–14,000 | First person only | 2 |
| Named NPC or elite enemy | 1–4 million | 14,000–22,000 | 9,000 / 4,000 | 3–4 |
| Standard enemy or civilian | 0.5–2 million | 8,000–15,000 | 6,000 / 2,500 | 2–3 |
| Creature boss | 3–10 million | 28,000–45,000 | 18,000 / 8,000 | 4–6 |
| First-person weapon | 0.3–2 million | 8,000–16,000 | 4,000 / 1,500 world | 2 |
| Hero machine or vehicle | 0.5–5 million | 12,000–35,000 | 12,000 / 4,000 | 3–5 |
| Usable prop | 50,000–500,000 | 1,200–5,000 | 800 / 250 | 1–2 |
| Small repeated prop | Detail sculpt as needed | 100–800 | 150 / billboard or cull | Shared atlas |
| Architectural bay | Bevel and trim source | 3,000–15,000 | 40% / 15% of LOD0 | 2–4 shared |
| Rock, ice formation or tree | 0.2–2 million | 1,200–8,000 | 40% / 12% of LOD0 | 1–2 shared |

These are modern hardware budgets for a stylized result. Profile the worst visible combinations and reduce them if needed. A triangle count alone cannot approve an asset.

### Texture and material contract

| File suffix | Colour space and channel packing | Requirement |
|---|---|---|
| _BC.png | sRGB colour, optional alpha coverage | Hand-painted albedo, no baked directional glare |
| _N.png | Linear tangent-space XYZ, +Y convention | MikkTSpace bake, renormalize mip levels, verify both renderers |
| _ORM.png | Linear RGB | Red ambient occlusion, green roughness, blue metalness |
| _E.png | sRGB emissive colour | Independent masks for lamps, signage, indicators and display glass |
| _MASK.png | Linear channels documented per asset | Optional frost, dye, wetness and damage masks |
| _LM.png | Linear lightmap | Unique UV1, no overlaps, stable chart padding |

- Source painting at 2K–4K. Runtime material maps and atlas pages capped at 512×512 each. Medium pieces use 256², minor props 128² or shared 64² cells. Use multiple small sheets or repeatable trims where density matters. A 512² sheet with 16 equal tiles gives only 128² per tile before padding.
- Export PNG masters. Generate mip chains offline. Preserve alpha coverage and use at least eight pixels of edge dilation at 512². Inspect atlas bleeding at three distances. Sample normal, roughness and metallic data without sRGB conversion.
- Target 64 texels/m on broad architecture, 128 on interactables and 256 near faces, hands and weapons. Reuse seamless surfaces, trims and prop atlases. Run pipe UVs along their length, wrap the circumference, separate caps and preserve consistent scale around bends. Allow less than 10% stretch on primary visible surfaces.
- Use dielectric surfaces near metalness 0 and bare metal near 1. Paint, frost and rust are dielectric. Starting roughness ranges are 0.15–0.30 for polished steel, 0.35–0.60 for worn painted metal, 0.65–0.90 for cloth and 0.75–0.95 for dry snow.
- Cloth needs weave, wear, dyed panels and directional fold highlights. Hair needs layered clumps, scalp occlusion, alpha-tested cards and damped ponytail physics. Use geometry visibility groups for headwear. Keep the same head and hide covered hair.

### Rig, animation and delivery

Use GLB 2.0, metre units, Y up, applied transforms and named mesh parts. Deliver a T-pose bind rig with a documented Mixamo-compatible joint map, root motion node, four normalized weights per vertex, weapon sockets, facial controls and optional hair bones. Keep the existing heroine's facial identity and dark thermal base layer. Ship 12 headwear, 12 tops, 12 bottoms, 12 boot pairs and 12 backpacks. Each of the 60 entries needs its own swappable mesh or documented shared base, matching PNG icon, clipping rules and unlock location. Start with one available per category.

Minimum heroine animation coverage includes eight-way movement, acceleration, pivots, stops, crouch, slide, jumps, hard and soft landings, ledge states, scramble, axes, swimming, cover, weapon-specific actions, pickups, hacking, consumption, injuries and recovery. Each enemy gets a locomotion set, search, telegraph, attack, reload or recovery, directional hit reactions and death transition. Require animation events for every visible foot contact, magazine insert, weapon discharge, latch and tool impact.

Each asset submission contains the source scene, high-poly sculpt where applicable, game GLB, LODs, simple dynamic or triangle static collision, PBR maps, material definition, preview turntable, origin and scale notes, licence record and a working in-engine placement. Validate file paths, missing maps, normals, mirrored tangents, bounds, pivot consistency and LOD changes in CI or local validation tools.

## 06 • Rendering, streaming and persistence

- Native C/C++ game with CMake, SDL2 platform input, Metal through metal-cpp and DirectX 11. No Objective-C or Objective-C++ game source and no external runtime game engine. Terrain3D is an offline terrain authoring tool. Use Jolt for physics, Recast/Detour for navigation and Effekseer for authored effects where integrated.
- Partition the mountain into streamable cells. Suggested sizes are 16–32 m for near terrain and 64–128 m for asset packages. Stage file reads, decompression, mesh creation, physics and navmesh preparation on workers. Bind GPU resources on the render thread within a time budget. Prefetch along velocity and cable paths. Keep collision resident ahead of movement and retain the previous LOD until the next is ready.
- Maintain a hierarchical terrain mesh with crack-free boundaries. Use screen-space error, hysteresis, material batching, instance buffers, frustum and spatial occlusion culling, indoor portals and HLODs. Visible buildings keep consistent silhouettes when approached. Remove redundant exterior faces only where the camera cannot reach them.
- PBR lighting with baked indirect light and AO, dynamic character shadows, soft contact shadows, emissive bloom, local fog volumes, sun shafts, planar reflections on selected water and polished floors, volumetric explosions and material-aware particles. Match daylight, interior light adaptation, snow and exposure on both APIs.
- Stable entity IDs persist opened routes, loot, purchases, defeated enemies, survivors, structural changes, weather milestones, equipment and quest state across unloading. Version saves explicitly, write atomically and migrate older saves. Include checkpoint recovery and a clean new game. Bound cosmetic footprints, decals and fragments separately from permanent state.

## 07 • Presentation, sound and release gates

**UI.** Chrome italic display lettering, blue glass panels, red focus state and amber waypoint accents. Include New Game, Continue, Load, Options, Extras, Credits and Quit. The field menu includes inventory counts, topographic map, gear preview and journal. Use controller-specific prompts. Support subtitles, text scaling, reduced shake and colour-independent indicators. Keep the reticle, health and objective legible under frost and injury overlays.

**Audio.** Original ambient acid-house and trance title theme, exploration loops, rhythmic tension layers, combat cues, horror cues and a quieter recovery state. Author transitions with hysteresis and bar-aligned fades. Supply separated music, ambience, dialogue, Foley, UI and effects buses. Require material and speed-specific footsteps with at least six variations per surface, distinct indoor and outdoor weapon tails, occlusion, room reverbs, cable strain, ice cracking, sliding snow and melting cues. Give every mandatory dialogue line subtitles and a stable asset ID. Opening and ending cinematics must be replaceable, skippable and safe to skip if missing.

**Performance gate.** Proposed minimum profiles are an Apple M1 with 8 GB and a Windows PC with GTX 1060 6 GB or equivalent and 16 GB RAM. Test 1080p output with adjustable internal resolution. Target 30 FPS, 33.33 ms per presented frame. Budget 25 ms GPU and 12 ms CPU on overlapping timelines. Reserve 2 ms CPU for stream integration. Profile camera spins, traversal, crowded hubs, storms, combat, reflections, cable rides and revisiting unloaded cells. Require p95 frame time at or below 33.33 ms and p99 below 40 ms on each target profile. Report raw captures and settings. A headless test cannot certify frame rate.

| Milestone | Acceptance test |
|---|---|
| Traversal prototype | Walk, scramble, climb, descend and fall on a material matrix at 15°, 30°, 44°, 45°, 60°, 75°, 85° and 89°. Verify transitions at 30, 60 and 120 Hz. |
| Vertical slice | A final-quality 30–45 minute route with settlement, exterior climb, complete multi-storey complex, puzzle, combat, cinematics, survivor, shortcut and return through changed terrain. No placeholder on this route. |
| Alpha | Entire campaign playable from new game through credits. All mandatory routes and optional objectives implemented. Checkpoints survive unload and restart. |
| Beta | Content locked. Replace unapproved placeholders. Pass controller-only runs, save migration, collision sweeps, accessibility checks, target-device profiling and blind playtime testing. |
| Release candidate | Clean native builds on both systems. Three consecutive complete runs per platform without blocker, crash or save corruption. Zero known progression blockers. Verify distribution assets, credits and licences. |
