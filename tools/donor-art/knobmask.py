# knobmask.py strip.png out_mask.png : the knob's own outline from its strip: the cap's ring (found as a circle) and
# the knurled skirt under it down to its foot; not the panel round it, nor the printed ticks
import sys, numpy as np, cv2
a = cv2.imread(sys.argv[1]); h = a.shape[0]; n = a.shape[1] // h
f = np.median(np.stack([a[:, i * h:(i + 1) * h] for i in range(n)]), 0).astype(np.uint8)
g = cv2.cvtColor(f, cv2.COLOR_BGR2GRAY)
c = cv2.HoughCircles(cv2.GaussianBlur(g, (5, 5), 1.2), cv2.HOUGH_GRADIENT, 1, h, param1=80, param2=20, minRadius=int(h * float(__import__("os").environ.get("RMIN", "0.26"))), maxRadius=int(h * 0.36))
cx, cy, r = c[0][0]
r += h / 128 * 1.0
S = 4; m = np.zeros((h * S, h * S), np.uint8)
foot = cy + r * 1.66
cv2.circle(m, (int(cx * S), int(cy * S)), int(r * S), 255, -1, cv2.LINE_AA)
cv2.rectangle(m, (int((cx - r) * S), int(cy * S)), (int((cx + r) * S), int((foot - r * 0.22) * S)), 255, -1)
cv2.ellipse(m, (int(cx * S), int((foot - r * 0.22) * S)), (int(r * S), int(r * 0.22 * S)), 0, 0, 360, 255, -1, cv2.LINE_AA)
m = cv2.resize(m, (h, h), interpolation=cv2.INTER_AREA).astype(np.float32) / 255
m = cv2.GaussianBlur(m, (0, 0), h / 128 * 0.8)
cv2.imwrite(sys.argv[2], np.clip(m * 255, 0, 255).astype(np.uint8))
print(sys.argv[1], int(cx), int(cy), int(r), int(foot))
