# Mountain station kit

Open Stations.blend in Blender 4.3 and enable one station collection at a time in the Outliner. All three use the same local origin on the lower landing. Blender +Z is up and -Y points uphill. Units are metres.

For manual revisions select the lining, trusses and equipment of one station and export selected objects as GLB with +Y up, UVs and materials. Keep the material names `atlas_<tile>_<brightness percent>`. Blender colours are workbench previews. The game resolves those names against its existing texture atlas. Keep moving gates out of the static export.

| Collection | Asset under assets/divide | Landmark |
|---|---|---|
| intake | intake.glb | Four pitched intake fans |
| exchange | exchange.glb | Suspended tram under arched ribs |
| array | array.glb | Three parabolic dishes |

Each row of hulls.txt contains the zero-based site, minimum XYZ and maximum XYZ in game coordinates, tile, brightness multiplier and gate flag. Zero means static. Update these independent collision bounds when changing a walkable space. Overhead detailing has no individual collision. Interior grades still come from the terrain solver.

To recreate the initial kit from the collision layout run the following in the repository root. This overwrites the Blender project and the three GLBs including any manual changes.

```sh
blender -b -t 4 --python-exit-code 1 -P art/divide/export.py
```

The renderer requests a station inside 300 m, waits for a missing asset inside 150 m and tests the station bounds against the frustum. Each station is one streaming unit. Fast travel can stall on the first frame. The legacy campaign uses its earlier rendering path.
