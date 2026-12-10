# grime.py -> out/grime.png  R: grime/dirt (0 clean .. 255 filthy), G: scratches (bright), B: rust/stain spots ; tiles seamlessly
import numpy as np, cv2
S=1024; rng=np.random.default_rng(23)
def fbm(oct0=3,octs=7,pers=0.55):
  acc=np.zeros((S,S),np.float32); amp=1; tot=0
  for o in range(oct0,oct0+octs):
    n=2**o; g=rng.standard_normal((n,n)).astype(np.float32)
    g=np.tile(g,(3,3)); up=cv2.resize(g,(S*3,S*3),interpolation=cv2.INTER_CUBIC)[S:2*S,S:2*S]
    acc+=up*amp; tot+=amp; amp*=pers
  return acc/tot
def norm(a): a=a-a.min(); return a/a.max()
dirt=norm(fbm(2,8,0.6)); blot=norm(fbm(3,5,0.7))
grime=np.clip((dirt-0.40)*2.1,0,1)**1.25*0.85 + np.clip((blot-0.55)*3,0,1)*0.45
# fine speckle (dust specks)
sp=(rng.random((S,S))>0.9965).astype(np.float32); sp=cv2.GaussianBlur(sp,(0,0),1.1)*1.6
grime=np.clip(grime+sp*0.35,0,1)
# scratches: many thin random lines, a few longer bright ones, mostly in a couple of directions (hand wear)
scr=np.zeros((S*3,S*3),np.float32)
def line(x,y,ang,ln,w,val):
  x2=x+np.cos(ang)*ln; y2=y+np.sin(ang)*ln
  cv2.line(scr,(int(x*8),int(y*8)),(int(x2*8),int(y2*8)),val,w,cv2.LINE_AA,shift=3)
for i in range(900):
  base=rng.choice([0.15,-0.4,1.2,2.4]); ang=base+rng.normal(0,0.35)
  line(S+rng.random()*S,S+rng.random()*S,ang,rng.gamma(2,14),1,float(rng.uniform(0.15,0.55)))
for i in range(60):
  ang=rng.uniform(0,np.pi); line(S+rng.random()*S,S+rng.random()*S,ang,rng.uniform(60,200),1,float(rng.uniform(0.4,0.9)))
# curly swirls (sanding marks)
for i in range(40):
  cx,cy=S+rng.random()*S,S+rng.random()*S; r=rng.uniform(6,30)
  cv2.ellipse(scr,(int(cx),int(cy)),(int(r),int(r*rng.uniform(.5,1))),float(rng.uniform(0,180)),0,float(rng.uniform(40,200)),float(rng.uniform(.1,.3)),1,cv2.LINE_AA)
# wrap the 3x3 canvas down to one seamless tile
scr=sum(scr[j*S:(j+1)*S,i*S:(i+1)*S] for j in range(3) for i in range(3))
scr=np.clip(scr,0,1)*(0.6+0.4*norm(fbm(2,4)))
# rust / stains: blotches with sharp-ish edges and drip tails
st=norm(fbm(3,6,0.65)); rust=np.clip((st-0.72)*5,0,1)
drip=np.zeros((S,S),np.float32)
for i in range(70):
  x,y=rng.integers(S),rng.integers(S); ln=int(rng.uniform(15,90))
  for k in range(ln): drip[(y+k)%S,(x+int(np.sin(k*0.2)*1.5))%S]+=0.6*(1-k/ln)
drip=cv2.GaussianBlur(drip,(0,0),1.2)*2
rust=np.clip(rust+drip,0,1)
img=np.dstack([grime*255,scr*255,rust*255]).astype(np.uint8)
cv2.imwrite('/home/claude/kgo/out/grime.png',img[:,:,::-1])
print(grime.mean(),scr.mean(),rust.mean())
