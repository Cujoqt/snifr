"""Snifr radar view: a classic round scope, drawn pixel by pixel at 240x320."""
from snifr import *
import sys
SX,SY,R=120,146,108
FPS=15; TURN=6.0; REV=4.0; END=18.0
W_AT=[300,215,20,78,152,122,335,196]     # where each signal in the lists sits, in degrees from straight ahead
B_AT=[180,50,262,285,310,235,100]
SIG=[(n[0],n[1],a,WF) for n,a in zip(WL,W_AT)]+[(n[0],n[1],a,BT) for n,a in zip(BL,B_AT)]+[(n,d,a,BT) for n,d,a in (("Speaker",-75,28),("Tag",-77,165),("Lamp",-81,350),("Scale",-83,None),("Toothbrush",-87,None))]
rad=lambda d:20+(-42-d)/46*82
mixc=lambda a,b,t:tuple(round(a[i]+(b[i]-a[i])*t) for i in range(3))
snap=lambda c:q('#%02X%02X%02X'%c)
SIDE=['ahead','ahead, to the right','to your right','behind, to the right','behind you','behind, to the left','to your left','ahead, to the left']
side=lambda a:SIDE[int(((a+22.5)%360)//45)]
# distance and bearing of every pixel, once
POL=[(x,y,math.hypot(x-SX,y-SY),math.degrees(math.atan2(x-SX,SY-y))%360) for y in range(SY-R-2,SY+R+3) for x in range(SX-R-2,SX+R+3) if 0<=x<240]
TRAIL=100
RAMP=[snap(mixc((0,0,0),(18,96,40),(i/15)**1.6)) for i in range(16)]
def scope(t):
    """t seconds. 0..TURN: you turn once, the arm is where you face. After: the arm keeps sweeping what it found."""
    turning=t<TURN; g=Grid(); header(g,'r')
    head=t/TURN*360 if turning else (t-TURN)/REV*360
    sel=3 if t<TURN+4 else 8 if t<TURN+8 else 18
    if turning:
        g.put(2,18,'Turn on the spot, slowly',BN.hi); g.put(2,19,'Hold Snifr to your chest',BN.mid)
    else:
        n,d,a,p=SIG[sel]; g.put(0,18,'>',p.hi); g.put(2,18,n,p.hi); g.right(18,str(d),p.hi); g.put(2,19,'too few readings to tell' if a is None else 'roughly '+side(a),p.mid); g.put(2,16,'side unknown',BN.mid)
    im=g.img(1); px=im.load(); hd=head%360
    for x,y,r,b in POL:
        if r>R+.5: continue
        c=None
        ago=(hd-b)%360
        if ago<TRAIL and r<R and not(turning and ago>head): 
            c=RAMP[int((1-ago/TRAIL)*15.99)]
        ring=min(abs(r-R),abs(r-R*2/3),abs(r-R/3))<.5
        cross=(x==SX or y==SY)
        if turning and abs(r-R)<.5: c=GR.hi if b<head else GR.lo
        elif ring or cross: c=GR.mid if abs(r-R)<.5 else GR.lo if not(c and sum(c)>sum(GR.lo)) else snap(mixc(c,GR.mid,.45))
        if c: px[x,y]=c
    for k in range(0,360,30):           # bearing ticks just inside the rim
        s,co=math.sin(math.radians(k)),math.cos(math.radians(k))
        for r in range(R-5 if k%90 else R-8,R): px[round(SX+s*r),round(SY-co*r)]=GR.mid
    s,co=math.sin(math.radians(hd)),math.cos(math.radians(hd))   # the arm, two pixels wide
    for i in range(0,R*2):
        r=i/2
        for o in (0,.8): px[round(SX+s*r+co*o),round(SY-co*r+s*o)]=GR.hi
    def glyph(ch,x,y,col):
        for j in range(16):
            for i in range(8):
                if FONT[ord(ch)*16+j]>>(7-i)&1:
                    X,Y=x-4+i,y-8+j
                    if 0<=X<240 and 0<=Y<320: px[X,Y]=col
    def dot(x,y,rr,col):
        for j in range(-rr,rr+1):
            for i in range(-rr,rr+1):
                if i*i+j*j<=rr*rr+1: px[x+i,y+j]=col
    if not turning and SIG[sel][2] is not None:     # the chosen one: a wide arc, because its side is only rough
        n,d,a,p=SIG[sel]; ra=rad(d)
        for k in range(-350,351,5):
            w=math.radians(a+k/10); px[round(SX+math.sin(w)*ra),round(SY-math.cos(w)*ra)]=p.mid
    nx=126
    for i,(n,d,a,p) in enumerate(SIG):
        if a is None:
            if turning: continue
            x,y=nx,265; nx+=20; dot(x,y,2,p.hi if i==sel else p.mid)
            if i==sel:
                for sx in (-1,1):
                    for sy in (-1,1):
                        for k in range(4): px[x+sx*(7-k),y+sy*7]=p.hi; px[x+sx*7,y+sy*(7-k)]=p.hi
            continue
        ago=(hd-a)%360
        if turning and head<a: continue
        x,y=round(SX+math.sin(math.radians(a))*rad(d)),round(SY-math.cos(math.radians(a))*rad(d))
        f=max(0,1-ago/300); col=snap(mixc(p.lo,p.hi,f**.8))
        dot(x,y,3 if ago<25 else 2,snap(mixc(p.hi,(255,255,255),.5)) if ago<12 else col)
        if i==sel and not turning:      # the chosen one: corner marks and a rough arc
            for sx in (-1,1):
                for sy in (-1,1):
                    for k in range(4): px[x+sx*(8-k),y+sy*8]=p.hi; px[x+sx*8,y+sy*(8-k)]=p.hi
    dot(SX,SY,8,K); glyph('@',SX,SY,BN.hi)
    return im
if __name__=='__main__':
    from sheet import sheet
    sheet([scope(t).resize((480,640),0) for t in (5.0,7.0,11.5,16.0)],4,S+'r.png')
