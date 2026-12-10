# moogtop.py OUTPREFIX size frames [seed] : the classic fluted synth knob seen from above (after a reference photo):
# a broad glossy black skirt with fine ribs, the fluted body inside it, a big brushed-aluminium cap a hair off-centre
# (the slight view from the front), a white dot on the skirt -> PREFIX.jpg strip (all positions) + PREFIX_mask.png
import sys, math, numpy as np
from PIL import Image
OUT, SZ, NF = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
seed = int(sys.argv[4]) if len(sys.argv) > 4 else 1
rng = np.random.default_rng(seed)
SS = 3; N = SZ * SS
yy, xx = np.mgrid[0:N, 0:N].astype(np.float32)
c0 = N * 0.5
Ro = N * 0.47                                     # the skirt's edge
X, Y = (xx - c0) / Ro, (yy - c0) / Ro             # unit: the skirt's radius
r = np.hypot(X, Y); a = np.arctan2(Y, X)
LA = math.atan2(-0.6, -0.8)                       # the lamp: upper left
noise = rng.normal(0, 1, 8192).astype(np.float32)

def frame(ph):
    img = np.zeros((N, N, 3), np.float32)
    # the skirt: glossy black, fine radial ribs, the lamp's broad reflection on its upper left, a rim light lower right
    ribs = 0.5 + 0.5 * np.cos(40 * (a - ph)) ** 8
    face = np.cos(a - LA)
    sk = 0.035 + 0.025 * ribs + np.clip(face, 0, 1) ** 4 * 0.16 + np.clip(-face, 0, 1) ** 8 * 0.06
    edge = np.clip((r - 0.93) / 0.07, 0, 1)
    sk = sk * (1 - 0.6 * edge) + (0.10 + np.clip(face, 0, 1) ** 2 * 0.30) * np.exp(-((r - 0.955) / 0.018) ** 2)
    img[:] = sk[..., None]
    # the fluted body: seven lobes, each flute's slope catching the lamp on its own side
    rb = 0.86 * (1 + 0.035 * np.cos(7 * (a - ph)))
    body = r < rb
    drd = -0.86 * 0.035 * 7 * np.sin(7 * (a - ph))
    an = a - np.arctan2(drd, rb)
    f2 = np.cos(an - LA)
    slope = np.clip((r - 0.64) / (rb - 0.64), 0, 1)
    bv = 0.03 + slope * (np.clip(f2, 0, 1) ** 2 * 0.22 + np.clip(f2, 0, 1) ** 25 * 0.45 + np.clip(-f2, 0, 1) ** 4 * 0.05) + 0.06 * np.clip(f2, 0, 1)
    bv += np.exp(-((r - rb + 0.02) / 0.025) ** 2) * (0.05 + 0.22 * np.clip(f2, 0, 1) ** 2)   # the lobes' bright lip
    img[body] = bv[body][:, None]
    img *= (1 - 0.7 * np.exp(-((r - rb - 0.012) / 0.012) ** 2))[..., None]   # the step down from the body to the skirt
    # the shadow the body throws on the skirt (lower right)
    sh = np.clip(1 - np.abs(r - rb - 0.02) / 0.05, 0, 1) * np.clip(-face, 0, 1) * (~body)
    img *= (1 - 0.5 * sh)[..., None]
    # the cap: a little up and right of the middle, big, bright brushed aluminium, a thin black ring round it
    cx, cy = 0.035, -0.04
    rc = np.hypot(X - cx, Y - cy); ac = np.arctan2(Y - cy, X - cx)
    ring = (rc < 0.66) & (rc >= 0.625)
    img[ring] = (0.03 + 0.25 * np.clip(np.cos(ac - LA), 0, 1) ** 6)[ring][:, None]
    cap = rc < 0.625
    ri = np.clip((rc * Ro * 1.3).astype(int), 0, 8190)
    brush = (noise[ri] + noise[ri + 1]) * 0.025
    conic = 0.30 * np.cos(ac) ** 2 + 0.06 * np.cos(ac - LA)
    cv = 0.58 + conic + brush * 1.5 - 0.06 * (rc / 0.625) ** 4
    img[cap] = np.stack([cv * 0.98, cv * 0.99, cv], -1)[cap]
    # the pointer: a white dot on the skirt, between the lobes and the edge
    pa = ph - math.pi / 2
    dx, dy = 0.80 * math.cos(pa), 0.80 * math.sin(pa)
    dot = np.clip(1 - (np.hypot(X - dx, Y - dy) - 0.03) / 0.012, 0, 1)
    img = img * (1 - dot[..., None]) + np.array([0.93, 0.92, 0.88]) * dot[..., None]
    return img

alpha = np.clip(1 - (r - 0.985) / 0.02, 0, 1)
strip = Image.new('RGB', (SZ * NF, SZ))
for f in range(NF):
    ph = math.radians(-150 + 300 * f / (NF - 1))
    im = Image.fromarray(np.clip(frame(ph) * 255, 0, 255).astype(np.uint8)).resize((SZ, SZ), Image.LANCZOS)
    strip.paste(im, (f * SZ, 0))
strip.save(OUT + '.jpg', quality=92)
Image.fromarray((alpha * 255).astype(np.uint8)).resize((SZ, SZ), Image.LANCZOS).save(OUT + '_mask.png')
print('ok', OUT)
