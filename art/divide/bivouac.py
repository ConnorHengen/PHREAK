"""Blender background export of a two-party high altitude rescue camp."""
from pathlib import Path
source=Path.cwd()/'art/divide'
import bpy as b
from math import sin,cos,pi
from mathutils import Vector
b.ops.wm.read_factory_settings(use_empty=True)
out=Path.cwd()/'assets/divide'
tool=(source/'export.py').read_text()
exec(tool[tool.index('mats={}'):tool.index('for i,name in enumerate')])
collection=b.data.collections.new('Last shelter')
b.context.scene.collection.children.link(collection)
faces=[]
for side in [-1,1]:
    x=side*3.8
    # Inflatable rescue tunnels. Keep a straight open route through each bay.
    def hoop(z,r):
        return [(x-r,-.14,z)]+[(x+r*cos(j*pi/12),1.44+.88*r*sin(j*pi/12),z)
                                for j in range(12,-1,-1)]+[(x+r,-.14,z)]
    bays=[(-1.83,1.23),(-1.32,1.44),(-.3,1.49),(.75,1.51),
          (1.8,1.49),(2.8,1.45),(3.44,1.22)]
    for k,(z,r) in enumerate(bays):
        ring=hoop(z,r)
        for p,q in zip(ring,ring[1:]):rail(p,q,.055,4,6)
        if k:
            prior=hoop(*bays[k-1])
            for j in range(len(ring)-1):
                t=110 if k in (1,6) else 122 if side>0 else 7
                panel([prior[j],prior[j+1],ring[j+1],ring[j]],t,1.5,2)
    for z in [-1.84,3.45]:
        for d in [-1,1]:
            a=x+d*1.23
            rail((a,1.46,z),(a,.05,z),.095,7)
            rail((a,1.28,z),(a,.78,z),.057,63)
            rail((a,1.46,z),(x+d*.68,2.25,z),.09,4)
    for z in [-.3,1.8]:
        rail((x-.54,2.51,z),(x+.54,2.51,z),.084,4)
        rail((x-.46,2.43,z),(x+.46,2.43,z),.039,63)
    u=x+side*1.09
    if side<0:
        # Litter with rolled blanket, oxygen rack and suspended drip.
        for z in (-.76,1.29):
            for d in (-.26,.26):rail((u+d,0,z),(u+d,.53,z),.038,7)
        casing(u-.32,.47,-.94,u+.32,.59,1.49,7,1.4)
        rail((u-.28,.71,1.24),(u+.28,.71,1.24),.125,122,12)
        rail((u-.24,0,1.57),(u-.24,1.91,1.57),.024,7)
        rail((u-.24,1.91,1.57),(u+.14,1.91,1.57),.024,7)
        casing(u-.05,1.55,1.52,u+.12,1.9,1.62,63,1.35)
        for j in range(3):
            z=1.95+j*.34
            rail((u,0,z),(u,1.05,z),.15,4,12)
            rail((u,1.05,z),(u,1.18,z),.065,110)
    else:
        # Radio bench, receiver chassis, stacked batteries and coax leads.
        for z in (-.84,1.66):rail((u,0,z),(u,.93,z),.082,4)
        casing(u-.32,.88,-1,u+.32,.96,1.88,7,1.38)
        for z in (-.47,.4,1.27):
            casing(u-.18,.97,z-.34,u+.21,1.44,z+.34,4,1.12)
            panel([(u-.185,.99,z-.3),(u-.185,.99,z+.3),
                   (u-.185,1.39,z+.3),(u-.185,1.39,z-.3)],16,2)
            casing(u-.2,.01,z-.29,u+.2,.49,z+.29,110,1.12)
            rail((u+.23,.24,z),(u+.23,1.31,z),.021,4)
    group('West shelter' if side<0 else 'East shelter')
rail((0,-.2,3.8),(0,6,3.8),.088,4)
for y in (4,4.5,5):
    rail((-.78,y,3.8),(.78,y,3.8),.044,7)
for x in (-3,3):rail((0,5.55,3.8),(x,0,4.5),.024,4)
casing(-.37,0,3.5,.37,1.26,4.12,7,1.4)
casing(-.31,.72,3.46,.31,1.19,3.5,16,2)
rail((0,5.86,3.8),(0,6.2,3.8),.19,110)
group('Emergency uplink')
b.ops.export_scene.gltf(filepath=str(out/'bivouac.glb'),use_selection=True,export_yup=True)
b.ops.wm.save_as_mainfile(filepath=str(source/'Bivouac.blend'),compress=True)
