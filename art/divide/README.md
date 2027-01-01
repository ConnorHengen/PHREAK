# Mountain station kit

For the current clinic, carrier, intake, tram exchange and summit array use [the saved Blender scenes](../camp/README.md). The legacy generation commands below overwrite the edited scenes and omit the signs and extraction assembly.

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

## Exterior operations

Run `blender -b -t 4 --python-exit-code 1 -P art/divide/expedition.py` from the repository root to regenerate Expedition.blend and the icefall, span, refuge and col GLBs. The script uses the mesh and atlas helpers from export.py. The four assets have local origins on the snow surface. The span shares the icefall origin and becomes walkable when deployed. Gameplay locations and hulls are in game/divide.hpp.

| After | First action | Second action |
|---|---|---|
| Talus | Deploy the span from the near bank | Retrieve the flight log across the icefall |
| Cirque | Restore heat inside the shelter | Check on the survivor by the east terminal |
| North Array | Connect power beside the antenna | Align the dish from the opposite side |

Every action saves progress in ascent flags 9–14. Earlier saves with completed relays will direct the player to any outstanding field operations. The end broadcast requires all six. The antenna and shelter use static props. Interacting with them changes objectives and game state without moving their meshes.

## Rescue camps

Run `blender -b -t 4 --python-exit-code 1 -P art/divide/bivouac.py` from the project root to export Bivouac.blend and bivouac.glb. Three locations share this two-tent kit. Approach the space between the tents, then interact to radio for extraction. Red field-map marks turn cyan after contact. Each call records two climbers, gives two rations, unlocks a pack and saves. These rescues are optional. The climbers disappear when extracted without a helicopter animation.

## Terrain continuity

Fine edge vertices interpolate between the adjacent coarse patch's shared samples, including snow displacement. A four-metre elevation cache uses the same terrain function to connect the streamed patches with the distant survey backdrop. The cache is built after loading station grades. It does not supply collision. Test the icefall and refuge on both GPU backends after changes to the streaming radius or backdrop projection.

## Crown repeater

Run `blender -b -t 4 --python-exit-code 1 -P art/divide/crown.py` to rebuild Crown.blend, crown.glb and crown.txt. The text file stores yard collision as centre X/Z, width, depth, height and material. Deck, hatch, rack and desk clearance are defined in game/divide.hpp.

Once the relays and field operations are complete, the summit team activates inside 85 metres. The player can defeat security or isolate both circuits at the west and east transformers. Each isolation saves the game. Remaining guards are still hostile after a bypass. Use the ladder on the south face and interact at the upper transmitter. A final report records the rescue outcome.

The campaign test checks both completion predicates by manipulating guard health and circuit flags. It also simulates climbing to the transmitter. It does not measure playtime, combat balance or frame rate.


## Saved patrols and combat cover

The four simulated guards belong to the active region. Stations, Crown, icefall and South Col retain separate guard records in PHRS checkpoints. Returning to a region restores health, patrol endpoints, injury and death poses, alarm, shield damage, unclaimed money and the collected weapon mask. A wider exit radius prevents repeated swaps along the streaming boundary. The icefall patrol deploys after the span opens. South Col security deploys after contact with the survivor. A crouched approach reduces detection until the alarm is raised.

PHRR saves written after summit deployment already lost their station guards. These saves retain summit progress and leave the lower stations empty. Checkpoints written before deployment retain the original guards. Older game builds cannot load PHRS.

The Blender export reads assets/divide/cover.txt. Each row holds site index, local X and Z, width, depth, height and atlas tile. The game reads the same bounds to determine collision and which cargo can be used for cover. Regenerate Expedition.blend and the GLBs after editing the layout.

### South Anchorage

Run `blender -b --python-exit-code 1 -P art/divide/anchorage.py` from the repository root. The script rebuilds Anchorage.blend, the clinic and lower yard (anchorage.glb), upper drive (terminal.glb), movable gate (shutter.glb), carrier.glb and the static collision list anchorage.txt. Keep the moving pieces separate. The gate and village share an origin. The carrier origin is the centre of its deck at foot height.

Use New Game to test the opening. Enter the clinic on the left, recover the cell, climb the gantry opposite, release the winch, cross to the operator and start the drive beside the lower station. Board at the deck centre. Check that you can walk out at Talus and board again to return. Existing checkpoints skip this sequence.

The campaign smoke test places the player at interaction points, exercises the ladder and gate, reloads halfway through the first crossing and checks both dismounts. It does not measure first-time navigation, pacing or frame rate.
