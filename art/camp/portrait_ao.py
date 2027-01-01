"""Bake the dense face study into the frontal skin UV island before portrait.py."""
import bpy
from math import cos, sin, sqrt
from pathlib import Path
from mathutils import Vector
from mathutils.bvhtree import BVHTree

graph = bpy.context.evaluated_depsgraph_get()
collection = bpy.data.collections["Mira - surface studies"]
collection.hide_viewport = False
graph.update()
head = BVHTree.FromObject(bpy.data.objects["Study - Mira"], graph)
hair = BVHTree.FromObject(bpy.data.objects["Study - Mira hair"], graph)
ao = bytearray(128 * 128)
for y in range(128):
    z = 1.492 + (.94 - y / 127) * .276 / .88
    for x in range(128):
        px = (x / 127 - .5) * .276 / .88
        p, n, face, _ = head.ray_cast(Vector((px, -.4, z)), Vector((0, 1, 0)))
        if face is None or p.y > -.03:
            continue
        if n.y > 0:
            n.negate()
        tangent = n.orthogonal().normalized()
        up = n.cross(tangent)
        shade = 0.
        for i in range(32):
            r = sqrt((i + .5) / 32)
            angle = i * 2.399963
            d = n * sqrt(1 - r*r) + (tangent*cos(angle) + up*sin(angle))*r
            for tree in (head, hair):
                distance = tree.ray_cast(p + n*.0007, d, .041)[3]
                if distance is not None:
                    shade += 1 - distance/.041
                    break
        ao[y*128+x] = round(255 * shade / 32)
Path("art/camp/portrait.ao").write_bytes(ao)
