# South Anchorage art sources

Start from the three Blender 4.3 scenes below. Run from the repository root. These exports only read the saved meshes. They do not rebuild the buildings from a script.

```sh
blender -b art/camp/Expedition.blend --python-exit-code 1 -P art/camp/export.py
blender -b art/divide/Anchorage.blend --python-exit-code 1 -P art/camp/stations.py
blender -b art/divide/Anchorage.blend --python-exit-code 1 -P art/camp/bake.py
blender -b art/divide/Stations.blend --python-exit-code 1 -P art/camp/stations.py
cmake --build build --target refresh_assets
```

The character scene shows the thermal base, operator and warden. Reveal the other meshes in the Outliner. Hide overlapping layers while editing. The offset between the three figures is for inspection. Character exports use mesh-local bind positions, so apply mesh edits in Edit Mode. Preserve the object names, atlas UV islands, 22 named joints and rest transforms. Apply geometry modifiers before publishing and keep the armature modifier. Normalize weights to one to four influences per vertex. The selected weight with greatest influence drives hit regions. Mixed triangles are skinned on the CPU before submission. The JSON files define the slot order and bind transforms. The exporter checks every mesh against the 2,000 triangle ceiling for Mira and equipment (1,500 for other actors).

The 1,479–1,480 triangle expedition figures include their outfits. Independent handheld props, dynamic hair and game effects are outside these mesh counts. The first migration welded and reduced the earlier bind meshes in Blender and assigned transition weights. The saved scenes are the source for subsequent edits. Older C++ mesh compilers generate an incompatible layout.

The station exporter publishes the Lower basin, Rescue shutter, Upper drive, Carrier and intake collections. Edit matching collision bounds in assets/divide/anchorage.txt, apron.txt and hulls.txt when moving solid structures. The freight file uses centre X, centre Z, width, depth, height and material in upper terminal space. Fine details such as lamps have no separate collision.

Run `python3 art/camp/materials.py` with NumPy and Pillow to bake the 512-square field sheets and 128-square thermal swatch. Tile 254 uses the top strip for clinic enamel. Tile 255 uses the bottom strip for rock. Height slopes supply normal detail and a multiscale horizon sample supplies local occlusion. The ORM channels store occlusion, roughness and metalness. These maps describe the surface, not indirect light between buildings. The thermal swatch replaces fabric slot 15 at load.

For review start a new game, enter Medical 01, cross the yard to Hoist 02, reach the operator and ride the carrier. Approach the freight from both sides and watch the guard pass the open intake door. The automated capture places the camera at landmarks and cannot substitute for a manual traversal or frame-time measurement.

The clinic uses a 64 × 96 × 32 single-channel irradiance volume with 25 cm spacing. Rebuild clinic.light after moving obstructions or fixtures. If you move a lamp, move the matching light sample in bake.py. Samples use the Lower basin collection and are stored in station coordinates, so the same field lights vehicles, props and the player. The volume contains static visibility and falloff. Moving objects receive light without casting new baked shadows.

The campaign check records mira-profile.png in the build folder using the in-game wardrobe renderer. Check the eye line, chin, hair part and shoulder seams there, then test headwear on the gear screen. The permanent mesh contains the face, scalp, neck and hands. Clothing, headwear and the simulated ponytail are separate.

### Smooth character shading

The Mira loader requires a unit-length NORMAL for each position. Export smooth vertex normals across UV seams using export.py. The game rotates them with all active joint influences, clips them at the near plane and interpolates them in perspective before evaluating light. The animated ponytail shares a ring between successive sections and uses radial normals. Its triangles are separate from the GLB budget.

After editing the dense studies, bake face and fringe occlusion with `blender -b art/camp/Expedition.blend -P art/camp/portrait_ao.py`. Run `python3 art/camp/portrait.py` to rebuild the 384 × 256 face sheet. The six swatches occupy tiles 26 through 31. They replace the old fabric lookups on the head and neck, leaving clothing UVs and saved outfit IDs intact. The skin tint follows the projected UVs on the face, so check the brow and cheeks after any UV changes. Check both gear.png and mira-profile.png after editing. The gear view averages four subpixel samples and the gameplay view renders once.

## South Lodge

In Anchorage.blend the east wing occupies station X 10–29 and Z 14–34. Blender uses negative Y for station Z. The ground floor has a through route from the rental hall to the service exit facing the lower cable dock. The west ramp rises four metres over twelve metres and turns onto the landing at Z 30. Enter the mess from the landing and pass between the wind screens to reach the radio terrace.

Keep assets/divide/lodge.txt synchronized with wall, rail and furniture edits. Each row is a solid lower XYZ and upper XYZ in station metres. The deck and ramp walking surfaces are in divide::floorAt. The four use points are in game/anchorage.hpp. Moving a fixture requires updating bake.py and rebaking both station light volumes. The east volume samples three points per metre from local (9, .045, 8). It stores direct fixture visibility and approximate sky fill.

The exchange test walks up the ramp, checks the four use points and records the lodge views. For manual review, follow the path east of the mast after leaving the winch, enter the rental hall and collect the boots, then take the outside ramp to the stove and radio. Return through the plant room toward the cable dock.

## Base Camp geology

Edit the seven separate rock formations in the Valley walls collection of Anchorage.blend. The station exporter writes this collection to crags.glb. Coordinates are relative to the village survey anchor. Keep vertices inside local X (-80, 80) and station Z (-60, 50). Leave the lower edge buried in the snow apron. The rock UVs follow the tilted bedding planes. Rebuild the paired field strips with `python3 art/camp/materials.py` from the project root.

The renderer culls each formation by its own bounds. Collision uses the same triangles in four-metre spatial bins and takes the highest surface above the DEM. This supports stepped cliffs and overlapping talus but cannot represent walkable tunnels below the rocks. Use the interior collision system for those. The small crags mesh stays resident for terrain queries.

Review west-ridge.png from the approach and terrace.png from behind the roof relay. Check the transition from rock to the distant snowfield, then walk the ramp and confirm the roof bracing clears the player.

## Field equipment

The expedition uses five rows of twelve wearables. Keep these rows in order in
`Expedition.blend` and the export template. Mesh 0 is the body. Mesh 1 through
60 correspond to icon 0 through 59 and the names in `wardrobe.hpp`. The rescue case
display uses the same skinned piece in a scaled bind pose. The renderer finds
the lowest vertex for tray placement. Trousers lie horizontally on case trays.
The six indoor lockers use the separate Locker garments collection. Enable
it in the Blender outliner to edit the hanging shapes. The exporter appends
Locker_Jacket_0 through 11 at mesh indices 76–87 and Locker_Trousers_0
through 11 at 88–99. The engine selects these by mesh index. The GLB scene
does not instantiate these variants on the player. Export the GLB and
update the executable together.

The five starter pieces and the rental boots and shades account for seven
pieces. The remaining 53 are distributed across six indoor lockers and three rescue cases. Each rescued
party, unlocked upper cache and restored relay unlocks a cabinet. All eleven cabinets are solid before unlocking. The operator
and the refuge guide expose supplies only. Use interact to open a locker, then take the contents one at a time. Crouch and interact to close a partly stocked locker. Door state uses bits 7, 19 through 26, 30 and 31 of the saved cabinet field. Take provisions first, then interact
again for each displayed garment. Leave pieces unclaimed to collect on a later
visit. Ownership determines the next visible garment, including on older saves.
The provisions use bits 8 through 18 of the saved cabinet field. A pickup in
progress is transient. Loading a checkpoint discards any unfinished reach.

After exporting Mira, rebuild the game and refresh the build assets. Run
`./phreak --icons` inside the build directory and copy the numbered gear PNGs
0 through 59 from its assets/icons directory to the source assets/icons.
Keep each player piece at or below 2,000 triangles with unit normals and normalized joint
weights. The campaign test exercises every field case and records
`depot-reach.png`.

### Wardrobe fit checks

In Gear, move the left stick horizontally to rotate the preview continuously. The D-pad selects items and R rotates by a quarter turn on keyboard.

Run `EVEREST_FIT_CHECK=1 ctest --test-dir build -R exchange` after refreshing assets. The campaign test writes `fit-0-0.png` through `fit-12-3.png` in its working directory. The first number is the base outfit (0) or the matching set of five items (1–12). The second is the quarter turn. Inspect the inseam, waistband, zipper, cuffs and headwear from all sides. Mixed outfits and moving poses still need playtesting.

Keep the main leg and pelvis surface connected in Blender. The exporter walks from the waist to both ankles and rejects open internal seams or inconsistent winding. Separate details such as pockets can remain disconnected.

### Boot and locker checks

Each boot uses two joints on its own side. Weight the sole to Foot and blend the cuff toward Leg above the ankle. Keep the toe rigid so it follows the animated foot pitch. In Gear, previewTime controls the breathing and weight shift independently of the turntable angle.

In the expedition, open the depot door, point at an item and use it to stow just that item. Crouch and use to close a stocked locker. The six kit slot positions are fixed even after collecting gear. The campaign test saves locker-stock.png before the first pickup and exercises reverse collection order in subsequent depots.

### Mira fitting and verification

The visible character uses the original 22-joint bind space. The head and neck occupy mesh 0. Hair and hands are separate meshes 100 and 101, appended so equipment, NPC, and hanging garment indices stay stable. Keep hair on swatch 13 for headwear masking. The eyes use swatches 8 and 11 and the lash line uses swatch 0. The blink deforms these in bind space before posing. The upper body has a continuous shoulder opening with a shared sleeve loop. Preserve the clavicle, chest and upper arm weight transitions when editing that junction.

The hidden **Mira - surface studies** collection stores dense subdivision studies for editing and comparison. They are excluded from the GLB. These are derived from the fitted cages. The face sheet uses the study occlusion bake. The garment surface maps use textile height fields. Run `python3 art/camp/equipment.py` to bake the trouser and eyewear maps. After exporting and refreshing assets, run `(cd build && ./phreak --icons)` and review the icons before promoting them to assets/icons.

The fit check also writes portrait-0.png through portrait-4.png for profile, three-quarter and frontal inspection. Inspect the fringe against the hood, the cuff against the hands, and the sleeve seam at the shoulder. The 13 outfit rows exercise the base and matching sets. Mixed outfit combinations need separate review.

### Optics, exposure and face fit

The S5 Longshot uses 4× magnification and the C24 reflex sight uses 2×. Hold left Control or the left trigger. The trail radar rotates with the camera. White points forward, gold marks the current objective (clamped to the rim), cyan marks supply lockers, a cross marks a rescue camp and red marks visible guards. The terrain background uses the same elevation survey as the distant mountain.

The cracked-glass overlay uses four 512 × 288 RGBA quadrants in reading order, `assets/divide/glass-0.png` through `glass-3.png`. Fractures extend inwards with exposure. Compare `rime-light.png`, `rime-medium.png` and `frozen-pass.png` at 29%, 57% and 94% exposure. Review `hud-0.png` through `hud-3.png`, `sight-carbine.png` and `sight-rifle.png` after running the campaign test. Use EVEREST_FIT_CHECK=1 for the additional hat-0 through hat-12 portraits. The eyelid reference plane now sits at 1.641 metres in the bind pose. Inspect eye alignment through both lens openings before editing the brow or bridge.

### Expedition crew
The hidden Expedition crew portraits collection holds eleven skinned heads. Meshes 102–112 follow the order in game/voices.hpp and export.py. Keep the same armature, portrait UVs and face materials as Mira. Use the normal Expedition export command above. In the campaign test inspect crew-0.png through crew-10.png and operator-talk.png.

Each cast entry defines a field role, equipment, pitch and three lines. The first two lines depend on mission state. After assistance the third line alternates with the second on repeat visits. Visit counters reset on load. The temporary voice is the speech branch in engine/audio/mixer.hpp. The timed reveal and voice triggers are in game/ui/interface.hpp.

### Divide wardrobe and crew

Expedition.blend contains the four additional skinned outfits. Keep the Summit
objects in export.py order. The accessories occupy 114–117, the parka ruff 118
and the four fitted coats 119–122. The crew head object called Crew Tenzin
retains its original export ID for Baba Anand. The crew reuse the expedition
skeleton, trousers and boots.

The 512 px alpine.png atlas carries the outerwear panels. In textiles.png,
tiles 0–9 correspond to Head_2 through Head_11. The last six tiles supply
silver hair, dark locks, golden hair and fur, woven vest, glass and charcoal.
The three complexion tiles in divide/crew-skin.png use the face UV layout.
After exporting and refreshing assets, run phreak --icons from the build
directory and copy the changed icons into the source assets/icons folder.
