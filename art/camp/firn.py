"""Bake periodic wind-packed snow for the 128px world material slot."""
from pathlib import Path

import numpy as np
from PIL import Image

size = 128
rng = np.random.default_rng(624)
y, x = np.mgrid[:size, :size]
kx, ky = np.meshgrid(np.fft.fftfreq(size), np.fft.fftfreq(size))


def field(across, along):
    # Integer Fourier modes wrap in both axes, including the tilted wind bands.
    mask = np.exp(-((kx + .38 * ky) * across)**2 - ((ky - .38 * kx) * along)**2)
    plane = np.fft.ifft2(np.fft.fft2(rng.normal(size=x.shape)) * mask).real
    return (plane - plane.mean()) / plane.std()


dunes = field(32, 23)
wind = field(27, 7)
warp = field(19, 16)
ripple = np.sin(2*np.pi*(12*y-5*x)/size + 1.35*warp + .35*wind)
crust = field(6, 4)
height = 2.2*dunes + .48*wind + .17*ripple + .085*crust
slope = (np.roll(height, 1, 0) - np.roll(height, -1, 0)) * .5
grain = rng.normal(size=x.shape)
tone = 4*dunes + 3*wind + 16*slope + 1.5*crust + 2.3*grain
tone += np.maximum(grain - 1.82, 0)*14
snow = [215, 227, 242] + tone[..., None]*[1.14, 1, .66]
pixels = np.clip(snow.round(), 0, 255).astype('uint8')
for axis in (0, 1):
    delta = np.abs(np.roll(pixels.astype(float), 1, axis) - pixels)
    assert delta.take(0, axis=axis).mean() < 1.35 * delta.mean()
Image.fromarray(pixels).save(Path('assets/divide/firn.png'))
