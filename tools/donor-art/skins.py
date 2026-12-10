# skins.py: cut the reference picture (the look the panel must have) into one surface per part, the printed labels and
# controls painted out (our own are drawn on top). -> res/skin/M<k>.jpg (scale 2), CHASSIS.jpg, HEADER.jpg
import re, sys, numpy as np, cv2
REF = sys.argv[1]; SRC = sys.argv[2]; OUT = sys.argv[3]
S = 2
ref = cv2.imread(REF)                                         # BGR
ref = cv2.resize(ref, (1640 * S, 1170 * S), interpolation=cv2.INTER_LANCZOS4)
mods = ["M_OSC", "M_PM", "M_FLT", "M_ENV", "M_LFO", "M_MOD", "M_GLB", "M_DS", "M_CH", "M_LF", "M_DL", "M_RV", "M_SX", "M_MS", "M_DR", "M_PL"]
R = [(20, 84, 620, 340), (650, 84, 280, 340), (940, 84, 680, 340), (20, 434, 640, 210), (670, 434, 210, 210), (890, 434, 470, 210),
     (1370, 434, 250, 210), (20, 654, 140, 266), (170, 654, 240, 266), (420, 654, 170, 266), (600, 654, 260, 266), (870, 654, 240, 266),
     (1120, 654, 250, 266), (1380, 654, 240, 266), (20, 930, 600, 222), (630, 930, 990, 222)]
src = open(SRC).read()
ctrl = re.findall(r'\{\w+, Panel::(M_\w+), (\d+), (\d+), (\d+), (CK_\w+), "[^"]*"(?:, (\d+))?', src)
mask = np.zeros(ref.shape[:2], np.uint8)
for m, x, y, size, kind, w in ctrl:
    rx, ry, rw, rh = R[mods.index(m)]
    cx, cy, size = rx + int(x), ry + int(y), int(size)
    if kind == "CK_KNOB":
        cv2.circle(mask, (cx * S, cy * S), int(size * 0.62 * S), 255, -1)
        cv2.rectangle(mask, ((cx - 62) * S, (cy + size // 2 - 2) * S), ((cx + 62) * S, (cy + size // 2 + 36) * S), 255, -1)
    else:
        ww = int(w) if w else int(size * 1.5)
        cv2.rectangle(mask, ((cx - ww // 2 - 8) * S, (cy - size // 2 - 22) * S), ((cx + ww // 2 + 8) * S, (cy + size // 2 + 22) * S), 255, -1)
for (x, y, w, h) in R:                                        # the title row, the slot plate
    cv2.rectangle(mask, ((x + 4) * S, (y + 1) * S), ((x + w - 4) * S, (y + 34) * S), 255, -1)
# whatever else is printed: bright, grey text and lines (labels, group headings), dilated
hsv = cv2.cvtColor(ref, cv2.COLOR_BGR2HSV)
bright = ((hsv[..., 2] > 150) & (hsv[..., 1] < 90)).astype(np.uint8) * 255
mask |= cv2.dilate(bright, np.ones((13, 13), np.uint8))
yel = ((hsv[..., 0] >= 12) & (hsv[..., 0] <= 38) & (hsv[..., 1] > 80) & (hsv[..., 2] > 110)).astype(np.uint8) * 255
for (x, y, w, h) in R:   # printed yellow/orange labels; not on a plate that is ochre itself
    sl = (slice(y * S, (y + h) * S), slice(x * S, (x + w) * S))
    if yel[sl].mean() / 255 < 0.25:
        mask[sl] |= cv2.dilate(yel[sl], np.ones((9, 9), np.uint8))
rng = np.random.default_rng(3)
def heal(img, msk):
    """paint out the masked part of one crop: smooth colour from its surroundings, grain quilted from its clean parts"""
    h, w = msk.shape
    small = cv2.resize(img, (max(8, w // 4), max(8, h // 4)), interpolation=cv2.INTER_AREA)
    ms = cv2.resize(msk, (small.shape[1], small.shape[0]), interpolation=cv2.INTER_NEAREST)
    low = cv2.inpaint(small, ms, 8, cv2.INPAINT_TELEA)
    low = cv2.resize(low, (w, h), interpolation=cv2.INTER_CUBIC).astype(np.float32)
    low = cv2.GaussianBlur(low, (0, 0), 10)
    med = np.median(img[msk == 0].reshape(-1, 3), axis=0).astype(np.float32)
    d = cv2.distanceTransform((msk > 0).astype(np.uint8), cv2.DIST_L2, 5)
    wd = np.clip(d / (14 * S), 0, 1)[..., None] ** 1.5      # deep inside big holes: the plate's own average, no smeared light
    low = low * (1 - wd) + med * wd
    f = img.astype(np.float32)
    hf = f - cv2.GaussianBlur(f, (0, 0), 6)
    P = 48
    acc = np.zeros_like(hf); ws = np.zeros((h, w, 1), np.float32)
    w1 = np.sin(np.linspace(0, np.pi, P)) ** 2
    W2 = (w1[:, None] * w1[None, :])[..., None] + 1e-4
    cand = []
    gy = cv2.cvtColor(img, cv2.COLOR_BGR2GRAY).astype(np.float32)
    for _ in range(6000):
        x, y = rng.integers(0, max(1, w - P)), rng.integers(0, max(1, h - P))
        if msk[y:y + P, x:x + P].max() == 0:
            cand.append((float(gy[y:y + P, x:x + P].std()), x, y))
            if len(cand) > 300:
                break
    if not cand:
        return img
    lim = np.percentile([c[0] for c in cand], 55)          # plain grain only: no letters, plates or cables copied
    clean = [(x, y) for sd, x, y in cand if sd <= lim]
    ys, xs = np.nonzero(msk)
    for _ in range(int(len(ys) / (P * P) * 7) + 10):
        i = rng.integers(0, len(ys))
        cx, cy = xs[i] - P // 2, ys[i] - P // 2
        sx, sy = clean[rng.integers(0, len(clean))]
        x0, y0 = max(0, cx), max(0, cy)
        x1, y1 = min(w, cx + P), min(h, cy + P)
        if x1 <= x0 or y1 <= y0:
            continue
        pt = hf[sy + (y0 - cy):sy + (y1 - cy), sx + (x0 - cx):sx + (x1 - cx)]
        ww = W2[(y0 - cy):(y1 - cy), (x0 - cx):(x1 - cx)]
        if pt.shape[:2] != ww.shape[:2]:
            continue
        acc[y0:y1, x0:x1] += pt * ww; ws[y0:y1, x0:x1] += ww
    fill = low + acc / np.maximum(ws, 1e-3) * 1.15
    m3 = cv2.GaussianBlur(msk.astype(np.float32) / 255, (0, 0), 2.0)[..., None]
    return np.clip(f * (1 - m3) + fill * m3, 0, 255).astype(np.uint8)

outimg = ref.copy()
for k, (x, y, w, h) in enumerate(R):
    sl = (slice(y * S, (y + h) * S), slice(x * S, (x + w) * S))
    mk = mask[sl].copy()
    b = 9 * S                                             # its border (frame, stitches, screws) stays as drawn
    mk[:1 * S, :] = 0; mk[-b:, :] = 0; mk[:, :b] = 0; mk[:, -b:] = 0
    if k in (7, 9, 14):                                   # the picture's empty slots: as drawn, only its tag and arrows out
        mk = np.zeros_like(mk)
        tw = min(w - 16, 136)
        cv2.rectangle(mk, ((w // 2 - tw // 2) * S, (h - 82) * S), ((w // 2 + tw // 2) * S, (h - 30) * S), 255, -1)
        cv2.rectangle(mk, (8 * S, (h - 34) * S), ((w - 8) * S, (h - 6) * S), 255, -1)
        cv2.rectangle(mk, ((w // 3) * S, 2 * S), ((w - 6) * S, 38 * S), 255, -1)
    outimg[sl] = heal(ref[sl], mk)
for k, (x, y, w, h) in enumerate(R):
    cv2.imwrite(f"{OUT}/M{k}.jpg", outimg[y * S:(y + h) * S, x * S:(x + w) * S], [cv2.IMWRITE_JPEG_QUALITY, 88])
cv2.imwrite(f"{OUT}/HEADER.jpg", outimg[8 * S:76 * S, 12 * S:1628 * S], [cv2.IMWRITE_JPEG_QUALITY, 88])
cv2.imwrite(f"{OUT}/CHASSIS.jpg", cv2.resize(outimg, (1640, 1170), interpolation=cv2.INTER_AREA), [cv2.IMWRITE_JPEG_QUALITY, 85])
cv2.imwrite(f"{OUT}/_mask.png", mask)
cv2.imwrite(f"{OUT}/_all.jpg", cv2.resize(outimg, (1640, 1170)), [cv2.IMWRITE_JPEG_QUALITY, 80])
print("ok", len(ctrl))
