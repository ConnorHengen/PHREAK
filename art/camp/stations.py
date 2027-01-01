"""Publish the named collections directly from Anchorage.blend."""
from pathlib import Path
import bpy as b
import sys
out=Path(sys.argv[-1] if '--' in sys.argv else 'assets/divide')
groups=[('Lower basin','anchorage'),('Rescue shutter','shutter'),('Carrier','carrier'),('Upper drive','terminal')]
if "Valley walls" in b.data.collections: groups.append(("Valley walls","crags"))
if 'intake' in b.data.collections:
    groups=[(name,name) for name in ('intake','exchange','array')]
for group,filename in groups:
    c=b.data.collections[group]
    c.hide_viewport=False
    b.context.view_layer.update()
    b.ops.object.select_all(action='DESELECT')
    for o in c.objects:
        if o.type!='MESH':continue
        assert o.data.uv_layers.active and all(m.name.startswith('atlas_') for m in o.data.materials),o.name
        o.select_set(True)
    assert b.context.selected_objects,group
    b.ops.export_scene.gltf(filepath=str(out/(filename+'.glb')),use_selection=True,export_yup=True)
