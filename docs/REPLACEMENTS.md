# Future Everest production handoff

The source of truth is the repository's assets directory. Keep names and case. Commit source assets, then run the following command after edits. The running game reads the copy beside its executable at launch.

```sh
cmake --build build --config Release --target refresh_assets
```

The previous PHREAK executable name and save folder remain for compatibility. Back up your checkpoint before starting a new game. Existing saves retain their equipped outfit.

## Opening and ending

The supplied eight-second animated title cards are temporary. New Game plays opening.mp4. The rooftop transmission plays ending.mp4 before the variable results screen. Extras replays the opening. Skip with Return, Space, Escape, controller Start or the south face button. Keep the ending neutral about the survivors so that each results screen makes sense.

For a finished film with sound, install FFmpeg with libx264 on the **authoring machine**. The player itself needs no FFmpeg installation. From the repository root, use these commands with your own source paths.

```sh
cmake -DSLOT=opening -DINPUT="/path/to/arrival.mp4" -DAUDIO=ON -P tools/import-film.cmake
cmake -DSLOT=ending -DINPUT="/path/to/transmission.mp4" -DAUDIO=ON -P tools/import-film.cmake
cmake --build build --config Release --target refresh_assets
```

Direct replacements must be 800×450, 24 fps, H.264 Baseline, 8-bit 4:2:0, ordinary nonfragmented MP4 with four-byte NAL lengths and a single SPS/PPS pair. Use short trusted local films below 2 GB with samples below 8 MB. The engine ignores embedded audio. Optional opening.wav and ending.wav beside the movies use 44.1 kHz stereo signed 16-bit PCM. Keep their duration matched. WAVs load into memory. Without a WAV the existing score continues. After removing a WAV also remove its runtime copy. The loader logs and skips missing or unsupported video. Only first-frame decoding is covered in automated checks. Check lip sync and skip behavior on hardware. Review H.264 distribution licensing before shipping.

## Replacement checklist

| Priority | Source asset | Current state and delivery spec |
|---|---|---|
|1|assets/mira.glb and alpine.png|Procedural blonde heroine and thermal set. Commission the final face, hair, shoulder and hip silhouettes, hands and garment seams. Paint the 256×256 RGB atlas on the existing UVs.|
|1|assets/warden.glb and patrol.png|Shared rigid character rig. Replace the model using the current pivots, mesh 0, primitive 0, 22 joints and 256×256 patrol sheet. Check headshots and ragdoll placement.|
|1|assets/glove.glb|First-person 17-joint hand, first mesh and primitive, expanded unindexed triangles. Preserve the finger order and equipment UV layout. Test hacking before approval.|
|1|assets/motion.txt|Live procedural animation tuning. First six numbers set stroke and flutter rates, ladder phase per metre, recoil angle, setback and muzzle rise. Next nine values are evenly spaced reload weights from 0 to 1 with zero endpoints.|
|1|assets/movies/opening.mp4 and ending.mp4|Replace cards with original cinematics, captions and final audio as above.|
|2|assets/everest.png, summit.png, mira.png, icefont.png|Title art includes the logo, no buttons. Use 16:9. Interior background is 800×450, portrait 384×384 and font 576×288. The portrait is static key art.|
|2|assets/icons/0.png through 65.png|96×96 RGBA. Five groups of 12 gear icons, three weapons and three consumables. Run phreak --icons to render the 60 gear icons in the runtime folder. Copy finished icons back to source.|
|2|assets/mall.png, plaza.png, court.png, reels.png, people.png|Keep each 4×4 grid and tile order. Sheets at least 512×512 are resampled at load. Check all signs at actual player distance.|
|2|assets/title.wav, trail.wav, danger.wav|Menu, exploration and tension loops. Supply original or cleared 44.1 kHz mono signed 16-bit PCM with at least two seconds per track and clean loop points.|
|2|assets/soles.wav, snowstep.wav|Five consecutive equal footstep slices per file, exactly 88,200 mono frames.|
|2|assets/seal.wav, natatorium.wav, splash.wav, shatter.wav, crack.wav, thaw.wav|Replace with the same mono PCM format and more than 22,050 frames. Check environmental transitions on headphones and speakers.|

### Character export

Keep the skeleton and mesh order of the included T-pose template. Mira uses mesh 0 for permanent geometry, 1–12 headwear, 13–24 tops, 25–36 bottoms, 37–48 boots, 49–60 packs and 61–63 thermal top, tights and socks. Mesh names alone do not determine slots. Use one triangle primitive per mesh with POSITION, TEXCOORD_0 and JOINTS_0. Keep UVs inside the atlas with padding. Mira accepts indexed and expanded triangles. Bind each vertex rigidly to one joint. The first joint index is authoritative. Bake transforms before export. The shared pivots come from warden.glb. Keep the template's metre scale, Y up and +Z forward. Test all slots and both cameras. The offline generator tools/alpine.cpp overwrites the source model and sheet if run from the repo root.

### Work that still needs engineering

A generic animated GLB cannot replace the procedural solver. Authoring motion-capture clips would also require a clip importer, retargeting, event markers and blending. Until then, the working placeholders live under engine/animation. Body poses and reloads use actors.hpp, foot placement and reaches use limbs.hpp and finger animation uses gloves.hpp. Weapon geometry, muzzle flashes, impact particles, ponytail strands and much of the scenery are generated by code. Replacing those with artist-authored meshes or effects needs additional runtime integration. Spoken dialogue, multilingual subtitles and final cinematic direction remain production work.

## Campaign acceptance

The ten playable districts and Black Ice are a prototype. The optional Return Line adds transmission puzzles and district replies. No completed playtime study exists. A production target of 20 chapters at 36–45 minutes of first-play critical-path content each yields 12–15 hours. Do not count retries, menu time, completionist collecting or repeated travel toward that target.

1. Finish Receiving Bay first. Budget 6 minutes for arrival and exploration, 10 for freight traversal and power routing, 10 for a branching fight and rescue, 8 for the turbine and lift route, and 4 for the tram reveal. Record actual times with first-time players.
2. Commission a modular environment kit with metre-scale collision proxies, sight lines between floors and distinct lighting for each district. Build the next chapters from docs/MASTER_PLAN.md only after one complete chapter passes review.
3. Give each chapter a new spatial problem, a change to a previously visited route and a quiet recovery beat. Tie optional rescues to the broadcast. Record checkpoint time, deaths, missed prompts and dead ends in blind playtests.
4. Budget dedicated art, animation, audio, writing and QA time. Obtain distribution rights and credits for all commissioned work. Test a fresh install, migrated saves, controller reconnects, captions, audio levels, frame pacing, memory and a complete uninterrupted native run on representative Windows and Mac systems.
