"""Summit microwave relay. Run from repository root in Blender background mode."""
from pathlib import Path
source=Path.cwd()/'art/divide'
exec((source/'export.py').read_text().split('for i,name in enumerate')[0])
collection=b.data.collections.new('Crown repeater')
b.context.scene.collection.children.link(collection)
faces=[]
blocks=[]
def base(x,z,w,d,h,t):
    blocks.append((x,z,w,d,h,t))
    casing(x-w/2,-.32,z-d/2,x+w/2,h,z+d/2,t,1.28)
# Broken wind screens leave two alternatives to the exposed central approach.
for x,z,w,d in [(-8,-15,8,.7),(7,-13,6,.7),(-16,0,.7,13),(16,2,.7,16),(-10,11,9,.7),(10,13,8,.7)]:
    base(x,z,w,d,2.65,120)
    casing(x-w/2,2.65,z-d/2,x+w/2,2.79,z+d/2,48,1.35)
    for s in [-1,1]:
        a=x+s*w*.43
        c=z+s*d*.43
        rail((a,0,c),(a,3,c),.18,4)
        rail((a,2.9,c),(a,3.15,c),.17,110)
for x,z in [(-2,-12),(10,-9),(-9,1),(8,6),(-4,9)]:
    base(x,z,2.6,1.4,1.18,24)
    for a in [x-.85,x+.85]:
        rail((a,1.2,z-.71),(a,1.2,z+.71),.051,4)
group('Snow fences and cargo')
for s in [-1,1]:
    x,z=s*13,s*4
    base(x,z,1.44,.8,1.84,4)
    for u in [-1,1]:
        base(x+u*1.3,z+1.9,.66,.8,4,7)
        for j in range(6):
            rail((x+u*1.3,2.1+j*.28,z+1.9),(x+u*1.3,2.22+j*.28,z+1.9),.45,110)
        rail((x+u*1.3,4,z+1.9),(x,5,z+1.9),.08,4)
    rail((x,1.8,z),(x,5,z+1.9),.1,4)
    rail((x,5,z+1.9),(s*5,5,z),.12,4)
    for j in range(4):
        rail((x,5+j*.33,z+1.9),(x,5.25+j*.33,z+1.9),.13,63)
group('Twin isolation feeds')
# Raised control deck and diagonal bracing.
for x in [-5,5]:
    for z in [-5,5]:
        base(x,z,1,1,6,4)
        rail((x,2,z),(x*.38,5.66,z),.22,7)
        rail((x,2,z),(x,5.66,z*.38),.22,7)
        rail((x,6,z),(x,10,z),.19,4)
        rail((x,10,z),(0,12,0),.17,4)
    base(x,0,.65,5.6,5.7,7)
    for j in range(-2,3):
        casing(x-.36,1.5,j-.42,x+.36,3.1,j+.42,168,1.6)
    for z in [-5,5]:
        rail((x,9.8,z),(0,9.8,z),.095,63)
casing(-6,5.64,-6,6,6,6,5,1.4)
for x in [-.45,.45]:
    rail((x,0,-6.15),(x,6.85,-6.15),.071,110)
for j in range(18):
    rail((-.45,.23+j*.33,-6.15),(.45,.23+j*.33,-6.15),.05,7)
for x in [-3,3]:
    rail((x-1.45,5.71,-6),(x+1.45,5.71,-6),.13,63)
group('Open switch hall')
# Equipment bays flank the transmitter. Rear observation slots look over the ridge.
for s in [-1,1]:
    x=s*5.16
    casing(x-.14,6,-5.88,x+.14,9.98,5.2,120,1.25)
    for z in [-4.9,-2.5,0,2.5,4.9]:
        rail((x*.95,6,z),(x*.95,10,z),.12,7)
    for z in [-1.65,0,1.65]:
        casing(x*.84-.52,6,z-.78,x*.84+.52,9.1,z+.78,4,1.25)
        for k in range(6):
            u=s*3.77
            casing(u-.06,6.23+k*.44,z-.7,u+.06,6.6+k*.44,z+.7,17 if k==4 else 7,1.55)
        rail((s*4.28,9,z),(s*4.28,10,z),.16,110)
    for z in [-3.8,3.8]:
        rail((s*4.76,9.4,z-1),(s*4.76,9.4,z+1),.092,63)
    for h in [7,7.4,7.8]:
        rail((x*.95,h,-5.8),(x*.95,h,-2.52),.068,110)
for h,H in [(6,7.04),(9.1,10.15)]:
    casing(-5.15,h,4.99,5.15,H,5.27,4,1.24)
for x in [-4,-2,0,2,4]:
    rail((x,7,5),(x,9.1,5),.088,7)
    rail((x-.96,7.07,4.89),(x+.96,7.07,4.89),.053,110)
for z in [-3,0,3]:
    rail((-4.9,9.83,z),(4.9,9.83,z),.15,4)
    rail((-2.5,9.69,z),(2.5,9.69,z),.064,63)
group('Receiver banks and observation slots')
def loop(y,r):
    return [(r*cos(a*pi/8),y,r*sin(a*pi/8)) for a in range(16)]
loft([loop(10,7.85),loop(10.4,7.85),loop(12,2.1)],7)
loft([loop(10.42,7.87),loop(12.07,2.11)],48,1.4,False)
for y in [12,13,14,15,16,17]:
    for j in range(4):
        p,q=loop(y,(20-y)*.19),loop(y+1,(19-y)*.19)
        rail(p[4*j],q[4*j],.073,4)
        rail(p[4*j],q[(4*j+4)%16],.058,110)
rail((0,17,0),(0,21,0),.105,7)
rail((0,21,0),(0,21.6,0),.18,63)
casing(-1,6,-.8,1,7.75,.8,4,1.5)
group('Repeater and weather hood')
(out/'crown.txt').write_text(''.join(' '.join(map(str,row))+'\n' for row in blocks))
b.ops.export_scene.gltf(filepath=str(out/'crown.glb'),use_selection=True,export_yup=True)
b.ops.wm.save_as_mainfile(filepath=str(source/'Crown.blend'),compress=True)
