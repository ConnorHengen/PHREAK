"""Bake two repeating 512x256 material strips. RGB, tangent normals, AO/roughness/metal."""
import numpy as np
from PIL import Image
from pathlib import Path
out=Path('assets/divide')
y,x=np.mgrid[:256,:512]
rng=np.random.default_rng(472)
def noise(a,b):
    base=rng.standard_normal((a,b))
    # Tile over both axes before interpolation.
    src=Image.fromarray(np.tile(base,(3,3)).astype('float32'))
    return np.array(src.resize((1536,768),Image.Resampling.BICUBIC))[256:512,512:1024]
def bake(height,colour,rough,metal):
    dx,dy=[(np.roll(height,1,i)-np.roll(height,-1,i))*.5 for i in (1,0)]
    n=np.stack([dx,-dy,np.ones_like(dx)],axis=2)
    n/=np.linalg.norm(n,axis=2,keepdims=True)
    horizon=0
    for a in range(8):
        angle=a*np.pi/4
        slope=np.zeros_like(height)
        for r in (1,2,4,8,16,32):
            other=np.roll(height,(round(r*np.sin(angle)),round(r*np.cos(angle))),(0,1))
            slope=np.maximum(slope,(other-height)/r)
        horizon+=np.arctan(slope)
    ao=255*(1-horizon/(4*np.pi))
    return colour,127.5*(n+1),np.stack([ao,rough,metal],axis=2)
grain=noise(256,512)
stains=noise(5,85)+.6*noise(17,124)
d=np.minimum.reduce([x%256,255-x%256,y,255-y])
bolt=np.hypot((x+64)%128-64,np.minimum(abs(y-13),abs(y-242)))
seam=(d<3)|(abs(y-184)<2)
wear=(grain+stains*.55>1.2+d*.085)|(bolt<4)
h=2.8*np.clip((d-2)/4,0,1)+.04*grain+1.6*(bolt<4)-1.5*seam
paint=np.where((y<177)[...,None],[184,195,187],[22,79,91])
paint=np.where((abs(y-165)<6)[...,None],[222,77,28],paint)
paint=np.where(wear[...,None],[94,85,74],paint)
paint=np.where(seam[...,None],[28,38,48],paint)
# Offset fastener seats, recessed access covers and polished bevels.
u=abs(x%256-127.5)
edge=np.maximum(u-96,abs(y-84)-49)
bevel=np.exp(-((edge+3)/1.8)**2)
groove=np.exp(-(edge/1.35)**2)
seat=np.exp(-((bolt-5)/1.2)**2)
scuff=np.clip((grain+.65*stains-.6)*.54,0,1)*(bevel+seat)
h+=.65*bevel-1.45*groove-.85*seat-.28*scuff
paint=paint+(grain*4+stains*5-20*np.exp(-d/12)+24*bevel-55*groove-40*seat)[...,None]
paint+=(np.array([176,164,137])-paint)*scuff[...,None]
panel=bake(h,paint,137+grain*8+wear*24+41*groove-37*bevel,
           np.maximum(18+wear*179,210*scuff))
cloth_rng=np.random.default_rng()
# Preserve the original knit noise stream independent of rock edits.
cloth_rng.bit_generator.state=rng.bit_generator.state
for shape in [(6,11),(25,5),(48,19),(51,74)]:cloth_rng.standard_normal(shape)
# Folded bands of gneiss separated by irregular, frost-filled joints.
mass=noise(6,11)
warp=4*noise(7,9)+1.2*noise(25,41)+.45*noise(68,85)
phase=(y+warp+6*np.sin(x*np.pi/128))*np.pi/16
beds=np.sin(phase)+.34*np.sin(3*phase+.7)+.14*np.sin(7*phase)
fissure=np.abs(noise(9,14)+.13*noise(27,43)+grain*.027)
fracture=np.exp(-6*fissure)
lip=np.exp(-abs(np.sin(phase)) * 8)
stone=mass*3+beds*2.6-4.3*fracture-1.4*lip+noise(60,92)*.68+grain*.2
frost=np.clip(.45*mass+.22*beds+.23*noise(28,36)-.39,0,1)
tone=mass*10+grain*6+beds*16-39*fracture-13*lip+86*frost
# Ice gathers on upward-facing rock lips. Smooth the microrelief under glaze.
glaze=frost*np.clip(.52+.45*(np.roll(stone,1,0)-stone),0,1)
stone+=glaze*(.9-.2*grain)
rock=bake(stone,np.array([91,95,108])+tone[...,None]+glaze[...,None]*[8,16,22],
          188+grain*6-frost*36-56*glaze,grain*0)
for key,a,b in zip(['field','field-normal','field-orm'],panel,rock):
    Image.fromarray(np.clip(np.concatenate([a,b]),0,255).astype('uint8')).save(out/(key+'.png'))
# Dark plum flatlock knit. Two longitudinal seams, fine diagonal weave.
v,u=np.mgrid[:128,:128]
edge=np.minimum(abs(u-28),abs(u-98))
weave=1.7*np.sin((u+v)*np.pi/2)+cloth_rng.normal(0,1.4,u.shape)
cloth=weave+3*np.cos(u*np.pi/32)-9*(edge<=2)+16*(edge==1)*(v%4<3)
Image.fromarray(np.clip(np.array([61,52,73])+cloth[...,None],0,255).astype('uint8')).save(out/'thermal.png')
