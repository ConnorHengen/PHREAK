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
skin=np.full((128,128,3),[209.,145.,104.])
skin+=brush(0,95,68,110)*[19,19,18]
skin+=brush(58,66,34,21)*[13,-13,-7]
skin-=brush(48,106,34,14)*[64,60,48]
skin-=brush(48,118,31,12)*[24,29,23]
skin-=brush(0,52,15,6)*[34,33,25]
skin+=brush(0,76,7,24)*[16,18,14]
skin-=brush(0,23,25,5)*[27,22,19]
skin+=brush(48,86,27,8)*[19,15,9]
skin-=brush(53,33,17,26)*[15,17,14]
skin+=brush(0,17,13,5)*[18,17,13]
skin-=brush(4,165,120,29)*[44,38,36]
# Broad longitudinal highlights with a small amount of strand texture.
t=u+.042*np.sin(v*4+u*6)
ribbon=.46*np.sin(11*t)+.19*np.cos(23*t)+.07*np.cos(76*t)+.06*np.sin(177*t)
gloss=.32*np.exp(-((v-.32-.12*np.sin(t*4))/.13)**2)
ribbon+=.095*np.cos(92*t+np.sin(v*11))+.043*np.sin(255*t)
gloss+=.24*np.exp(-((v-.7+.08*np.sin(t*8))/.066)**2)
hair=np.array([187,130,52])+(ribbon+gloss)[...,None]*[65,72,50]
def wash(base,light):
    return np.array(base)+np.sin(v*np.pi)[...,None]*light
lash=wash([55,29,23],[12,6,4])
lip=wash([128,59,52],[53,20,20])
iris=wash([18,33,53],[18,37,43])
white=wash([174,160,149],[61,60,59])
image=np.vstack([np.hstack([skin,hair,lash]),np.hstack([lip,iris,white])])
Image.fromarray(np.clip(image,0,255).astype('uint8')).save(Path('assets/divide/mira-face.png'))
