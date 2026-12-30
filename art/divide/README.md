# Mountain station kit

Open Stations.blend in Blender 4.3 and enable one station collection at a time in the Outliner. All three use the same local origin on the lower landing. Blender +Z is up and -Y points uphill. Units are metres.

For manual revisions select all mesh objects in one station collection and export selected objects as GLB with +Y up, UVs and materials. Keep the material names `atlas_<tile>_<brightness percent>`. Blender colours are workbench previews. The game resolves those names against its existing texture atlas. Keep moving gates out of the static export.

| Collection | Asset under assets/divide | Landmark |
|---|---|---|
| intake | intake.glb | Four pitched intake fans |
| exchange | exchange.glb | Tram siding and paired brake sheaves |
| array | array.glb | Three parabolic dishes |

Each row of hulls.txt contains the zero-based site, minimum XYZ and maximum XYZ in game coordinates, tile, brightness multiplier and gate flag. Zero means static. Update these independent collision bounds when changing a walkable space. Overhead detailing has no individual collision. The Blender export writes floors.txt in site, Z, X order. Its metre samples drive the collision triangles with the same diagonal as the visible foundation. Edit sections in plans.py, upper walks in landings.txt and terrain grades in export.py before regenerating.

To recreate the kit from these source files run the following in the repository root. This overwrites the Blender project and the three GLBs including any manual changes.

```sh
blender -b -t 4 --python-exit-code 1 -P art/divide/export.py
```

The renderer requests a station inside 300 m, waits for a missing asset inside 150 m and tests the station bounds against the frustum. Each station is one streaming unit. Fast travel can stall on the first frame. The legacy campaign uses its earlier rendering path.

## Rescue routes

The service ladder in each entry hall connects the floor to the suspended walk 11.5 m above it. Face uphill from the entrance. Look left at Talus, right at Cirque, and left at North Array. Use interact and move up. Jump the missing span with a running start, then search the lit console on the far side for a wearable in each category and a ration. The upper objective unlocks the relay controls. Drop from the far side onto the lower floor and interact at the exit desk. Each locker saves its own collection flag.

Tile 5 in the station hull file designates decks that can be walked on and passed beneath. Keep landing coordinates in game/divide.hpp in sync with the Blender export. Cable stays and ladder rungs are decorative around the actual traversal path.
