"""Blender background export of a two-party high altitude rescue camp."""
from pathlib import Path
source=Path.cwd()/'art/divide'
exec((source/'export.py').read_text().split('for i,name in enumerate')[0])
collection=b.data.collections.new('Last shelter')
b.context.scene.collection.children.link(collection)
faces=[]
for side in [-1,1]:
    x=side*3.8
    def hoop(z,r):
        return [(x+r*cos(j*pi/12),-.12+1.35*r*sin(j*pi/12),z) for j in range(13)]
    rings=[hoop(z,r) for z,r in [(-1.3,1.07),(-.8,1.43),(.5,1.55),(2,1.48),(3.3,1.07)]]
    loft(rings,122 if side==1 else 7,1.6)
    for ring in rings:
        for p,q in zip(ring,ring[1:]):rail(p,q,.043,4,6)
    for z in [-.8,2]:
        for d in [-1,1]:
            rail((x+d,1.2,z),(x+1.78*d,0,z-.5),.022,110,5)
    panel([(x-.65,0,-1.32),(x+.65,0,-1.32),(x+.38,1.14,-1.32),(x-.38,1.14,-1.32)],4,.65)
    for d in [-1,1]:rail((x+d*.65,0,-1.34),(x+d*.38,1.14,-1.34),.039,110)
    for j in range(3):
        u=x-side*1.33
        rail((u,0,j*.36),(u,1.15,j*.36),.162,4,12)
        rail((u,1.15,j*.36),(u,1.26,j*.36),.074,110)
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
