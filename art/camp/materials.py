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
panel=bake(h,paint+(grain*4+stains*5-20*np.exp(-d/12))[...,None],137+grain*8+wear*24,18+wear*179)
mass=noise(6,11)
fault=noise(25,5)+.3*noise(48,19)
stone=mass*6+np.abs(fault)*4+noise(51,74)*1.5+grain*.34
vein=np.exp(-abs(fault)*6)
rock=bake(stone,np.array([76,84,103])+(mass*12+grain*7+32*vein-17*(stone<0))[...,None],192+grain*8,grain*0)
for key,a,b in zip(['field','field-normal','field-orm'],panel,rock):
    Image.fromarray(np.clip(np.concatenate([a,b]),0,255).astype('uint8')).save(out/(key+'.png'))
# Dark plum flatlock knit. Two longitudinal seams, fine diagonal weave.
v,u=np.mgrid[:128,:128]
edge=np.minimum(abs(u-28),abs(u-98))
weave=1.7*np.sin((u+v)*np.pi/2)+rng.normal(0,1.4,u.shape)
cloth=weave+6*np.cos(u*np.pi/32)-9*(edge<=2)+16*(edge==1)*(v%4<3)
Image.fromarray(np.clip(np.array([64,55,78])+cloth[...,None],0,255).astype('uint8')).save(out/'thermal.png')
