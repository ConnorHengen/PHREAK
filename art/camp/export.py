"""Publish the character scene without re-creating geometry or changing slot IDs."""
import bpy as b
import bmesh
from pathlib import Path
import numpy as np
import json,struct,sys

def check_inseam(mesh, name):
    """The main garment can open only around the waist and ankles."""
    bm = bmesh.new()
    bm.from_mesh(mesh)
    pending = [max(bm.verts, key=lambda v: v.co.z)]
    seen = set()
    while pending:
        v = pending.pop()
        if v in seen:
            continue
        seen.add(v)
        for edge in v.link_edges:
            if edge.is_boundary:
                assert all(p.co.z < .1 for p in edge.verts) or all(
                    p.co.z > 1 for p in edge.verts), (name, "open seam", v.co)
            else:
                assert edge.is_manifold and edge.is_contiguous, (name, v.co)
            pending.append(edge.other_vert(v))
    for side in (-1, 1):
        assert any(v.co.z < .1 and side*v.co.x > .05 for v in seen), (name, side)
    bm.free()

def publish(asset,out):
    template=json.loads(Path('art/camp/'+asset+'.json').read_text())
    inv=template.pop('bind')
    data=bytearray()
    def pack(array,kind,fmt='<f4'):
        values=np.asarray(array,dtype=fmt)
        i=len(template['accessors'])
        template['bufferViews'].append(dict(buffer=0,byteOffset=len(data),byteLength=values.nbytes))
        data.extend(values.tobytes())
        data.extend(bytes(-len(data)%4))
        a=dict(bufferView=i,componentType={'<f4':5126,'u1':5121,'<u2':5123}[fmt],count=len(array),type=kind)
        if kind=='VEC3':
            a.update(min=values.min(axis=0).tolist(),max=values.max(axis=0).tolist())
        template['accessors'].append(a)
        return i
    template['skins'][0]['inverseBindMatrices']=pack(inv,'MAT4')
    joints=[template['nodes'][j]['name'] for j in template['skins'][0]['joints']]
    if asset=="mira":
        for source in template["meshes"][13:37]:
            template["meshes"].append(dict(name="Locker_"+source["name"]))
        template["meshes"].extend([dict(name="Mira hair"),dict(name="Mira hands")])
        for person in "Nel Tenzin Ida Remi Sol Jun Lev Nima Oskar Kit Ada".split():
            template["meshes"].append(dict(name="Crew "+person))
        template["meshes"].append(dict(name="Pick grip"))
        for detail in ("Anand","Rigger","Wanderer","Porter","Ruff","Anand coat","Rigger coat","Wanderer coat","Porter coat"):
            template["meshes"].append(dict(name="Summit "+detail))
        for index in range(100,len(template["meshes"])):
            template["scenes"][0]["nodes"].append(len(template["nodes"]))
            template["nodes"].append(dict(name=template["meshes"][index]["name"],mesh=index,skin=0))
    for entry in template['meshes']:
        name=entry.get('name','Warden shell')
        obj=b.data.objects[name]
        mesh=obj.data
        if name == "Thermal tights" or name.startswith("Trousers_"):
            check_inseam(mesh, name)
        tris=mesh.loop_triangles
        assert 0<len(tris)<=(2000 if asset=="mira" and not name.startswith("Rope_team") and name not in ("Medic","Surveyor","Operator","Porter","Guide","Scout","Hunter") else 1500),(name,len(tris))
        points=[];normals=[];uvs=[];ids=[];weights=[];indices=[];lookup={}
        for tri in tris:
            for loop in tri.loops:
                v=mesh.vertices[mesh.loops[loop].vertex_index]
                u,t=mesh.uv_layers.active.data[loop].uv
                assert 0<=u<1 and 0<t<=1,name
                key=v.index,u,t
                if key not in lookup:
                    lookup[key]=len(points)
                    influences=sorted([(m.weight,joints.index(obj.vertex_groups[m.group].name)) for m in v.groups if m.weight>0],reverse=True)
                    assert 1<=len(influences)<=4,(name,v.index,influences)
                    total=sum(w for w,j in influences)
                    weights.append(([w/total for w,j in influences]+[0]*4)[:4])
                    ids.append(([j for w,j in influences]+[0]*4)[:4])
                    # Keep a shared normal on both sides of a UV seam.
                    normal=v.normal.normalized()
                    if normal.length_squared<.5:
                        normal=tri.normal.normalized()
                    if normal.length_squared<.5:
                        normal.z=1
                    normals.append((normal.x,normal.z,-normal.y))
                    x,y,z=v.co
                    points.append((x,z,-y));uvs.append((u,1-t))
                indices.append(lookup[key])
        attrs=dict(POSITION=pack(points,'VEC3'),TEXCOORD_0=pack(uvs,'VEC2'),
                   JOINTS_0=pack(ids,'VEC4','u1'),WEIGHTS_0=pack(weights,'VEC4'))
        attrs['NORMAL']=pack(normals,'VEC3')
        entry['primitives']=[dict(attributes=attrs,indices=pack(indices,'SCALAR','<u2'),material=0)]
    template['buffers'][0]['byteLength']=len(data)
    meta=json.dumps(template,separators=(',',':')).encode()
    meta+=b' '*(-len(meta)%4)
    return struct.pack('<4s4I',b'glTF',2,28+len(data)+len(meta),len(meta),0x4e4f534a)+meta+struct.pack('<II',len(data),0x004e4942)+data
out=Path(sys.argv[-1] if '--' in sys.argv else 'assets')
files={name:publish(name,out) for name in ('mira','warden')}
for name,blob in files.items():
    (out/(name+'.glb')).write_bytes(blob)
