"""Run from the repository root in Blender background mode."""
from pathlib import Path
source=Path.cwd()/'art/divide'
exec((source/'export.py').read_text().split('for i,name in enumerate')[0])
for i,name in enumerate(['icefall','refuge','col','span']):
    collection=b.data.collections.new(name)
    b.context.scene.collection.children.link(collection)
    faces=[]
    b.ops.object.select_all(action='DESELECT')
    if i<3:
        for x,z in [[(-3,-7),(3,7)],[(-6,2),(5,-2)],[(6,-4),(-6,5)]][i]:
            casing(x-.54,-.3,z-.34,x+.54,1.46,z+.34,4,1.6)
            casing(x-.44,.66,z-.39,x+.44,1.33,z-.35,16+i,2)
            rail((x-.48,1.48,z),(x+.48,1.48,z),.08,110)
        group(name+'_controls')
    if i in (0,2):
        for row in (out/'cover.txt').read_text().splitlines():
            site,x,z,w,d,h,t=map(float,row.split())
            if site!=i:continue
            # Cargo sleds on the ice, power converters around the dish.
            casing(x-w*.5,-.25,z-d*.5,x+w*.5,h-.08,z+d*.5,t,1.35)
            casing(x-w*.5,h-.08,z-d*.5,x+w*.5,h,z+d*.5,48,1.2)
            for u in [x-w*.38,x+w*.38]:
                for v in [z-d*.5,z+d*.5]:
                    rail((u,0,v),(u,h,v),.07,110)
                rail((u,h,z-d*.5),(u,h,z+d*.5),.05,4)
            if i==2:
                for j in range(5):
                    y=.21+.14*j
                    rail((x-w*.32,y,z-d*.51),(x+w*.32,y,z-d*.51),.051,4)
                casing(x-.21,h-.28,z-d*.5-.05,x+.21,h-.13,z-d*.5,63,1.85)
            else:
                for side in [-1,1]:
                    rail((x-w*.52,.12,z+d*.4*side),(x+w*.52,.12,z+d*.4*side),.098,7)
        group(name+'_stores')
    if i==0:
        for z in [-6,6]:
            for x in [-2,2]:
                for d in [-1,1]:
                    rail((x,-.4,z+d),(x,5,z),.13,4)
                rail((x,5,z),(x,5.5,z),.16,63)
                rail((x,5,z),(x*3,0,z*1.6),.05,7)
            rail((-2,5,z),(2,5,z),.16,110)
        for x in [-11,-8,-6,7,9,13]:
            loft([[(x+r*cos(a*pi/4)+y*.12,y,1.7*r*sin(a*pi/4)) for a in range(8)] for y,r in [(-9,2),(-2,1.3),(abs(x)*.51,.19)]],253)
    elif i==1:
        for side in [-1,1]:
            casing(-8,-.5,side*5-.16,-1.45,3.4,side*5+.16,120,1.3)
            casing(1.45,-.5,side*5-.16,8,3.4,side*5+.16,120,1.3)
            casing(-1.5,2.7,side*5-.16,1.5,3.4,side*5+.16,110,1.3)
            casing(side*8-.18,-.5,-5,side*8+.18,3.4,5,4,1.3)
            for x in [-6,-3,3,6]:
                casing(x-1.08,1.1,side*5-.2,x+1.08,2.32,side*5+.2,168,1.6)
            for z in [-4.6,0,4.6]:
                rail((side*7.7,0,z),(side*7.7,3.3,z),.13,110)
                rail((side*8,3.3,z),(0,5.7,z),.14,4)
            panel([(0,5.8,-5.6),(side*8.6,3.23,-5.6),(side*8.6,3.23,5.6),(0,5.8,5.6)],48)
            panel([(-8,3.4,side*5),(8,3.4,side*5),(0,5.8,side*5)],7)
        for z in [-3,0,3]:
            rail((-3,3.2,z),(3,3.2,z),.08,63)
        rail((-7,0,2),(-7,7,2),.29,4)
        for y in [.4,.85,1.3,1.75]:
            rail((-7,y,2),(-7,y+.26,2),.62,110)
        # Oxygen distribution, drying rails and roof-mounted weather instruments.
        for x in (-5,-3,3,5):
            rail((x,2.58,4.6),(x,2.58,3.9),.036,4)
            rail((x,2.58,3.9),(x+.8,2.58,3.9),.038,110)
            for d in (.16,.64):
                rail((x+d,2.57,4),(x+d,2.13,4),.023,7)
        for z in (-3,-2.5,-2):
            rail((-7.68,0,z),(-7.68,1.5,z),.19,4,12)
            rail((-7.68,1.5,z),(-7.68,1.66,z),.098,110)
        rail((0,5,-2),(0,9,-2),.085,4)
        rail((0,9,-2),(0,9.38,-2),.135,63)
        for y in (7,7.6,8.2):
            rail((-1,y,-2),(1,y,-2),.045,110)
        for x in (-1.54,1.54):
            rail((x,0,-5.3),(x,3,-5.3),.13,110)
        rail((-1.44,2.8,-5.28),(1.44,2.8,-5.28),.09,63)
    elif i==2:
        rail((0,-.2,0),(0,2.8,0),2.4,4,24)
        for y in [.5,2.35]:
            rail((0,y,0),(0,y+.19,0),2.46,110,24)
        for x in [-1.7,1.7]:
            rail((x,2,0),(x,8,1),.46,7)
        loft([[(r*cos(a*pi/24),8+r*sin(a*pi/24),2-r*r*.12) for a in range(48)] for r in [.12,1,2,3,4,5,6]],7,1.6,False)
        for j in range(12):
            a=j*pi/6
            rail((6*cos(a),8+6*sin(a),-2.32),(0,8,0),.091,4)
            if j%3==0:rail((6*cos(a),8+6*sin(a),-2.32),(0,8,-6),.05,4)
        rail((0,8,-6),(0,8,-6.7),.32,63)
    else:
        for x in [-1.5,1.5]:
            rail((x,-.21,-5.5),(x,-.21,5.5),.17,4)
            for z in range(-5,6,2):
                rail((x,0,z),(x,1,z),.052,110)
            rail((x,1,-5),(x,1,5),.05,7)
        for j in range(22):
            z=-5.5+j*.5
            casing(-1.55,-.15,z,1.55,0,z+.48,5,1.3)
    group(name)
    b.ops.export_scene.gltf(filepath=str(out/(name+'.glb')),use_selection=True,export_yup=True)
    collection.hide_viewport=True
b.ops.wm.save_as_mainfile(filepath=str(source/'Expedition.blend'),compress=True)
