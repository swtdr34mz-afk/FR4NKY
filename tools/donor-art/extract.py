# extract.py donor_dir name kind idx rfrac [N]   kind=big|small  -> /home/claude/kgo/out/<name>_<kind>.png (horizontal filmstrip)
import sys, numpy as np
from PIL import Image
d,name,kind,idx,rf=sys.argv[1],sys.argv[2],sys.argv[3],int(sys.argv[4]),float(sys.argv[5])
N=int(sys.argv[6]) if len(sys.argv)>6 else 33
import os; S=float(os.environ.get("S","2")); OUT=int(sys.argv[7]) if len(sys.argv)>7 else 128
L=[l.rstrip('\n').split('\t') for l in open(f'{d}/f_list.txt')]
ks=[(a[0],int(a[1]),int(a[2]),int(a[3]),int(a[4])) for a in L if 'Knob' in a[0] or 'Slider' in a[0]]
n,x,y,w,h=ks[idx]
cx,cy=(x+w/2)*S,(((y+w/2) if h>w*1.15 else (y+h/2))+float(os.environ.get('DY','0'))*w)*S; R=rf*w*S
box=(int(cx-R),int(cy-R),int(cx+R),int(cy+R)); side=box[2]-box[0]
yy,xx=np.mgrid[0:OUT,0:OUT]; rr=np.hypot(xx-OUT/2+0.5,yy-OUT/2+0.5)/(OUT/2)
a=np.clip((1.0-rr)/0.10,0,1); a=a*a*(3-2*a)
strip=Image.new('RGBA',(OUT*N,OUT))
for f in range(N):
  im=Image.open(f'{d}/f_{f:02d}.png').convert('RGB').crop(box).resize((OUT,OUT),Image.LANCZOS)
  arr=np.dstack([np.asarray(im),(a*255).astype(np.uint8)])
  strip.paste(Image.fromarray(arr,'RGBA'),(f*OUT,0))
import os; os.makedirs('/home/claude/kgo/out',exist_ok=True)
strip.save(f'/home/claude/kgo/out/{name}_{kind}.png')
print(name,kind,ks[idx],side)
