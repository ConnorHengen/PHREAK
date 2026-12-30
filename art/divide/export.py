"""From project root: blender -b -t 4 -P art/divide/export.py"""
import bpy as b
from math import sin,cos,pi
from mathutils import Vector
from pathlib import Path
root=Path.cwd()
out=root/'assets/divide'
b.ops.wm.read_factory_settings(use_empty=True)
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
    # Cantilever arches over the inclined transfer gallery
    for z in [-17,-12,-7,-2,3,8,13,18]:
        profile=[(-11,9),(-11,15),(-8,18),(-3,19),(3,19),(8,18),(11,15),(11,9)]
        if i==1:profile=[(-11*cos(j*pi/16),12+7*sin(j*pi/16)) for j in range(17)]
        if i==2:profile=[(-11,13),(-6,18),(0,16),(6,18),(11,13)]
        for (a,h),(d,k) in zip(profile,profile[1:]):
            rail((a,h,z),(d,k,z),.34,6,6)
            rail((a,h-.28,z),(d,k-.28,z),.07,63,5)
    for s in [-1,1]:
        for h in [15,16,17]:rail((s*10,h,-19),(s*10,h,19),.33,4)
        for z in [-15,-5,5,15]:
            rail((10*s,14.5,z),(10*s,18,z),.14,110)
    group(name+'_trusses')
    if i==0:
        # Recessed fan faces with pitched vanes and outer intake cowls
        for x in [-7,7]:
            for y in [5,14]:
                rail((x,y,-20.6),(x,y,-21),2.4,4,32)
                rail((x,y,-21),(x,y,-21.8),.47,110,12)
                for j in range(16):
                    a=j*pi/8
                    def vane(r,w,z):return (x+r*cos(a+w),y+r*sin(a+w),z)
                    panel([vane(.45,0,-21.3),vane(2.3,.22,-21.1),vane(2.3,.52,-21.4),vane(.45,.3,-21.6)],6,1.8)
                    rail(vane(2.4,0,-21.5),vane(2.4,pi/8,-21.5),.13,110)
    elif i==1:
        for x in [-5,5]:
            rail((x,14,-34),(x,14,18),.12,6)
        loft([[(x,y,z) for x,y in [(-2,9),(2,9),(2.7,10),(2.7,12),(2,13),(-2,13),(-2.7,12),(-2.7,10)]] for z in (-18,-13)],110)
        for x in [-1.28,1.28]:
            casing(x-1.1,10,-18.1,x+1.1,12,-17.99,168,1)
            rail((x,13,-16),(4*x,14,-16),.16,6)
    else:
        for x in [-7,0,7]:
            y=32 if x else 38
            for s in [-1,1]:rail((x+s*1.6,23,0),(x,y,0),.18,6)
            rail((x,y,0),(x,y+1,0),.11,63)
            loft([[(x+r*cos(a*pi/16),y-3+r*sin(a*pi/16),-r*r*.29) for a in range(32)] for r in [.2,1,2,2.9]],122,1.6,False)
            rail((x,y-3,0),(x,y-3,-3),.18,110)
    group(name+'_equipment')
    b.ops.export_scene.gltf(filepath=str(out/(name+'.glb')),use_selection=True,export_yup=True,export_texcoords=True)
    collection.hide_viewport=True
b.ops.wm.save_as_mainfile(filepath=str(root/'art/divide/Stations.blend'),compress=True)
