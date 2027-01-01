"""Bake twelve softshell, smoke mirror and black acetate material tiles."""
from pathlib import Path
from PIL import Image
import numpy as np

out = Path('assets/divide')
y,x = np.mgrid[:128,:128]
rng = np.random.default_rng(227)
colours = [(47,48,63),(31,163,171),(44,85,168),(174,42,46),
           (83,81,102),(110,48,142),(194,80,36),(181,140,52),
           (29,71,114),(46,95,83),(46,45,54),(202,211,224)]
sheets = np.zeros((3,512,512,3),dtype=np.uint8)
def put(i,base,height,rough,metal):
    a,b = i//4*128,i%4*128
    dy,dx = np.gradient(height)
    n = np.stack([-dx,dy,np.ones_like(dx)],axis=-1)
    n /= np.linalg.norm(n,axis=-1,keepdims=True)
    orm = np.stack([255-np.clip(-height*42,0,95),rough+0*x,metal+0*x],axis=-1)
    sheets[:,a:a+128,b:b+128] = np.clip([base,(n+1)*127.5,orm],0,255)
for i,c in enumerate(colours):
    seam = np.minimum(abs(x-12),abs(x-115))
    stitch = (seam==2)&(y%6<4)
    weave = np.cos((x+y)*np.pi/2)*.6+rng.normal(0,.5,x.shape)
    fold = np.sin(.19*y+.78*np.sin(.065*x)) * np.exp(-((y-95)/19)**2)
    # Pulled fabric around the hip, compression folds above the cuff.
    tension=(y-24-.32*abs(x-64)+4*np.sin(x*.07+i))
    fold+=1.35*np.sin(tension*.32)*np.exp(-(tension/16)**2)
    crease=y-107+.21*x+6*np.sin(x*.055)
    fold+=1.28*np.sin(.48*crease)*np.exp(-(crease/14)**2)
    fold+=.64*np.cos(x*.18+np.sin(y*.062+i)) * np.exp(-((y-60)/41)**2)
    h = weave*.055+fold*.46-.88*(seam<1)+.28*stitch
    tone = 1.7*weave+fold*16+stitch*25-13*(seam<1)+5*np.cos(.09*x)
    # Arced reinforcement above the patella, bar tacks at the pocket mouth.
    arc=np.abs(y-59-8*np.sin(np.pi*x/128))
    welt=np.abs(y-29-.18*x)
    band=(arc<1.3) | ((welt<1.7) & (x<60))
    h+=.44*band-.26*(arc<.6)
    tone+=band*14-(arc<.6)*26+8*np.exp(-((x-70)/23)**2)
    put(i,np.array(c)+tone[...,None],h,161+weave*5,0)
band = np.exp(-((y-37+.28*x)/15)**2)
sky = np.exp(-((x-77)/69)**2-((y-43)/60)**2)
put(12,[24,24,46]+sky[...,None]*[69,83,132]+band[...,None]*[70,70,62],0*x,39,182)
put(13,[13,12,21]+band[...,None]*[26,27,31],0*x,78,23)
for name,data in zip(['shell','shell-normal','shell-orm'],sheets):
    Image.fromarray(data).save(out/(name+'.png'))
