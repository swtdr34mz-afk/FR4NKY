# donorskin.py skin.jpg surf.jpg out.jpg : the donor's own colour and texture, set into the lab's plate (its frame, grime, rust, shading)
import sys, numpy as np, cv2
S = cv2.imread(sys.argv[1]).astype(np.float32) / 255
D0 = cv2.imread(sys.argv[2]).astype(np.float32) / 255
h, w = S.shape[:2]
D = np.tile(D0, (h // D0.shape[0] + 1, w // D0.shape[1] + 1, 1))[:h, :w]
L = S @ np.float32([0.114, 0.587, 0.299])
lo = cv2.GaussianBlur(L, (0, 0), 40)
det = np.clip(L / np.maximum(lo, 0.02), 0.25, 2.0)
v = np.clip(lo / lo[h // 4:3 * h // 4, w // 4:3 * w // 4].mean(), 0.3, 1.35)
Dm = D0.reshape(-1, 3).mean(0)
D = Dm + (D - Dm) * 0.6                            # its texture, calmer under the lab's dirt
g = D @ np.float32([0.114, 0.587, 0.299])
Da = D * 0.8 + g[..., None] * 0.2                  # faded paint
base = Da * (det ** 0.85)[..., None] * v[..., None] * 0.68
hsv = cv2.cvtColor((S * 255).astype(np.uint8), cv2.COLOR_BGR2HSV).astype(np.float32)
rust = ((hsv[..., 0] > 4) & (hsv[..., 0] < 22) & (hsv[..., 1] > 90)).astype(np.float32)
rust = cv2.GaussianBlur(rust, (0, 0), 2.5)
b = 20                                             # frame (skin px: 2 per logical)
inner = np.zeros((h, w), np.float32); inner[b:h - b, b:w - b] = 1
inner = cv2.GaussianBlur(inner, (0, 0), 3)
k = (inner * (1 - 0.75 * np.clip(rust, 0, 1)))[..., None]
out = S * (1 - k) + base * k
cv2.imwrite(sys.argv[3], np.clip(out * 255, 0, 255).astype(np.uint8), [cv2.IMWRITE_JPEG_QUALITY, 90])
