# Building and surfacing Future Everest

## Level geometry

The campaign still uses the survey in `polar.hpp` and `sectors.inc` for the route, objectives and save IDs. Each pair of stations defines the edges of a floor. The renderer sweeps the eleven-point section in `game/envelope.hpp` along these edges. The section carries the plinth, recessed wall, fascia, sloping soffit, outer wall and roof return. Outdoor portals use the same opening coordinates as collision. Lobby, pool and gallery openings are handled in their respective area modules.

`game/fabrication.hpp` builds closed decks, sloping ramps and bevelled equipment cases. The ramp surface varies linearly along the span. Use the same endpoints for the render mesh and the walking surface. The narrow bands on ramps and escalators are visual only. The cinema seating tiers are raised banks beside level aisles.

### Architectural kits

The runtime reads static architectural groups from `assets/kits/<level>-<part>.glb` on first use. The receiving deck and freight bay use ID 0. IDs 1 through 9 follow the survey. The ice cave uses 8-cascade. The five side atriums use their own surveyed perimeter and a separate gallery mesh. High Street splits the two shop rows, clerestory, promenade, side galleries, cinema, east ring, pump room and natatorium. Moving equipment, water, actors and interactive props still draw through their area modules. Some rooms, outdoor terrain and props remain procedural.

Each file uses one triangle primitive in campaign metres, Y up. Apply transforms before export. Supply POSITION, TEXCOORD_0 and the custom float3 attribute _SURFACE (material tile ID, light gain, occlusion multiplier). Keep these three values constant per triangle. UVs repeat inside a tile. Textures are resolved by the engine, so generic GLB viewers show bare geometry. The loader accepts indexed and unindexed triangles. Missing or incompatible files fall back to the C++ builder and print the path to stderr.

Edit the C++ survey or the relevant area builder to change a footprint. Movement, door, lift and AI collision come from the area's gameplay code. The renderer uses the loaded triangles for third-person obstruction. An externally changed wall does not update the movement map automatically. Keep the gameplay and visual endpoints in sync. The pool's continuous incline rises four metres over eight metres and shares the deck height endpoints. Both rendering and collision read the same column stations.

To regenerate the default kits, run the following after building. The bake samples triangle surfaces on a 25 cm occupancy grid, estimates local occlusion within each group, writes the mesh and reads it back with cgltf. It replaces files in the build directory. Preserve custom edits before copying regenerated files into the repository.

```sh
./build/phreak --bake-kits
cp -R build/assets/kits/. assets/kits/
```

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
* `assets/trim.png` is a 512 by 512 sheet. Four horizontal strips map to IDs 156 through 159 in order of brass, mosaic, ventilation grille and enamel. The CPU uses the original rows. The native atlas samples each row into one 128 by 128 cell.
* The pool pass clips opaque triangles to the 13.93 m plane, mirrors world coordinates and rasterizes into a separate 200 by 113 depth and colour buffer before main frustum rejection. It uses the shared texture atlas, simplified lighting and a fallback colour for unpacked materials. It skips glass and water. Reflections apply to horizontal water at this elevation in the aquatic area. Objects omitted by area streaming cannot reflect. The surface shader adds ripple displacement and increases reflection at grazing angles.

## Measuring the 30 FPS target

Set `EVEREST_PROFILE30=1` before launching. On macOS use `EVEREST_PROFILE30=1 ./build/phreak`. In Windows PowerShell use `$env:EVEREST_PROFILE30='1'` then launch the built executable. Verify the active backend with F3. The SDL log reports median, p95, p99, worst frame interval and the count over 33.33 ms for each 300 consecutive gameplay frames. It resets when switching areas or leaving gameplay. This measures present-to-present cadence, including simulation and synchronization. Use Metal System Trace or PIX to isolate GPU costs.

Profile the same save, resolution and sync mode for at least three windows each at the plaza escalator overlooking the fountain, the deep pool facing the slides and the High Street rupture. Record hardware and driver versions. Headless render packet tests cannot establish native frame rate.

The following commands regenerate the **default** surface and terrain data from the repository root. They overwrite any custom files at those paths.

```sh
c++ -std=c++20 -I. tools/surfaces.cpp -o build/surfaces && ./build/surfaces
c++ -std=c++20 tools/relief.cpp -o build/relief && ./build/relief
cmake --build build --target refresh_assets
```

### Visibility, level of detail and native shadows

The GLB loader caches consecutive groups of up to 48 triangles with bounding spheres. Groups outside the camera frustum skip transformation. When the pool mirror is active both views need the source geometry, so camera-only rejection is disabled. The targeting pass keeps the original triangles for third-person obstruction tests.

The loader recognises closed pipe rings from the C++ exporter using their topology and trim IDs 112–115. It builds a six-sided variant from each twelve-sided source. The renderer switches when the nearest point of the bounding sphere is farther than nine metres and the projected radius is under 2.8 internal pixels. Large pipes, close railings and unrecognised geometry keep their original shapes.

The CPU clears a grid of 8×8 pixel tiles at each frame. An opaque triangle must cover an entire tile to establish its depth bound. Later triangles can be rejected only when their nearest point lies behind every overlapping bound. A separate depth pass per band limits shading to surfaces that can still contribute. The visibility mask still controls native submission and protects UI and effects.

Metal and Direct3D use a four-word per-pixel record (primitive, gain, opaque inverse depth, shadow eligibility). The fragment shaders trace toward the active lamp, muzzle flash or nearby projectile and filter a 3×3 neighbourhood at the first blocker. High Street retains CPU lighting because water composites against the opaque image. The headless render check validates the packet contract and does not measure GPU execution.

Static groups now include the receiving hall, customs conveyor structure, transfer cabins, annex and office interiors, service loops, inspection walks, workbenches, casework, containment plumbing and the conservatory. Dynamic components such as shutters, indicator lights, tank contents, belt cargo and water motion remain separate. These meshes preserve the existing surveys and traversal. A generated kit can be replaced individually using the attribute contract above.

## Everest elevation and ice climbs

The remote range is an elevation field, separate from the collision surfaces of
the campaign. Each outdoor district has a staged camera origin and elevation on
the south approach. The native renderer reads 1024 × 1024 unsigned little-endian
quarter-metre heights from assets/khumbu.r16. The spacing is approximately
33.75 m (34.56 km across). This is a stylised view, not a navigation survey.

Source: Mapzen [Terrain Tiles on AWS](https://registry.opendata.aws/terrain-tiles/),
[upstream elevation credits](https://github.com/tilezen/joerd/blob/master/docs/attribution.md),
including NASA SRTM. Terrarium zoom 12, x 3035–3038, y 1714–1717.
Tile URL pattern https://s3.amazonaws.com/elevation-tiles-prod/terrarium/12/{x}/{y}.png.
Arrange north up and decode RGB as 256R + G + B/256 − 32768 metres.

The separate authoring archive includes the source tiles and 16 editable
Terrain3D regions. Install TokisanGames/Terrain3D 1.1.0-stable under
addons/terrain_3d in the archive's Godot 4.7 project. Set region size 256,
vertex spacing 33.75 and data directory res://regions on a Terrain3D node.
To regenerate from the original tiles, run godot --headless -s bake.gd
after importing the extension. This overwrites edits. For edited regions export
the layered height image as raw little-endian RF floats instead. From the game
repo, run the following to apply summit correction and pack the result.

    c++ -std=c++20 tools/summit.cpp -o /tmp/summit
    /tmp/summit /path/to/everest.raw assets/khumbu.r16

The original peak at (516,529) samples 8753 m. A local Gaussian correction
targets 8848.86 m before quantization. Neither Godot nor the addon ships in
the native game.

For playable climbs, approach the marked right wall at level/Z pairs
1/13, 5/26, 6/51 and 3/90. Use interact and hold forward to ascend, strafe to
traverse or back down to release. The exchange test exercises all four mantles.

## New game – Everest valley

A new game starts outside the Base Camp lodge. Use the green terminal in each
building with E or the controller's interact button. The map shows the valley,
your heading, equipment and next objective. Coordinates use metres relative
to the original dock floor at 5,520 m.

| Destination | Centre (x, z) | Action |
|---|---|---|
| Base Camp | −384, −176 | Take crampons, then head east |
| Freight Terminal | 0, −176 | Take climbing axes and power the western cable |
| Khumbu Icefall | 384, −176 | Start the relay and unlock the eastern cable and Bay 07 |
| Freight dock | 0, −21 | Continue the original campaign through the gate |
| Summit | 10240, −176 | Send the signal and return to the lab station |

The marked route east crosses an avalanche chute. Clear it or wait below it.
At the crevasse head north to z −122 or south to z −215. Both crossings
lead to the face around x 298. Interact and hold forward to climb. The
three climbers follow the northern crossing. The cable stops are 12 m south
of each building. At Freight face west for Base Camp or east for the lab.
To continue the campaign, head north from Freight after powering the relay.

An optional summit route continues east of the lab. The route bends through
the valley and includes shelters every 640 m. The central ice steps can be
climbed with axes or bypassed on their outer shoulders. Reach the summit
to send the signal. The first three regions and dock entrance are continuous.
Later district interiors still run in their original local coordinates. Their
four trusses transfer to the shared mountain at uplink shelters. Interact at
a shelter radio or the lab cable stop to return to the entry district.

### Terrain and persistence

The engine keeps the 2 MiB elevation source resident. It builds 32 m terrain
tiles around the camera, retains recently visible tiles for six frames, and
uses 1, 2 and 4 m mesh spacing with skirts at tile boundaries. Movement
samples the same continuous height function independently of render LOD.
The terrain is graded for gameplay, with a variable valley floor and a
bounded playable region around the route. Snow tracks are a bounded cache.

PHRR checkpoints append equipment, line unlocks, car positions, expedition
progress, avalanche state and the remote visit flag. Earlier checkpoints
retain their campaign location and legacy route access. Use a fresh game
for the new opening. The lower mountain GLBs are baked from the three
designs in game/range_draw.hpp using the existing kit pipeline. Run
`./build/phreak --bake-kits valley` and copy 0-base-lodge.glb,
0-freight-shed.glb, 0-ice-lab.glb and 0-apron.glb from build/assets/kits
to assets/kits when editing their source geometry.

## Legacy checkpoint routes

At a trailhead, mantle the frozen face and follow the raised truss east.
The shelter at the far end is camp zero. Follow the striped poles uphill.
The four approaches reuse the same south ridge data, each registered to the
current district. They do not change the campaign's story gates.

| District | Start elevation | Survey length from camp zero |
|---|---:|---:|
| Plaza Underpass | 5,670 m plus local relief | 10.24 km |
| High Street | 6,100 m plus local relief | 8.64 km |
| Echo Weather | 6,290 m plus local relief | 8.00 km |
| Skyline Pirate TV | 6,710 m plus local relief | 7.04 km |

Open the map on the mountain for a profile of the current 320 m leg.
East leads to the summit. West leads back to the district. The two
crossings reconnect on the far side of each crevasse. Use interact on the
central ice wall, then climb and mantle, or traverse the outer snow ramp.
When a slab breaks, leave the red band or wait below it until the slide passes.
A fall into a crevasse costs 24 health and returns you to the previous camp.

Walk through the lit doorway to thaw. Use the green radio to warm up, recover
up to 30 health and save. At camp zero, every fifth camp and the summit, the
side doorway leads to a separate instrument room below the radome.
The summit radio sends a signal and returns you to the original ledge with
one magazine of spare ammunition. The expedition is optional.

### Implementation limits

The playable corridor is 52 m wide. The source field provides the distant
mountains, flanks and 26% of the normalized station elevation profile.
The remainder grades the trail for traversal. Snow displacement is visual
above the collision floor. Crossings, shelters and cliffs reuse parametric
kits. Avalanches are timed hazards with a moving damage front, not fluid
simulations. The districts remain separate local coordinate systems.

The route logic lives in game/expedition.hpp, the visible structures in
game/refuges.hpp and the interaction and hazard logic in actions.hpp.
Run the exchange test for approach, axe, shelter, summit and hazard checks.

### Deformable mountain snow

The terrain mesh is the firm bed under a loose snow layer. Exposed mountain ground carries roughly 25–70 cm of powder depending on location. A swept contact writes signed height changes to a 6.25 cm lattice independently of the footstep cadence. Boot compression and tread normals add detail within the path. Previously compacted ground offers less resistance than fresh powder. This is a deformable heightfield, with a local mass model for boot contacts. The side banks are an approximation, not a particle simulation of the entire mountain.

The cache holds 512 one-metre tiles. Fine displacement fades from eight to eleven metres around the camera. Weather gradually fills tracks. Checkpoints preserve the current furrows in an optional SN01 trailer after the room data. Each metre uses 289 signed displacement samples encoded as bytes plus its coordinates. Fine tread normals are transient. Evicted tiles are lost. Run the exchange test to capture powder-walk.png, snow-track.png and snow-bank.png in the build directory. The test walks using the movement controller and checks for a continuous depression, raised edges and undisturbed snow beyond the path.

### Expedition movement and weather

Keep sprint and forward held when landing at moderate speed on a clear, nearly level stretch to roll. The character needs two metres of clearance and takes half the usual damage. Aiming, carrying cargo or crouching prevents the roll. Very high falls still do full damage. Back away over a ledge while facing it to attempt a catch. Move sideways to shimmy and press jump to mantle.

The controller drives ordinary gait from distance travelled. Mantles use timed vertical and horizontal curves. Rolls use a programmed velocity curve and skeletal tuck. These actions do not extract root motion from authored animation clips. The camera retracts immediately at obstructions and eases back out. Grip framing and landing compression have independent smoothing.

Snow builds on exposed surfaces of the avatar and melts in shelter. The two avalanche chutes accumulate collision ridges as the debris settles. The completed avalanche flags reproduce those ridges when revisiting the area. The low crossings are outside the central debris tongue.
