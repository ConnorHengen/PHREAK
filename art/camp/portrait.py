"""Bake Mira's six facial material swatches in game tile order (26–31)."""
from pathlib import Path
import numpy as np
from PIL import Image

y,x=np.mgrid[:128,:128]/127
u=(x-.06)/.88
v=(y-.06)/.88
# Face UVs are projected in the original head bind plane in millimetres.
a=abs((u-.5)*276)
h=(1-v)*276-18
def brush(cx,cy,w,r):
    return np.exp(-((a-cx)/w)**2-((h-cy)/r)**2)[...,None]
skin=np.full((128,128,3),[217.,154.,112.])
skin+=brush(0,95,68,110)*[19,19,18]
skin+=brush(58,66,34,21)*[13,-13,-7]
skin-=brush(42,131,34,14)*[51,47,40]
skin-=brush(42,143,31,12)*[24,29,23]
skin-=brush(0,70,15,6)*[34,33,25]
skin+=brush(0,95,6,20)*[11,12,9]
skin-=brush(10,89,6,13)*[12,10,8]
skin+=brush(0,84,7,5)*[9,8,6]
skin-=brush(0,44,25,5)*[27,22,19]
skin+=brush(48,108,27,8)*[11,8,5]
skin-=brush(53,33,17,26)*[15,17,14]
skin+=brush(0,17,13,5)*[18,17,13]
skin-=brush(4,198,120,29)*[44,38,36]
# Soft occlusion from the dense brow, lips, nose and overhanging hair.
shadow=np.fromfile("art/camp/portrait.ao",dtype=np.uint8).reshape(128,128)/255.
soft=sum(np.roll(shadow,(j,i),(0,1)) for j in (-1,0,1) for i in (-1,0,1))/9
skin-=soft[...,None]*[54,48,40]
# Broad longitudinal highlights with a small amount of strand texture.
t=u+.027*np.sin(v*4+u*6)
ribbon=.26*np.sin(11*t)+.19*np.cos(23*t)+.07*np.cos(76*t)+.06*np.sin(177*t)
gloss=.32*np.exp(-((v-.32-.12*np.sin(t*4))/.13)**2)
ribbon+=.095*np.cos(92*t+np.sin(v*11))+.092*np.sin(255*t)+.067*np.cos(339*t+np.sin(v*8))
gloss+=.24*np.exp(-((v-.7+.08*np.sin(t*8))/.066)**2)
hair=np.array([191,135,53])+(ribbon+gloss)[...,None]*[65,72,50]
def wash(base,light):
    return np.array(base)+np.sin(v*np.pi)[...,None]*light
lash=wash([55,29,23],[12,6,4])
lip=wash([142,62,50],[63,35,28])
iris=wash([12,27,49],[28,65,80])
white=wash([146,134,126],[52,50,49])
image=np.vstack([np.hstack([skin,hair,lash]),np.hstack([lip,iris,white])])
Image.fromarray(np.clip(image,0,255).astype('uint8')).save(Path('assets/divide/mira-face.png'))
