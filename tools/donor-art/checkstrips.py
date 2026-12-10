# checkstrips.py ART_DIR : every knob strip must turn (first and last frame differ); exits 1 naming the still ones
import sys, glob, numpy as np
from PIL import Image
bad = []
for f in sorted(glob.glob(sys.argv[1] + '/*_k?.jpg') + glob.glob(sys.argv[1] + '/*_big.jpg')):
    a = np.asarray(Image.open(f).convert('L')).astype(float); h = a.shape[0]; n = a.shape[1] // h
    if np.abs(a[:, :h] - a[:, (n - 1) * h:n * h]).mean() < 0.5:
        bad.append(f)
print('still:', bad if bad else 'none')
sys.exit(1 if bad else 0)
