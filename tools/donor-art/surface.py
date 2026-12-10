# surface.py donor_dir name [r,g,b target] -> out/<name>_surf.jpg 1024x1024 seamless non-repeating grain + prints mean colour
import sys, os, numpy as np
from PIL import Image, ImageFilter
d,name=sys.argv[1],sys.argv[2]; T=int(os.environ.get("T","128"))
src=f'{d}/f_bare.png' if os.path.exists(f'{d}/f_bare.png') else f'{d}/f_16.png'
im=Image.open(src).convert('RGB')
SS=float(os.environ.get('S','2'))
if SS!=2: im=im.resize((int(im.width*2/SS),int(im.height*2/SS)),Image.LANCZOS)
A=np.asarray(im).astype(np.float32)
tgt=np.array([float(v) for v in sys.argv[3].split(',')]) if len(sys.argv)>3 else None
if 'BX' in os.environ: bx,by=int(os.environ['BX']),int(os.environ['BY'])
else:
  Lm=im.convert('L'); g=np.abs(np.asarray(Lm).astype(np.float32)-np.asarray(Lm.filter(ImageFilter.GaussianBlur(5))).astype(np.float32))
  g=(g>14).astype(np.float32)*100+np.minimum(g,14)
  c=np.cumsum(np.cumsum(np.pad(g,((1,0),(1,0))),0),1); best=None
  for by in range(60,A.shape[0]-T-60,8):
    for bx in range(120,A.shape[1]-T-120,8):
      e=c[by+T,bx+T]-c[by,bx+T]-c[by+T,bx]+c[by,bx]
      if tgt is not None: e+=np.abs(A[by:by+T:8,bx:bx+T:8].reshape(-1,3).mean(0)-tgt).sum()*T*T*0.5
      if best is None or e<best[0]: best=(e,bx,by)
  _,bx,by=best
P=im.crop((bx,by,bx+T,by+T)); Pa=np.asarray(P).astype(np.float32)
low=np.asarray(P.filter(ImageFilter.GaussianBlur(float(os.environ.get("HB","6"))))).astype(np.float32)
mean=Pa.reshape(-1,3).mean(0); hp=Pa-low
rng=np.random.default_rng(7); S=1024
acc=np.zeros((S,S,3),np.float32); wsum=np.zeros((S,S,1),np.float32)
w1=np.sin(np.linspace(0,np.pi,T))**2; W=(w1[:,None]*w1[None,:])[...,None]+1e-4
for i in range(int((S/T)**2*6)):
  p=hp
  k=rng.integers(4); p=np.rot90(p,k)
  if rng.integers(2): p=p[:,::-1]
  x,y=rng.integers(S),rng.integers(S)
  ys=(np.arange(T)+y)%S; xs=(np.arange(T)+x)%S
  acc[np.ix_(ys,xs)]+=p*W; wsum[np.ix_(ys,xs)]+=W
out=acc/np.maximum(wsum,1e-3)
# averaging lowers contrast: restore the patch's grain std
out*= hp.std()/max(out.std(),1e-3)
Image.fromarray(np.clip(out+mean,0,255).astype(np.uint8)).save(f'/home/claude/kgo/out/{name}_surf.jpg',quality=90)
print(name,'patch',bx,by,'mean',mean.round(1),'std',hp.std().round(2))
