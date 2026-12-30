"""From project root: blender -b -t 4 -P art/divide/export.py"""
import bpy as b
from math import sin,cos,pi
from mathutils import Vector
from pathlib import Path
root=Path.cwd()
out=root/'assets/divide'
b.ops.wm.read_factory_settings(use_empty=True)
source=root/'art/divide'
exec((source/'plans.py').read_text())
write_plan(out,source)
mats={}
def panel(points,t,g=1.2,scale=3):
    if t==6 and max(p[1] for p in points)>2.1:t=4
    key=(int(t),round(g*100))
    if key not in mats:
        mat=b.data.materials.new('atlas_%d_%d'%key)
        mat.diffuse_color={110:(.95,.28,.04,1),63:(.4,.9,1,1),6:(.16,.21,.3,1),4:(.22,.29,.31,1),168:(.06,.14,.22,1)}.get(t,(.55,.57,.62,1))
        mats[key]=mat
    v=[Vector((x,-z,y)) for x,y,z in points]
    a=v[1]-v[0]
    n=a.cross(v[-1]-v[0])
    if n.length<.00001:return
    u=a.normalized()
    w=n.normalized().cross(u)
    uv=[((p-v[0]).dot(u)/scale,(p-v[0]).dot(w)/scale) for p in v]
    if t in (16,17,18,168,24):uv=[(0,0),(1,0),(1,1),(0,1)]
    faces.append((v,key,uv))
def loft(rings,t,g=1.2,closed=True):
    for l,r in zip(rings,rings[1:]):
        for j in range(len(l)):
            panel([l[j-1],l[j],r[j],r[j-1]],t,g)
    if closed:
        for end in (rings[0][::-1],rings[-1]):panel(end,t,g)
def rail(a,d,r,t,count=8):
    p,q=Vector(a),Vector(d)
    u=(q-p).orthogonal().normalized()*r
    v=(q-p).normalized().cross(u)
    loft([[c+u*cos(j*2*pi/count)+v*sin(j*2*pi/count) for j in range(count)] for c in (p,q)],t)
def casing(x,y,z,X,Y,Z,t,g):
    r=min((X-x)*.15,(Z-z)*.15,.19)
    loft([[(a,h,c) for a,c in [(x+r,z),(X-r,z),(X,z+r),(X,Z-r),(X-r,Z),(x+r,Z),(x,Z-r),(x,z+r)]] for h in (y,Y)],t,g)
def group(name):
    mesh=b.data.meshes.new(name)
    verts=[]; polys=[]
    for v,k,uv in faces:
        polys.append(list(range(len(verts),len(verts)+len(v))))
        verts.extend(v)
    mesh.from_pydata(verts,[],polys)
    keys=list(dict.fromkeys(k for v,k,uv in faces))
    for k in keys:mesh.materials.append(mats[k])
    layer=mesh.uv_layers.new()
    for poly,(_,k,uv) in zip(mesh.polygons,faces):
        poly.material_index=keys.index(k)
        for j,p in zip(poly.loop_indices,uv):layer.data[j].uv=p
    obj=b.data.objects.new(name,mesh)
    collection.objects.link(obj)
    obj.select_set(True)
    faces.clear()
for i,name in enumerate(['intake','exchange','array']):
    collection=b.data.collections.new(name)
    b.context.scene.collection.children.link(collection)
    faces=[]
    b.ops.object.select_all(action='DESELECT')
    for row in (out/'hulls.txt').read_text().splitlines():
        site,x,y,z,X,Y,Z,t,g,latch=map(float,row.split())
        if site==i and not latch:casing(x,y,z,X,Y,Z,t,g)
    group(name+'_lining')
    # Cross sections of the pump sump, tram pit and terraced server vault.
    keys=[ [(-20,0),(-10,0),(-6,3),(-3,3),(2,7),(7,7),(13,12),(20,12)],
           [(-20,0),(-12,0),(-8,3),(-2,3),(3,6),(6,6.2),(13,12),(20,12)],
           [(-20,0),(-10,0),(-7,2),(-4,2),(0,5),(4,5),(8,8.5),(13,12),(20,12)] ][i]
    def grade(x,z):
        for (a,h),(d,k) in zip(keys,keys[1:]):
            if a<=z<=d:
                side=[max(0,1-abs(x)/4),max(0,1-abs(x-1)/3),max(0,1-abs(x+6)/4)][i]
                return round(h+(k-h)*(z-a)/(d-a)-side*max(0,1-abs(z+1)/7)*[3,4,2][i],4)
    with (out/'floors.txt').open('a' if i else 'w') as f:
        for z in range(-20,21):print(*(grade(x,z) for x in range(-12,13)),file=f)
    for x in range(-12,12):
        for z in range(-20,20):
            a,d,e,f=[(u,grade(u,v),v) for u,v in [(x,z),(x+1,z),(x+1,z+1),(x,z+1)]]
            tile=4 if abs(x+.5)>9 or z in [-13,12] else (5,7,120)[i]
            for tri in ([a,d,e],[a,e,f]):
                panel(tri,tile,1.3)
                v,k,uv=faces[-1]
                faces[-1]=(v,k,[(u*.4,w*.4) for u,y,w in tri])
    group(name+'_foundation')
    if i==0:
        # Header tanks with inspection rings, feed lines and diverter wheels.
        for x in [4.8,6.8,8.8]:
            rail((x,3,-15),(x,6,-15),.79,4,16)
            for h in [3.2,5.7]:
                rail((x,h,-15),(x,h+.17,-15),.86,110,16)
            rail((x,6,-15),(x,9,-15),.22,4)
            rail((x,9,-15),(x,9,-19.6),.22,4)
            for j in range(12):
                def wheel(j):return (x+.45*cos(j*pi/6),4+.45*sin(j*pi/6),-15.92)
                rail(wheel(j),wheel(j+1),.053,110)
                if j%3==0:rail((x,4,-15.9),wheel(j),.04,4)
    elif i==1:
        # Paired sheaves suspended from the tramway crossbeam.
        for x in [-5,5]:
            for j in range(12):
                def rim(j):return (x+2*cos(j*pi/6),7.9+2*sin(j*pi/6),-16)
                rail(rim(j),rim(j+1),.14,4)
                rail((x,7.9,-16),rim(j),.077,110)
            rail((x,7.9,-16.6),(x,7.9,-15.4),.44,4)
    else:
        # Paired overhead cable trays feeding receiver racks.
        for x in [4.9,6.9,8.9]:
            for u in [-.32,0,.32]:
                rail((x+u,16,16),(x+u,18,16),.13,4)
                rail((x+u,18,16),(x+u,18,-10),.13,4)
                for z in [14,10,6,2,-2,-6]:
                    rail((x+u,17.9,z),(x+u,19,z),.045,110)
    group(name+'_plant')
    # Maintenance ladders with projecting stiles, cable stays and light strips.
    x=(-5,5,-6)[i]
    for d in [-.43,.43]:
        rail((x+d,0,-14.1),(x+d,12.4,-14.1),.067,110)
    for j in range(34):
        rail((x-.43,.25+j*.34,-14.1),(x+.43,.25+j*.34,-14.1),.048,4)
    for row in (out/'hulls.txt').read_text().splitlines():
        site,a,h,c,A,H,C,t,g,latch=map(float,row.split())
        if site!=i or t!=5:continue
        for u in (a+.12,A-.12):
            for v in (c+.18,C-.18):
                rail((u,h,v),(u,next(H for a,b,H,c,d in sections[i] if c<=v<d)-.4,v),.049,4,6)
                rail((u,H,v),(u,H+.42,v),.084,110)
        for v in (c+.08,C-.08):
            rail((a,H,v),(A,H,v),.042,63)
        for v in (c+.3,C-.3):
            rail((a,h,v),(A,h,v),.1,4)
    group(name+'_rescue_walk')
    # Equipment lands on the stepped service shoulders, clear of walking lanes.
    if i==0:
        for x in (-9,8):
            for z in (-1,2):
                rail((x,-1,z),(x,9,z),.95,7,16)
                for h in (7.25,8.55,9):
                    rail((x,h,z),(x,h+.14,z),1.04,110,16)
                rail((x,9,z),(x,10,z),.32,4)
                rail((x,10,z),(x,10,6),.29,4)
                rail((x,10,6),(x,14,6),.3,4)
        for h in [8.6,9.6,10.6]:
            rail((-6.9,h,6.7),(-1.15,h,6.7),.32,7)
            for x in [-6,-3]:
                rail((x,h,6.7),(x+.21,h,6.7),.41,110)
    elif i==1:
        # Carriage in the maintenance siding. Doors face the centre aisle.
        loft([[(x,y,z) for x,y in [(7,4),(10,4),(10.6,5),(10.6,8),(10,9),(7,9),(6.5,8),(6.5,5)]] for z in (-9,-1)],7)
        for z in (-8,-6,-4,-2):
            casing(6.43,6,z-.86,6.51,7.8,z+.86,168,1.3)
            rail((6.36,5.7,z-.9),(6.36,5.7,z+.9),.062,110)
        for x in (7.4,9.6):
            rail((x,3.9,-10),(x,3.9,0),.16,4)
            for z in (-8,-2):
                rail((x-.16,4.28,z),(x+.16,4.28,z),.47,4,12)
    else:
        for x in [-5,-2,1]:
            for h in [10.2,12.2]:
                casing(x-1.38,h,7.78,x+1.38,h+1.86,8,17,1.8)
                rail((x-1.4,h,7.7),(x+1.4,h,7.7),.08,4)
        for x in [8,9]:
            for z in [-1,1,3,5]:
                rail((x,0,z),(x,10,z),.41,4)
                rail((x,8,z),(x,8.7,z),.43,63)
    # Suspended task lights over each lower service aisle.
    for x,z,h in [(-3,-16,6),(3,-16,6),(0,13,15)]:
        for d in [-1,1]:
            rail((x+d,h,z),(x+d,h+1,z),.054,4)
        rail((x-1,h+1,z),(x+1,h+1,z),.07,4)
        rail((x,h+1,z),(x,next(H for a,b,H,c,d in sections[i] if c<=z<d)-.4,z),.07,4)
        rail((x-1.17,h,z),(x+1.17,h,z),.13,4)
        rail((x-1,h-.11,z),(x+1,h-.11,z),.077,63)
    group(name+'_service')
    # Bent steel frames bear on the shoulders of each bay.
    for west,east,h,start,end in sections[i]:
        for z in [start+.65,end-.65]:
            mid=(east+west)*.5
            arch=[(west,h-5),(west+2,h-2),(mid,h-.85),(east-2,h-2),(east,h-5)]
            for (a,y),(d,k) in zip(arch,arch[1:]):
                rail((a,y,z),(d,k,z),.31,4,6)
                rail((a,y-.31,z),(d,k-.31,z),.063,63)
        for x in [west+.21,east-.21]:
            rail((x,h-6,start),(x,h-6,end),.15,110)
            for z in range(start+1,end,3):
                rail((x,grade(round(x),z),z),(x,h-5,z),.15,4)
    group(name+'_frames')
    # Individual front elevations
    if i==0:
        for x in [-6,6]:
            for y in [5,11]:
                rail((x,y,-20),(x,y,-20.6),2.42,4,24)
                for j in range(16):
                    def blade(r,w,z):
                        a=j*pi/8+w
                        return (x+r*cos(a),y+r*sin(a),z)
                    panel([blade(.36,0,-21),blade(2.25,.2,-20.7),blade(2.25,.5,-21),blade(.36,.3,-21.1)],7)
                    rail(blade(2.4,0,-21),blade(2.4,pi/8,-21),.09,110)
                rail((x,y,-20.6),(x,y,-21.3),.42,110)
    elif i==1:
        for x in [-5,5]:
            rail((x,10,-40),(x,10,-16),.09,4)
            for j in range(4):
                rail((x-3,4+j*1.7,-20.4),(x+3,4+j*1.7,-20.4),.28,7)
            rail((x,0,-22),(x,10,-20),.27,110)
        for j in range(9):
            x=(j-4)*2
            casing(x-.89,12,-20.3,x+.89,18,-20,168,1.4)
    else:
        for x in [-7,0,7]:
            y=28+(4 if x==0 else 0)
            for d in [-1,1]:rail((x+d,22,10),(x,y,10),.2,4)
            loft([[(x+r*cos(a*pi/16),y+r*sin(a*pi/16),10-r*r*.28) for a in range(32)] for r in [.2,1,2,2.9]],122,1.6,False)
            rail((x,y,10),(x,y,7),.17,110)
        for x in [-10,-8,-6,-4,4,6,8,10]:
            rail((x,0,-20.6),(x,16,-20.6),.54,4)
            rail((x,4,-21.1),(x,12,-21.1),.08,63)
    group(name+'_front')
    b.ops.export_scene.gltf(filepath=str(out/(name+'.glb')),use_selection=True,export_yup=True,export_texcoords=True)
    collection.hide_viewport=True
b.ops.wm.save_as_mainfile(filepath=str(root/'art/divide/Stations.blend'),compress=True)
