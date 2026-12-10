import numpy as np, cv2
S=1024; rng=np.random.default_rng(5)
def tilenoise(sx,sy,sig):
  n=rng.standard_normal((S,S)).astype(np.float32)
  n=np.tile(n,(3,3)); n=cv2.GaussianBlur(n,(0,0),sigmaX=sx,sigmaY=sy)[S:2*S,S:2*S]; return n/n.std()
brush=tilenoise(40,0.6,0)*0.55+tilenoise(8,0.5,0)*0.35
grain=tilenoise(0.7,0.7,0)*0.5+tilenoise(1.6,1.6,0)*0.35
mott=tilenoise(60,60,0)*0.6+tilenoise(20,20,0)*0.4
v=56+brush*3.5+grain*5+mott*7.0
img=np.dstack([v*0.97,v*1.0,v*1.04])
cv2.imwrite('/home/claude/kgo/out/LAB_surf.jpg',np.clip(img,0,255).astype(np.uint8)[:,:,::-1],[cv2.IMWRITE_JPEG_QUALITY,90])
