"""Build South Anchorage, counterweight station and reversible carrier."""
from pathlib import Path
source=Path.cwd()/'art/divide'
exec((source/'export.py').read_text().split('for i,name in enumerate')[0])
faces=[]
blocks=[]
def section(name):
    global collection
    collection=b.data.collections.new(name)
    b.context.scene.collection.children.link(collection)
    b.ops.object.select_all(action='DESELECT')
def finish(name):
    group(name)
    b.ops.export_scene.gltf(filepath=str(out/(name+'.glb')),use_selection=True,export_yup=True)
    collection.hide_viewport=True
def wall(x,z,w,d,h,t=120):
    blocks.append((x,z,w,d,h,t))
    casing(x-w/2,-.4,z-d/2,x+w/2,h,z+d/2,t,1.3)
def roof(x,z,w,d,h):
    for s in [-1,1]:
        panel([(x,h+2,z-d),(x+s*w,h,z-d),(x+s*w,h,z+d),(x,h+2,z+d)],48)
        panel([(x-w,h,z+s*d),(x+w,h,z+s*d),(x,h+2,z+s*d)],7)
        rail((x-w,h,z+s*d),(x+w,h,z+s*d),.17,4)
        for k in [-.95,0,.95]:
            rail((x,h+1.9,z+d*k),(x+s*w,h-.1,z+d*k),.15,4)
def display(x,z):
    casing(x-.55,.92,z-.09,x+.55,1.59,z,16,2)
def terminal(z):
    for s in [-1,1]:
        for d in [-2,2]:
            rail((s*3.4,-.45,z+d),(s*2.5,6,z+d),.23,4)
            rail((s*3.4,0,z+d),(s*3.25,1.3,z+d),.3,110)
        rail((s*2.5,5,z-2),(s*2.5,5,z+2),.19,7)
        for d in [-1,1]:
            rail((s*1.05,4.94,z+d),(s*1.35,4.94,z+d),.43,110,16)
        rail((-2.5,5.3,z+s),(2.5,5.3,z+s),.16,4)
    roof(0,z,4.5,3,6)
section('Lower basin')
# Clinic, wide entrance, oxygen cylinders and emergency power bank.
for x in [-22,-10]:
    wall(x,5,.38,16,5)
    for z in [0,4,8,12]:
        rail((x,0,z),(x,5,z),.27,4)
        casing(x-.25,1.28,z-1.2,x+.25,3.12,z+1.2,7,1.7)
wall(-16,13,12,.5,5)
for x in [-20,-12]:
    wall(x,-3,4,.48,5)
    casing(x-1.58,1.35,-3.31,x+1.58,3.5,-3.23,7,1.5)
    casing(x-.23,1.58,-3.39,x+.23,3.27,-3.31,63,2.6)
    casing(x-.86,2.2,-3.4,x+.86,2.66,-3.32,63,2.6)
casing(-18,3.3,-3.23,-14,5,-2.77,4,1.35)
rail((-18,3.4,-3.36),(-14,3.4,-3.36),.095,63)
# Standing-seam barrel vault with insulated end walls and paired trusses.
def vault(x,z,r,depth,spring,rise):
    def arc(a,d,inset=0):
        return (x+(r-inset)*cos(a),spring+(rise-inset)*sin(a),z+d)
    for j in range(18):
        a=pi*j/18
        c=pi*(j+1)/18
        panel([arc(a,-depth),arc(a,depth),arc(c,depth),arc(c,-depth)],48,1.35,2)
        if j%2==0:
            rail(arc(a,-depth),arc(a,depth),.073,7)
        for d in [-depth,depth]:
            p,q=arc(a,d),arc(c,d)
            panel([p,q,(q[0],spring,q[2]),(p[0],spring,p[2])],120)
        for d in [-depth,-depth*.5,0,depth*.5,depth]:
            rail(arc(a,d,.09),arc(c,d,.09),.125,4)
            if abs(d)==depth:
                rail(arc(a,d,.25),arc(c,d,.25),.05,110)
vault(-16,5,6.32,8.38,5,2.45)
# Recessed cold vestibule, floor grate and illuminated lintel.
for side in (-1,1):
    x=-16+side*2.21
    wall(x,-4.55,.42,2.74,3.48,7)
    for d in [-5.86,-4.61,-3.36]:
        rail((x,0,d),(x,2.75,d),.146,4)
        rail((x,2.75,d),(x-side*.65,3.5,d),.15,4)
        rail((x-side*.65,3.5,d),(-16,3.5,d),.15,4)
    rail((x-side*.235,.26,-5.8),(x-side*.235,2.69,-5.8),.065,63)
    for i in range(3):
        y=.56+i*.36
        rail((x-side*.24,y,-5.84),(x-side*.24,y,-3.29),.052,110)
casing(-18.5,3.55,-6,-13.5,3.84,-3,7,1.32)
casing(-18,.005,-5.95,-14,.031,-3,5,1.3)
for x in [-22,-18,-14]:
    for z in [-3,1,5,9]:
        panel([(x,.024,z),(x,.024,z+4),(x+4,.024,z+4),(x+4,.024,z)],5,1.23,2)
for x in [-18,-14]:
    casing(x-.055,.026,-3,x+.055,.034,12.9,110,1.22)
# Oxygen and bedside monitors on individual trolley posts.
for z in [1,5,9]:
    rail((-21.4,1,z+.53),(-21.4,2.44,z+.53),.046,7)
    rail((-21.4,2.4,z+.53),(-20.54,2.4,z+.53),.049,7)
    casing(-21.4,1.47,z+.09,-21.15,2.11,z+.94,4,1)
    panel([(-21.14,y,z+d) for y,d in [(1.54,.16),(1.54,.87),(2.04,.87),(2.04,.16)]],16,1.65)
    rail((-20.64,1.82,z+.53),(-20.64,2.35,z+.53),.104,48)
    rail((-20.64,1.12,z+.53),(-20.64,1.83,z+.53),.018,7)
    for s in [-1,1]:
        rail((-21.3,1.09,z+s*.64),(-19.1,1.09,z+s*.64),.038,7)
        for x in [-21.3,-19.1]:
            rail((x,.73,z+s*.64),(x,1.09,z+s*.64),.04,7)

wall(-17,9,2,.95,1.89,4)
display(-17,8.5)
for z in [1,5,9]:
    wall(-20,z,2.9,1.35,.73,7)
    casing(-21.38,.73,z-.64,-18.62,.92,z+.64,48,1.4)
    casing(-21.4,.92,z-.57,-20.8,1.14,z+.57,48,1.3)
    rail((-18,4.51,z),(-14,4.51,z),.08,63)
for x in [-13,-12.4,-11.8]:
    rail((x,0,12),(x,1.62,12),.28,7)
    rail((x,1.62,12),(x,1.85,12),.1,110)
group('Mountain clinic')
# Rescue hoist above a stalled freight cradle.
for x in [10.4,20.6]:
    for z in [-2.6,8.6]:
        wall(x,z,.52,.52,8,4)
        rail((x,1,z),(15.5,3.72,z),.16,7)
    rail((x,8,-3),(x,8,9),.19,7)
    rail((x,5,-3),(x,5,9),.065,110)
casing(10,3.72,-3,21,4,9,5,1.2)
for x in [13.55,14.45]:
    rail((x,0,-3.16),(x,4.85,-3.16),.078,110)
for j in range(12):
    rail((13.55,.18+j*.33,-3.16),(14.45,.18+j*.33,-3.16),.052,7)
rail((10,8,6),(21,8,6),.21,7)
for x in [16.9,19.1]:
    rail((x,5,6),(x,8,6),.064,4)
rail((16.8,5.2,6),(19.2,5.2,6),.67,4,16)
for j in range(12):
    rail((17+j*.17,5.2,6),(17.1+j*.17,5.2,6),.7,110,16)
wall(16,2,4,2.8,2.82,24)
group('Rescue winch')
# The drive building on the lip and transmitter tower.
terminal(44)
wall(-6,39,2,1,1.9,4)
display(-6,38.46)
for x in [-10,-8]:
    wall(x,42,1.66,4,2.4,7)
    for z in [41,42,43]:
        rail((x,2.3,z),(x,3.25,z),.39,110)
        rail((x,3.25,z),(-3,4.6,44),.14,4)
for z in [18,25,32]:
    for s in [-1,1]:
        rail((s*4,0,z),(s*4,3,z),.11,4)
        rail((s*4,3,z),(s*4,3.5,z),.14,63)
for s in [-1,1]:
    for j in range(7):
        rail((s*(1.5-j*.16),j*2,16),(-s*(1.34-j*.16),j*2+2,16),.077,110)
    rail((s*1.5,0,16),(s*.38,14,16),.11,4)
rail((0,14,16),(0,15,16),.2,63)
finish('anchorage')
(out/'anchorage.txt').write_text(''.join(' '.join(map(str,r))+'\n' for r in blocks))
section('Carrier')
casing(-1.62,-.32,-1.56,1.62,0,1.56,5,1.23)
for s in [-1,1]:
    casing(s*1.5-.1,0,-1.53,s*1.5+.1,.98,1.53,110,1.24)
    rail((s*1.5,1,-1.56),(s*1.5,1,1.56),.074,7)
    for z in [-1.46,1.46]:
        rail((s*1.5,0,z),(s*1.2,4.48,z),.08,4)
        rail((s*1.04,4.59,z),(s*1.36,4.59,z),.17,7)
# Rounded cabin with open boarding ends and overhead suspension yoke.
for s in [-1,1]:
    for end in [-1,1]:
        rail((s*1.48,.96,end*1.45),(s*1.45,2.56,end*1.46),.079,7)
        rail((s*1.45,2.56,end*1.46),(s*.96,2.94,end*1.46),.08,7)
        rail((s*.96,2.94,end*1.46),(0,2.94,end*1.46),.08,7)
    rail((s*1.46,2.54,-1.5),(s*1.46,2.54,1.5),.087,110)
    rail((s*1.54,.65,-1.5),(s*1.54,.65,1.5),.072,7)
    rail((s*.99,2.88,-1.5),(s*.99,2.88,1.5),.054,63)
    for z in [-.75,.75]:
        rail((s*1.4,3,z),(s*1.2,4.48,0),.122,4)
        rail((s*1.06,4.66,z),(s*1.34,4.66,z),.166,7,14)
    rail((s*1.2,4.49,-1.48),(s*1.2,4.49,1.48),.068,4)
    panel([(s*x,y,z) for x,y,z in [(1.46,2.54,-1.5),(.97,2.94,-1.5),(.97,2.94,1.5),(1.46,2.54,1.5)]],7)
casing(-1,2.94,-1.51,1,3.06,1.51,5,1.3)
finish('carrier')
section('Upper drive')
terminal(0)
finish('terminal')
section('Rescue shutter')
for z in [-3,0,3,6,9]:
    rail((13.2,4,z),(13.2,6.6,z),.084,4)
for j in range(10):
    y=4+j*.26
    casing(13.11,y,-3,13.29,y+.21,9,110 if j in (0,6) else 7,1.18)
finish('shutter')
b.ops.wm.save_as_mainfile(filepath=str(source/'Anchorage.blend'),compress=True)
