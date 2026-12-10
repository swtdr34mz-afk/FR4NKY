# moogknob.py OUTPREFIX size frames [seed] : a fluted glossy black knob with a brushed aluminium cap (the classic synth
# knob), seen a little from the front, rendered at every position of its 300 degree travel -> PREFIX.jpg strip + PREFIX_mask.png
import sys, math, numpy as np
from PIL import Image, ImageDraw, ImageFilter
OUT, SZ, NF = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
seed = int(sys.argv[4]) if len(sys.argv) > 4 else 1
rng = np.random.default_rng(seed)
SS = 4; N = SZ * SS
cx, R = 0.5 * N, 0.30 * N            # body radius
t = float(__import__("os").environ.get("TILT", "0.50"))   # how flat a horizontal circle looks (the view's tilt)
ytop, H = float(__import__("os").environ.get("YT", "0.34")) * N, float(__import__("os").environ.get("HB", "0.33")) * N          # the top's centre, the body's height
LOBES, AMP = 8, 0.06
light = np.array([-0.55, -0.45, 0.70]); light /= np.linalg.norm(light)
view = np.array([0, -0.45, 0.89]); view /= np.linalg.norm(view)

def rad(th, ph):
    return R * (1 + AMP * np.cos(LOBES * (th - ph)))

# the brushed aluminium (concentric scratches), made once
yy, xx = np.mgrid[0:N, 0:N].astype(np.float32)
def brushed():
    r = np.hypot((xx - cx), (yy - ytop) / t)
    a = np.arctan2((yy - ytop) / t, xx - cx)
    rings = np.sin(r * 0.9 + rng.normal(0, 1, 1)[0]) * 0.5 + 0.5
    noise = rng.normal(0, 1, 4096).astype(np.float32)
    ri = np.clip(r.astype(int), 0, 4095)
    fine = noise[ri] * 0.06 + noise[(ri * 7) % 4096] * 0.04
    # the brushed metal's cross of light: brightest where the brushing runs across the light
    la = math.atan2(-0.45, -0.55)
    cross = np.cos(2 * (a - la)) ** 8 * 0.30 + np.cos(2 * (a - la - 0.25)) ** 30 * 0.25
    v = 0.58 + cross + fine + 0.04 * rings - 0.10 * (r / (R * 0.75))
    return np.clip(v, 0, 1.2)
ALU = brushed()

soft = [(np.array([-0.75, -0.25, 0.62]), 0.85, 40), (np.array([0.80, -0.20, 0.56]), 0.35, 60), (np.array([-0.2, -0.3, 0.93]), 0.12, 8)]
def shade(n, base, gloss=1.0):
    d = max(0.0, float(n @ light))
    out = base * (0.3 + 0.7 * d)
    for L, k, e in soft:                       # softboxes mirrored in the black lacquer
        L = L / np.linalg.norm(L)
        h = L + view; h /= np.linalg.norm(h)
        out += max(0.0, float(n @ h)) ** e * k * gloss
    return out

frames = []
masks = []
for f in range(NF):
    ph = math.radians(-150 + 300 * f / (NF - 1))   # the pointer: from 7 o'clock to 5 o'clock
    img = Image.new('RGB', (N, N), (0, 0, 0)); m = Image.new('L', (N, N), 0)
    dr = ImageDraw.Draw(img); dm = ImageDraw.Draw(m)
    # the flared foot: a low ring wider than the body
    ths = np.linspace(-math.pi / 2, math.pi / 2, 240)
    yb = ytop + H
    for i in range(len(ths) - 1):
        a0, a1 = ths[i], ths[i + 1]
        r0, r1 = R * 1.16, R * 1.16
        p = [(cx + r0 * math.sin(a0) * 1.0, yb + t * r0 * math.cos(a0) - 0.02 * N),
             (cx + r1 * math.sin(a1), yb + t * r1 * math.cos(a1) - 0.02 * N),
             (cx + r1 * math.sin(a1), yb + t * r1 * math.cos(a1) + 0.035 * N),
             (cx + r0 * math.sin(a0), yb + t * r0 * math.cos(a0) + 0.035 * N)]
        n = np.array([math.sin(a0), -0.35, math.cos(a0)]); n /= np.linalg.norm(n)
        c = shade(n, 0.03, 1.0)
        v = int(np.clip(c, 0, 1) * 255)
        dr.polygon(p, fill=(v, v, v)); dm.polygon(p, fill=255)
    # the foot's top (a flat glossy ring seen from above)
    pts = [(cx + R * 1.16 * math.cos(a), yb - 0.02 * N + t * R * 1.16 * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 200)]
    dr.polygon(pts, fill=(14, 14, 15)); dm.polygon(pts, fill=255)
    # the fluted body: front half, strip by strip
    ths = np.linspace(-math.pi / 2, math.pi / 2, 480)
    for i in range(len(ths) - 1):
        a0, a1 = ths[i], ths[i + 1]
        r0, r1 = rad(a0, ph), rad(a1, ph)
        p = [(cx + r0 * math.sin(a0), ytop + t * r0 * math.cos(a0)), (cx + r1 * math.sin(a1), ytop + t * r1 * math.cos(a1)),
             (cx + r1 * 1.07 * math.sin(a1), yb + t * r1 * 1.07 * math.cos(a1)), (cx + r0 * 1.07 * math.sin(a0), yb + t * r0 * 1.07 * math.cos(a0))]
        dr_dth = -R * AMP * LOBES * math.sin(LOBES * (a0 - ph))
        # outward normal of r(th) in the horizontal plane, then a little up for the taper
        nx = r0 * math.sin(a0) - dr_dth * math.cos(a0)
        nz = r0 * math.cos(a0) + dr_dth * math.sin(a0)
        n = np.array([nx, -0.22 * R, nz]); n /= np.linalg.norm(n)
        c = shade(n, 0.035, 1.0)
        v = int(np.clip(c, 0, 1) * 255)
        dr.polygon(p, fill=(v, v, int(v * 1.02) if v < 250 else v)); dm.polygon(p, fill=255)
    # the top: the fluted rim (glossy black), then the aluminium cap in it
    rim = [(cx + rad(a, ph) * math.cos(a), ytop + t * rad(a, ph) * math.sin(a)) for a in np.linspace(0, 2 * math.pi, 400)]
    dr.polygon(rim, fill=(22, 22, 24)); dm.polygon(rim, fill=255)
    arr = np.asarray(img).astype(np.float32) / 255
    # the rim's own gloss: a soft band where it faces the light, and its bright lip
    rr = np.hypot(xx - cx, (yy - ytop) / t); aa = np.arctan2((yy - ytop) / t, xx - cx)
    rimz = (rr < rad(aa, ph)) & (rr > R * 0.78)
    lip = np.clip(1 - np.abs(rr - R * 0.80) / (0.025 * N), 0, 1) * (0.25 + 0.6 * np.clip(-np.sin(aa) * 0.8 - np.cos(aa) * 0.5, 0, 1))
    # the fluted rim slopes down and out: each flute catches the lamp on its own side
    drd = -R * AMP * LOBES * np.sin(LOBES * (aa - ph))
    an = aa - np.arctan2(drd, rad(aa, ph))          # where the rim's surface faces, round the knob
    la = math.atan2(-0.45, -0.55)
    facing = np.cos(an - la)
    band = np.clip(facing, 0, 1) ** 4 * 0.55 + np.clip(facing, 0, 1) ** 30 * 0.6 + np.clip(-facing, 0, 1) ** 6 * 0.08
    # brighter towards its outer edge (more slope), dark in the flutes' valleys
    out = np.clip((rr - R * 0.78) / (R * 0.25), 0, 1)
    valley = 0.75 + 0.25 * np.cos(LOBES * (aa - ph))
    arr[rimz] += (lip[rimz] + band[rimz] * out[rimz] * valley[rimz])[:, None]
    cap = rr < R * 0.76
    alu = ALU * (0.92 + 0.08 * np.cos(aa - ph) * 0)          # (the light stays, the cap turns under it)
    arr[cap] = np.stack([alu[cap] * 0.97, alu[cap] * 0.98, alu[cap]], 1)
    # the cap's bevel: dark ring at its edge
    edge = np.clip(1 - np.abs(rr - R * 0.765) / (0.012 * N), 0, 1)
    arr *= (1 - 0.5 * edge)[..., None]
    img = Image.fromarray(np.clip(arr * 255, 0, 255).astype(np.uint8))
    dr = ImageDraw.Draw(img)
    # the pointer: a white dot on the rim
    pa = ph - math.pi / 2
    px, py = cx + R * 1.04 * math.cos(pa), ytop + t * R * 1.04 * math.sin(pa)
    d = 0.022 * N
    dr.ellipse([px - d, py - d * t * 1.3, px + d, py + d * t * 1.3], fill=(238, 236, 228))
    img = img.resize((SZ, SZ), Image.LANCZOS)
    mm = m.filter(ImageFilter.GaussianBlur(SS * 0.6)).resize((SZ, SZ), Image.LANCZOS)
    frames.append(img); masks.append(mm)
strip = Image.new('RGB', (SZ * NF, SZ))
for i, fr in enumerate(frames):
    strip.paste(fr, (i * SZ, 0))
strip.save(OUT + '.jpg', quality=92)
masks[0].save(OUT + '_mask.png')
print('ok', OUT)
