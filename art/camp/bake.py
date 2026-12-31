"""Bake a compact irradiance volume from the clinic and actual fixture placements.
Run blender -b art/divide/Anchorage.blend -t 4 --python-exit-code 1 -P art/camp/bake.py
"""
import bpy
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from pathlib import Path
from math import sqrt

verts,polys=[],[]
for obj in bpy.data.collections['Lower basin'].objects:
    if obj.type!='MESH':continue
    base=len(verts)
    verts.extend(obj.matrix_world@v.co for v in obj.data.vertices)
    polys.extend([base+i for i in face.vertices] for face in obj.data.polygons)
scene=BVHTree.FromPolygons(verts,polys)
# Fixture samples sit just below the luminous faces. Blender -Y is uphill.
lights=[(Vector((x,-z,4.20)),5.4) for z in (1,5,9) for x in (-19,-17,-15)]
lights += [(Vector((-11.6,-z,2.08)),1.38) for z in (2.6,5.1,7.6)]
lights += [(Vector((-20.35,-z,1.76)),.94) for z in (1,5,9)]
lights += [(Vector((-16,4.6,3.05)),2.1),(Vector((-17,8,2.5)),6.0),
           (Vector((-17, -8.28,1.38)),.64)]
out=bytearray()
for height in range(32):
    for depth in range(96):
        for col in range(64):
            p=Vector((-24+col/4,8-depth/4,height/4+.045))
            # Diffuse skylight wraps around the exterior shell.
            wall=min(p.x+22,-10-p.x,3-p.y,p.y+13)
            sky=min(1,max(0,(.6-wall)*1.2))
            energy=.39+.49*sky
            for q,power in lights:
                ray=q-p
                r2=ray.length_squared
                if r2>49:continue
                if scene.ray_cast(p,ray,sqrt(r2))[0] is None:
                    energy+=power*(1-r2/49)**2/(1.65+r2)
            out.append(min(255,round(energy*160)))
Path('assets/divide/clinic.light').write_bytes(out)

# East wing uses the same storage layout at three samples per metre.
lower=[(Vector((x,-z-.1,3.23)),3.15) for x in (15.5,19.5,23.5,27)
       for z in (14.4,18,21.6,25,29,33.45)]
upper=[(Vector((22.4,-z,6.08)),6.4) for z in (25.4,30.2)]
upper += [(Vector((x,-z,7.38)),2.8) for x in (17,20,23,26) for z in (25,29,32)]
upper.append((Vector((26.76,-29,4.85)),1.25))
out=bytearray()
for height in range(32):
    for depth in range(96):
        for col in range(64):
            x,z,y=9+col/3,8+depth/3,height/3+.045
            p=Vector((x,-z,y))
            wall=min(x-14,29-x,z-(22 if y>=4 else 14),34-z,7.8-y)
            sky=min(1,max(0,(1.1-wall)*.75))
            energy=.43+.57*sky
            for q,power in (lower if y<4 else upper):
                ray=q-p
                r2=ray.length_squared
                if r2<32 and scene.ray_cast(p,ray,sqrt(r2))[0] is None:
                    energy+=power*(1-r2/32)**2/(1.65+r2)
            out.append(min(255,round(energy*160)))
Path('assets/divide/lodge.light').write_bytes(out)
