# pcb.py -> out/PCB_board.jpg: an old lab circuit board (FR4, copper traces, pads, parts), corroded, burnt, dusty.
# Used inside empty slots, under broken corners and as the chassis between the parts. Seamless (wrap-drawn).
import numpy as np, cv2
W, H = 2048, 1024
rng = np.random.default_rng(42)

def fbm(w, h, oct0=2, octs=6, pers=0.55):
    acc = np.zeros((h, w), np.float32); amp = 1; tot = 0
    for o in range(oct0, oct0 + octs):
        n = 2 ** o
        g = rng.standard_normal((n // 2 + 1, n)).astype(np.float32)
        g = np.tile(g, (3, 3))
        up = cv2.resize(g, (w * 3, h * 3), interpolation=cv2.INTER_CUBIC)[h:2 * h, w:2 * w]
        acc += up * amp; tot += amp; amp *= pers
    a = acc / tot; a -= a.min(); return a / a.max()

# canvas 3x wide for wrap drawing, folded back at the end
C = np.zeros((H, W, 3), np.float32)
base = fbm(W, H, 3, 6)
fr4 = np.array([38, 62, 44], np.float32)          # dark solder-mask green (RGB)
C[:] = fr4 * (0.75 + 0.5 * base[..., None])
# weave of the glass fibre, faint
yy, xx = np.mgrid[0:H, 0:W]
C *= (1 + 0.03 * np.sin(xx * 0.9) * np.sin(yy * 0.9))[..., None]

layer = np.zeros((H, W), np.uint8)               # copper mask
def wline(img, p, q, w):
    for dx in (-W, 0, W):
        for dy in (-H, 0, H):
            cv2.line(img, (int(p[0] + dx), int(p[1] + dy)), (int(q[0] + dx), int(q[1] + dy)), 255, w, cv2.LINE_AA)
def wcircle(img, c, r, val, th=-1):
    for dx in (-W, 0, W):
        for dy in (-H, 0, H):
            cv2.circle(img, (int(c[0] + dx), int(c[1] + dy)), int(r), val, th, cv2.LINE_AA)

pads = []
# traces: bundles of parallel Manhattan/45° runs
for b in range(70):
    x, y = rng.uniform(0, W), rng.uniform(0, H)
    nlines = rng.integers(1, 9); gap = rng.uniform(7, 12); w = int(rng.integers(2, 5))
    d = rng.integers(0, 4) * np.pi / 2
    segs = []
    for s in range(rng.integers(2, 6)):
        ln = rng.uniform(40, 260)
        segs.append((d, ln))
        d += rng.choice([-np.pi / 4, np.pi / 4, -np.pi / 2, np.pi / 2, 0])
    for k in range(nlines):
        px, py = x + np.cos(segs[0][0] + np.pi / 2) * k * gap, y + np.sin(segs[0][0] + np.pi / 2) * k * gap
        for dd, ln in segs:
            qx, qy = px + np.cos(dd) * ln, py + np.sin(dd) * ln
            wline(layer, (px, py), (qx, qy), w)
            px, py = qx, qy
        pads.append((px % W, py % H, rng.uniform(4, 7)))
# pads and vias, rows of IC pins
for i in range(500):
    pads.append((rng.uniform(0, W), rng.uniform(0, H), rng.uniform(2.5, 5)))
for (px, py, r) in pads:
    wcircle(layer, (px, py), r + 2, 255)
# ground planes
for i in range(10):
    x, y = rng.uniform(0, W), rng.uniform(0, H); w_, h_ = rng.uniform(80, 260), rng.uniform(60, 200)
    for dx in (-W, 0, W):
        for dy in (-H, 0, H):
            cv2.rectangle(layer, (int(x + dx), int(y + dy)), (int(x + w_ + dx), int(y + h_ + dy)), 255, -1)

cu = layer.astype(np.float32) / 255
ox = fbm(W, H, 2, 6, 0.6)
tarn = fbm(W, H, 5, 5, 0.7)
copper = np.array([150, 92, 52], np.float32) * (0.45 + 0.8 * ox[..., None]) * (0.7 + 0.5 * tarn[..., None])   # tarnished copper (under the mask: duller)
masked = np.array([70, 92, 60], np.float32)
under = rng.random() < 2
# most traces under green mask, some bare copper (mask worn off)
bare = (fbm(W, H, 2, 5) > 0.62).astype(np.float32)
trace_col = masked * (1 - bare[..., None]) + copper * bare[..., None]
# raised trace: a little lighter at its top edge
C = C * (1 - cu[..., None]) + trace_col * cu[..., None]
emb = cv2.filter2D(cu, -1, np.array([[1, 0, 0], [0, 0, 0], [0, 0, -1]], np.float32))
C += emb[..., None] * 25

# holes and solder on the pads
for (px, py, r) in pads:
    if rng.random() < 0.5:
        for dx in (-W, 0, W):
            for dy in (-H, 0, H):
                cv2.circle(C, (int(px + dx), int(py + dy)), int(r + 1), (150, 145, 135), -1, cv2.LINE_AA)
    for dx in (-W, 0, W):
        for dy in (-H, 0, H):
            cv2.circle(C, (int(px + dx), int(py + dy)), max(1, int(r * 0.45)), (12, 12, 10), -1, cv2.LINE_AA)

def comp_draw(fn):
    for dx in (-W, 0, W):
        for dy in (-H, 0, H):
            fn(dx, dy)
# parts: ICs, resistors, electrolytic caps, ceramic caps, a coil
for i in range(26):                              # ICs
    x, y = rng.uniform(0, W), rng.uniform(0, H); w_, h_ = rng.uniform(50, 150), rng.uniform(22, 40)
    if rng.random() < 0.5: w_, h_ = h_, w_
    def f(dx, dy):
        cv2.rectangle(C, (int(x + dx + 3), int(y + dy + 5)), (int(x + w_ + dx + 3), int(y + h_ + dy + 5)), (8, 8, 8), -1)
        cv2.rectangle(C, (int(x + dx), int(y + dy)), (int(x + w_ + dx), int(y + h_ + dy)), (28, 28, 30), -1)
        cv2.rectangle(C, (int(x + dx), int(y + dy)), (int(x + w_ + dx), int(y + h_ + dy)), (55, 55, 58), 1)
        n = int(max(w_, h_) / 9)
        for k in range(n):
            if w_ > h_:
                px = int(x + dx + 5 + k * (w_ - 10) / max(1, n - 1))
                cv2.line(C, (px, int(y + dy - 5)), (px, int(y + dy)), (170, 165, 150), 2)
                cv2.line(C, (px, int(y + h_ + dy)), (px, int(y + h_ + dy + 5)), (170, 165, 150), 2)
            else:
                py = int(y + dy + 5 + k * (h_ - 10) / max(1, n - 1))
                cv2.line(C, (int(x + dx - 5), py), (int(x + dx), py), (170, 165, 150), 2)
                cv2.line(C, (int(x + w_ + dx), py), (int(x + w_ + dx + 5), py), (170, 165, 150), 2)
    comp_draw(f)
for i in range(60):                              # resistors with colour bands
    x, y = rng.uniform(0, W), rng.uniform(0, H); vert = rng.random() < 0.5
    body = (196, 172, 128) if rng.random() < 0.6 else (90, 140, 190)
    bands = [tuple(int(v) for v in rng.choice([(150, 40, 30), (30, 30, 30), (200, 120, 40), (150, 110, 60), (200, 180, 60)])) for _ in range(4)]
    def f(dx, dy):
        a = (int(x + dx), int(y + dy)); b = (int(x + dx + (0 if vert else 34)), int(y + dy + (34 if vert else 0)))
        cv2.line(C, a, b, (160, 155, 145), 2)
        c0 = (int(x + dx + (0 if vert else 9)), int(y + dy + (9 if vert else 0)))
        c1 = (int(x + dx + (0 if vert else 25)), int(y + dy + (25 if vert else 0)))
        cv2.line(C, c0, c1, body, 8, cv2.LINE_AA)
        for k, bc in enumerate(bands):
            t = 11 + k * 4
            p = (int(x + dx + (0 if vert else t)), int(y + dy + (t if vert else 0)))
            q = (int(p[0] + (0 if vert else 1)), int(p[1] + (1 if vert else 0)))
            cv2.line(C, (p[0] - (4 if vert else 0), p[1] - (0 if vert else 4)), (q[0] + (4 if vert else 0), q[1] + (0 if vert else 4)), bc, 2)
    comp_draw(f)
for i in range(30):                              # electrolytic caps: seen from above, the cross in the can
    x, y = rng.uniform(0, W), rng.uniform(0, H); r = rng.uniform(9, 22)
    sleeve = tuple(int(v) for v in rng.choice([(40, 70, 150), (30, 30, 34), (110, 40, 40)]))
    def f(dx, dy):
        c = (int(x + dx), int(y + dy))
        cv2.circle(C, (c[0] + 3, c[1] + 5), int(r), (6, 6, 6), -1, cv2.LINE_AA)
        cv2.circle(C, c, int(r), sleeve, -1, cv2.LINE_AA)
        cv2.circle(C, c, int(r * 0.8), (168, 168, 160), -1, cv2.LINE_AA)
        cv2.line(C, (c[0] - int(r * 0.5), c[1]), (c[0] + int(r * 0.5), c[1]), (90, 90, 85), 1)
        cv2.line(C, (c[0], c[1] - int(r * 0.5)), (c[0], c[1] + int(r * 0.5)), (90, 90, 85), 1)
    comp_draw(f)
for i in range(50):                              # ceramic caps
    x, y = rng.uniform(0, W), rng.uniform(0, H); r = rng.uniform(4, 7)
    def f(dx, dy):
        cv2.circle(C, (int(x + dx), int(y + dy)), int(r), (200, 120, 50), -1, cv2.LINE_AA)
    comp_draw(f)
for i in range(4):                               # copper coils
    x, y = rng.uniform(0, W), rng.uniform(0, H)
    def f(dx, dy):
        for k in range(7):
            cv2.ellipse(C, (int(x + dx + k * 5), int(y + dy)), (6, 14), 0, 0, 360, (190, 110, 50), 2, cv2.LINE_AA)
    comp_draw(f)

# the years: rust bloom, verdigris, burnt patches, dust, scratches, fingerprints of solder flux
rust = fbm(W, H, 2, 7, 0.62)
grain = rng.random((H, W)).astype(np.float32)
grain = cv2.GaussianBlur(grain, (0, 0), 0.8)
rmask = np.clip((rust + 0.15 * (grain - 0.5) - 0.56) * 9, 0, 1)
rcol = np.array([128, 62, 22], np.float32) * (0.45 + 0.9 * fbm(W, H, 5, 5, 0.75)[..., None]) * (0.75 + 0.5 * grain[..., None])
C = C * (1 - 0.75 * rmask[..., None]) + rcol * 0.75 * rmask[..., None]
verd = np.clip((fbm(W, H, 3, 6) - 0.66) * 5, 0, 1) * cu
C = C * (1 - 0.6 * verd[..., None]) + np.array([70, 130, 110], np.float32) * 0.6 * verd[..., None]
for i in range(5):                               # burns: charred centre, brown halo, blistered edge
    x, y = rng.uniform(0, W), rng.uniform(0, H); r = rng.uniform(40, 110)
    d = np.hypot(((xx - x + W / 2) % W) - W / 2, ((yy - y + H / 2) % H) - H / 2)
    edge = r * (0.8 + 0.4 * fbm(W, H, 3, 4))
    core = np.clip((1 - d / edge) * 6 + (grain - 0.5) * 2, 0, 1)
    halo = np.clip((1 - d / (edge * 1.45)) * 3, 0, 1) * (1 - core)
    char = np.array([18, 14, 11], np.float32) * (0.6 + 1.2 * grain[..., None])
    C = C * (1 - 0.95 * core[..., None]) + char * 0.95 * core[..., None]
    C = C * (1 - 0.55 * halo[..., None]) + np.array([70, 40, 18], np.float32) * 0.55 * halo[..., None]
    lip = np.clip(1 - np.abs(d - edge) / 3.0, 0, 1) * (grain > 0.45)
    C = C * (1 - 0.6 * lip[..., None]) + np.array([150, 110, 70], np.float32) * 0.6 * lip[..., None]
dust = fbm(W, H, 3, 7, 0.6)
lum = C.mean(axis=2).astype(np.float32)
edges = cv2.GaussianBlur((np.abs(cv2.Laplacian(lum, cv2.CV_32F)) > 25).astype(np.float32), (0, 0), 4)
dmask = np.clip((dust - 0.4) * 1.5 + edges * 0.5 + (grain - 0.5) * 0.4, 0, 1) * 0.5
C = C * (1 - dmask[..., None]) + np.array([150, 146, 136], np.float32) * dmask[..., None]
fl = (rng.random((H, W)) > 0.996).astype(np.float32)
fl = cv2.GaussianBlur(fl, (0, 0), 1.3) * 6
C = C * (1 - 0.5 * np.clip(fl, 0, 1)[..., None]) + 170 * 0.5 * np.clip(fl, 0, 1)[..., None]
SC = np.zeros((H, W), np.float32)
for i in range(120):
    x, y = rng.uniform(0, W), rng.uniform(0, H); a = rng.uniform(0, np.pi); l = rng.gamma(2, 20)
    cv2.line(SC, (int(x), int(y)), (int(x + np.cos(a) * l), int(y + np.sin(a) * l)), float(rng.uniform(0.15, 0.4)), 1, cv2.LINE_AA)
C += SC[..., None] * 90
C += (grain[..., None] - 0.5) * 14
lumc = C.mean(axis=2, keepdims=True)
C = C * 0.85 + lumc * 0.15
C = cv2.GaussianBlur(C, (0, 0), 0.6)
C *= (0.85 + 0.3 * fbm(W, H, 1, 3)[..., None])
cv2.imwrite('/home/claude/kgo/out/PCB_board.jpg', np.clip(C, 0, 255).astype(np.uint8)[:, :, ::-1], [cv2.IMWRITE_JPEG_QUALITY, 86])
