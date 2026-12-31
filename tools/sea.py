"""Render the bundled silent short from procedural layers. Python + numpy + Pillow + ffmpeg."""
from math import sin, cos, pi, exp
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter
import random, sys, subprocess
import numpy as np

root=Path(__file__).resolve().parents[1]
(root/'assets').mkdir(exist_ok=True)
rng=np.random.default_rng(404)
r=random.Random(463)
W,H=1920,1080
h=657
x,y=np.meshgrid(np.arange(W,dtype=np.float32),np.arange(H,dtype=np.float32))
def fbm(w,h,n=6):
    z=0
    for i in range(n):
        f=2**i
        a=Image.fromarray(rng.normal(size=(h*f,w*f)).astype('f'))
        z=z+np.array(a.resize((W,H),Image.Resampling.BICUBIC))*0.57**i
    return z
def rgb(arr):return Image.fromarray(np.clip(arr,0,255).astype(np.uint8))
def curve(stops,at):
    return np.stack([np.interp(at,[s[0] for s in stops],[s[j] for s in stops]) for j in (1,2,3)],2).astype('f')
def blend(bg,fg,k):return bg+(fg-bg)*np.clip(k,0,1)[:,:,None]
a=fbm(6,22,7)
b=fbm(4,50,6)
d=np.hypot(x-1272,y-436)
sky=curve([(0,25,35,72),(190,99,87,142),(350,216,115,136),(506,255,150,109),(650,255,208,121)],y+(x-800)*.036+a*8)
sky+=np.exp(-d[:,:,None]/368)*[94,80,17]
# High brushed cirrus and violet cloud banks with sunlit edges
cloud=a*.65+b*.22+.5*np.sin(x*.004+y*.012)-y/960+abs(x-1190)/2020
edge=np.roll(cloud,4,axis=0)
shade=curve([(0,38,39,83),(280,133,75,119),(480,223,96,105),(660,255,161,93)],y)
shade+=np.clip((edge-cloud)[:,:,None]*1.7,0,1)*[75,65,39]
sky=blend(sky,shade,np.clip((cloud-.15)*1.55,0,.84))
sky+=np.exp(-(d[:,:,None]/228)**2)*[82,66,59]
sky=blend(sky,np.array([255,249,195]),139-d)
sky=blend(sky,np.array([255,166,88]),(b+.24*a-1.1)*.18*np.clip((y-390)/120,0,1))
sky+=rng.normal(0,1.44,(H,W,1))
image=rgb(sky)
draw=ImageDraw.Draw(image)
for i in range(155):
    u=r.randrange(W);v=r.randrange(225)
    c=tuple(int(p+(255-p)*r.uniform(.15,.58)) for p in image.getpixel((u,v)))
    draw.ellipse((u,v,u+r.choice([1,1,1,2]),v+1),fill=c)
def pine(pen,u,v,height,col):
    pen.line((u,v,u,v-height),fill=col,width=max(1,int(height/45)))
    for k in range(4,36):
        t=k/40; w=height*t*r.uniform(.075,.23);m=v-height*(1-t)
        pen.polygon([(u,m-height*.21),(u+w,m+height*.03),(u,m),(u-w*r.uniform(.6,1.3),m+height*.04)],fill=col)
def coast(points,c1,c2,rough,tree,seed):
    ridge=np.interp(x[0],[p[0] for p in points],[p[1] for p in points])
    for i in range(9):
        n=12*2**i
        ridge+=rough*.62**i*np.interp(x[0],np.linspace(0,W,n),rng.normal(size=n))
    layer=Image.new('L',(W,H));pen=ImageDraw.Draw(layer)
    pen.polygon([(0,H),*list(zip(range(W),ridge)),(W,H)],fill=255)
    if tree:
        for _ in range(1900):
            u=r.randrange(W); v=ridge[u]
            if v<h-2:pine(pen,u,v+2,r.uniform(.15,1.15)*tree*min((h-v)/80,1),255)
    grad=curve([(min(ridge),*c1),(h,*c2)],y+seed*a)
    image.paste(rgb(grad),mask=layer)
coast([(0,340),(370,430),(680,459),(830,535),(1040,563),(1300,628),(1574,546),(1920,430)],(148,82,115),(249,154,109),18,0,9)
coast([(0,347),(320,460),(555,470),(790,555),(1080,623),(1190,659),(1450,625),(1830,512),(1920,536)],(88,61,103),(212,109,105),14,4,9)
coast([(0,400),(480,516),(990,638),(1120,694),(1460,672),(1690,565),(1920,491)],(66,50,97),(151,85,112),12,11,4)
coast([(0,399),(120,399),(311,453),(524,570),(839,647),(912,694),(1570,680),(1775,595),(1920,543)],(34,36,71),(96,66,105),9,18,6)
coast([(0,330),(125,465),(366,558),(526,647),(616,697),(1680,699),(1920,578)],(20,26,55),(53,48,86),12,37,5)
scene=np.asarray(image).astype('f')
sea=curve([(h,239,133,109),(763,156,85,113),(940,46,44,87),(1080,20,26,58)],y)
waves=fbm(15,193,4)
dist=y-h
ref=np.clip((h-dist*.64+waves*(2+dist*.067)),0,H-1).astype('i')
sea=blend(sea,scene[ref,x.astype('i')],.62-dist*.00085)
sea+=np.exp(-((x-1272)/321)**2)[:,:,None]*[39,24,1]
sea+=waves[:,:,None]*[4.8,4,3]
sea=blend(sea,np.array([255,207,124]),np.exp(-((x-1272)/111)**2)*(.76+waves*.44))
scene[h:]=sea[h:]
base=rgb(scene)
# Shoreline silhouettes at fixed depth
forest=Image.new("RGBA",(W+120,H))
f=ImageDraw.Draw(forest)
for side,n in ((1,478),(-1,472)):
    for i in range(n):
        u=i if side==1 else W+119-i
        v=671+i*.53+25*sin(i*.027)+r.uniform(-7,7)
        if side==-1:v+=34
        f.line((u,v,u,H),fill='#111629')
        pine(f,u,v+12,r.uniform(40,420 if side==1 else 290)*((n-i)/n)**2+18,'#111629')
f.polygon([(0,695),(455,913),(780,1048),(885,H),(0,H)],fill='#101528')
f.polygon([(W+120,695),(W-110,856),(W-467,H),(W+120,H)],fill='#13182f')
for i in range(290):
    u=r.randrange(790);v=697+u*.45+r.uniform(-12,18)
    pine(f,u,v+8,r.uniform(17,130)*(1-u/900),'#101528')
# Animated ripples, wind-filled canvas, independent bank angles of birds
glints=[(r.uniform(0,W),r.random()**1.6*354,r.uniform(.6,2),r.random()*6,r.random()) for i in range(3400)]
birds=[(536,302,23),(583,313,17),(495,343,13),(395,296,12),(639,272,10),(703,287,9),(681,330,12),(751,318,7),(344,333,7)]
def frame(t):
    pic=base.copy()
    p=ImageDraw.Draw(pic,'RGBA')
    for xx,z,k,phase,iv in glints:
        u=xx+sin(t*k+phase)*(4+z*.05);v=h+z+cos(t*k+phase)*(1+z*.006)
        l=(.15+.85*iv)*(9+z*.14)*(.76+.33*sin(phase+2*t))
        if abs(u-1272)<(146+.08*z)*iv:
            c=(255,248,175,int((.52+.46*sin(phase+3*t))*(238-.4*z)))
        else:c=(254,192,161,int(23+17*sin(phase+1.8*t))) if k>1 else (51,30,84,48)
        p.line((u-l,v,u+l,v),fill=c,width=1+int(z/133))
    bx=1209-11*t;by=778+sin(t*1.7)*2
    def shape(co,col):p.polygon([(bx+i+sin(t*1.7)*j*.018,by+j) for i,j in co],fill=col)
    for i in range(102):
        y1=i*1.45
        q=sin(i*1.8+t*1.5)*10+sin(i*4+t)*8
        p.line((bx+q-36+i*.31,by+y1,bx+q+37-i*.28,by+y1),fill=(38,22,64,int(150-i*1.45)),width=2)
    shape([(-72,-17),(55,-14),(39,-2),(-46,0)],'#221b36')
    shape([(-72,-17),(-22,-15),(55,-14),(41,-10)],'#ffc388')
    shape([(-5,-158),(-2,-158),(-1,-14),(-5,-14)],'#31213f')
    shape([(-9,-145),(-65,-26),(-10,-32)],'#402441')
    shape([(-12,-123),(-62,-29),(-15,-41)],'#98404a')
    swell=sin(t*1.44)*3
    shape([(1,-151),(28,-109),(44+swell,-69),(50,-25),(1,-30)],'#512643')
    shape([(5,-142),(24,-109),(40+swell,-68),(48,-29),(9,-38)],'#bd4e42')
    shape([(4,-149),(27,-108),(43+swell,-69),(50,-25),(41+swell,-65),(23,-109)],'#ffc076')
    shape([(-4,-159),(17+2*sin(5*t),-154),(-4,-150)],'#bd4135')
    for j,(xx,yy,s) in enumerate(birds):
        u=xx+t*(23+j*1.55);v=yy+sin(t*.6+j)*15-t*3.6
        flap=sin(j+3.95*t)
        p.polygon([(u-s,v-s*flap*.68),(u-s*.35,v-s*.19),(u,v),(u+s*.42,v-s*.2),(u+s,v-s*flap*.46),(u+s*.37,v-s*.07),(u,v+s*.17),(u-s*.42,v-s*.07)],fill='#332342')
    pic.paste(forest,(-int(t*4),0),forest)
    return pic
if __name__=='__main__':
    if '--render' in sys.argv:
        proc=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-s','1920x1080','-pix_fmt','rgb24','-framerate','24','-i','-','-an','-c:v','libx264','-threads','5','-preset','fast','-crf','19','-g','48','-pix_fmt','yuv420p','-movflags','+faststart',str(root/'assets/Sundown.mp4')],stdin=subprocess.PIPE)
        for k in range(24*24):proc.stdin.write(frame(k/24).tobytes())
        proc.stdin.close()
        sys.exit(proc.wait())
    frame(0).resize((1120,630)).save(root/'build/sea.png')
