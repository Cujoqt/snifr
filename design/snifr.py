import re, math, random
from PIL import Image
S='/tmp/claude-0/-home-claude/30802465-9db4-56f9-a6ba-73076e95890a/scratchpad/'
t=open(S+'a8.h').read(); t=re.sub(r'//.*','',t[t.index('{'):]); t=re.sub(r'/\*.*?\*/','',t,flags=re.S)
FONT=[int(x,16) for x in re.findall(r'0x([0-9a-fA-F]{1,2})\b',t)]
W,H=30,20
def q(h):  # snap to what the screen can show (RGB565)
    r,g,b=(int(h[i:i+2],16) for i in (1,3,5)); r>>=3;g>>=2;b>>=3
    return ((r<<3)|(r>>2),(g<<2)|(g>>4),(b<<3)|(b>>2))
hx=lambda c:'#%02X%02X%02X'%c
K=(0,0,0)
class Pal: pass
def pal(a,b,c):
    p=Pal(); p.hi,p.mid,p.lo=q(a),q(b),q(c); return p
WF=pal('#FF9A2E','#C4701C','#6B3A0E'); BT=pal('#5BB4FF','#3585C8','#1A4A78'); BN=pal('#F2EFE6','#A09C92','#4E4C46'); GR=pal('#6CFF7A','#2FA84A','#124A22'); RD=pal('#FF4B44','#E0514A','#5E1A17')  # green: the radar view only; red: warnings only

class Grid:
    def __init__(s): s.c=[[(' ',BN.hi,K)]*W for _ in range(H)]; s.big=[]
    def put(s,x,y,txt,fg,bg=K,skip=False):
        for i,ch in enumerate(txt):
            if 0<=x+i<W and 0<=y<H and not(skip and ch==' '):
                assert 32<=ord(ch)<127,ch
                s.c[y][x+i]=(ch,fg,bg)
    def right(s,y,txt,fg,bg=K,x1=W): s.put(x1-len(txt),y,txt,fg,bg)
    def mid(s,y,txt,fg,bg=K): s.put((W-len(txt))//2,y,txt,fg,bg)
    def img(s,k=1):
        im=Image.new('RGB',(W*8,H*16)); px=im.load()
        for r in range(H):
            for c in range(W):
                ch,fg,bg=s.c[r][c]; o=ord(ch)*16
                for y in range(16):
                    v=FONT[o+y]
                    for x in range(8):
                        px[c*8+x,r*16+y]=fg if v>>(7-x)&1 else bg
        for bx,by,t,z,col in s.big:
            for i,ch in enumerate(t):
                for y in range(16):
                    v=FONT[ord(ch)*16+y]
                    for x in range(8):
                        if v>>(7-x)&1: im.paste(col,(bx*8+(i*8+x)*z,by*16+y*z,bx*8+(i*8+x+1)*z,by*16+(y+1)*z))
        return im.resize((im.width*k,im.height*k),0) if k>1 else im
    def html(s):
        out=[]
        for r in s.c:
            r=list(r); nx=None
            for i in range(W-1,-1,-1):   # blanks join the run beside them, so no span is only spaces
                ch,fg,bg=r[i]
                if ch==' ' and bg==K: r[i]=(ch,nx,K) if nx else (ch,None,K)
                else: nx=fg if bg==K else None
            pv=None
            for i in range(W):
                ch,fg,bg=r[i]
                if ch==' ' and bg==K and pv and pv[1]==K: r[i]=(ch,pv[0],K)
                pv=(r[i][1],r[i][2])
            runs=[]
            for ch,fg,bg in r:
                if runs and runs[-1][0]==(fg,bg): runs[-1][1]+=ch
                else: runs.append([(fg,bg),ch])
            l=''
            for (fg,bg),t in runs:
                e=t.replace('&','&amp;').replace('<','&lt;').replace('>','&gt;')
                if not t.strip() and bg==K: l+='<span style="display: inline-block; width: %dpx"></span>'%(16*len(t))
                else: l+='<span style="color: %s%s">%s</span>'%(hx(fg),'' if bg==K else '; background: '+hx(bg),e)
            out.append('<div style="height: 32px">%s</div>'%('' if all(c[0]==' ' and c[2]==K for c in r) else l))
        return '\n'.join(out)

# ---- art ----
DOG=[
"    .-----.__",
"  /####\\     `-.",
" /######\\  o   `----.",
" |######|          (@",
" |######|   .______,'",
"  \\####/   /",
"   `--' |  |",
]
NOSE=(20,3)
D2={'2':["##### ","    ##"," #### ","##    ","######"],'4':["##  ##","##  ##","######","    ##","    ##"],'6':[" #### ","##    ","##### ","##  ##"," #### "],'7':["######","    ##","   ## ","  ##  ","  ##  "],'-':["    ","    ","####","    ","    "]}
GL={'S':[" ####","#    "," ### ","    #","#### "],'N':["#   #","##  #","# # #","#  ##","#   #"],'I':["###"," # "," # "," # ","###"],
'F':["#####","#    ","###  ","#    ","#    "],'R':["#### ","#   #","#### ","#  # ","#   #"],
'0':[" ### ","#   #","#   #","#   #"," ### "],'1':["  #  "," ##  ","  #  ","  #  "," ### "],'2':["#### ","    #"," ### ","#    ","#####"],
'3':["#### ","    #"," ### ","    #","#### "],'4':["#  # ","#  # ","#####","   # ","   # "],'5':["#####","#    ","#### ","    #","#### "],
'6':[" ### ","#    ","#### ","#   #"," ### "],'7':["#####","    #","   # ","  #  ","  #  "],'8':[" ### ","#   #"," ### ","#   #"," ### "],'9':[" ### ","#   #"," ####","    #"," ### "],'-':["     ","     ","#### ","     ","     "]}
def big(g,x,y,txt,col,ch=None):
    G=D2 if ch else GL
    for c in txt:
        for r,l in enumerate(G[c]):
            for i,v in enumerate(l):
                if v=='#': g.put(x+i,y+r,ch or c,col)
        x+=len(G[c][0])+1
def dog(g,x,y,col,eye='o',nose='@',nc=None):
    for r,l in enumerate(DOG):
        g.put(x,y+r,l.replace('o',eye),col,skip=True)
    g.put(x+NOSE[0],y+NOSE[1],nose,nc or col)
def snore(g,x,y): 
    g.put(x,y,'z',BN.lo); g.put(x+2,y-1,'z',BN.mid); g.put(x+4,y-2,'Z',BN.hi)

WL=[("Home",-42,6,1),("Garage",-55,1,1),("Printer",-61,11,0),("Kitchen TV",-66,6,1),("(hidden)",-71,3,1),("Blue Door Cafe",-78,1,0),("Guest",-84,11,0),("Attic",-88,9,1)]
BL=[("Watch",-48,"now"),("Earbuds",-53,"now"),("Keyboard",-60,"2 s ago"),("a4:c1:38:5e:07:b2",-67,"now"),("Thermometer",-72,"6 s ago"),("Bike light",-79,"11 s ago"),("7f:02:9d:e1:44:c8",-85,"now")]

bar=lambda d,n=8:max(1,min(n,round((d+92)/50*n)))
nm15=lambda n:n[:5]+'..'+n[-5:] if n.count(':')==5 else n[:15]
TABS=(('d','both',BN,0),('w','Wi-Fi',WF,5),('b','BT',BT,11),('r','radar',GR,14),('f','flock',BN,20))
def header(g,on,batt='82%'):
    for k,t,p,x in TABS:
        g.put(x,0,t,p.hi if k==on else p.mid)
        if k==on: g.put(x,1,'-'*len(t),p.hi)
    g.right(0,batt,BN.mid)
def hints(g,t,b):
    for y,n,(a,h) in ((18,'top',t),(19,'bottom',b)):
        g.put(0,y,n,BN.mid)
        if a: g.put(8,y,a,BN.mid)
        if h: g.put(16,y,'hold: '+h,BN.mid)
def warn(g,a,b):    # one warning at a time, where the button help goes, always red
    for y in (18,19): g.put(0,y,' '*26,BN.hi)
    g.put(0,18,'!',RD.hi); g.put(2,18,a,RD.hi); g.put(2,19,b,RD.mid); return g
TAGS=[("Watch",-48,"now"),("my tag 1c:9e",-51,"now","mine"),("Keyboard",-60,"2 s ago"),("tracker? 07:b2",-67,"now","possible tracker"),("Thermometer",-72,"6 s ago"),("tracker? c4:30",-79,"now","owner near"),("7f:02:9d:e1:44:c8",-85,"now")]
def lst(on='w',sel=0,rows=99,hint=False,data=None,flag=None):
    g=Grid(); p=WF if on=='w' else BT; header(g,on); g.right(1,('8' if on=='w' else '12')+' heard',p.mid)
    for i,d in enumerate((data or (WL if on=='w' else BL))[:7]):
        y=3+2*i
        if i>=rows: break
        s=i==sel; c=p.hi if s else p.mid
        if s: g.put(0,y,'>',c)
        g.put(2,y,nm15(d[0]),c); g.put(18,y,'='*bar(d[1]),c); g.right(y,str(d[1]),c)
        if i==flag: g.put(1,y,'!',RD.hi)
        if isinstance(d[-1],str) and len(d)>3: g.put(2,y+1,d[-1],RD.mid if i==flag else p.mid)
        elif s and i==flag: g.put(2,y+1,'devices kicked off?',RD.mid)
        elif s: g.put(2,y+1,('channel %d, %s'%(d[2],'locked' if d[3] else 'open')) if on=='w' else 'heard '+('just now' if d[2]=='now' else d[2]),p.mid)
    if hint: hints(g,('BT' if on=='w' else 'radar','open'),('next','off'))
    return g
def dual(rows=99,sel=0,hint=False,flag=None,bt=None,wf=None):
    g=Grid(); header(g,'d'); r=0
    for data,p,y0,nm in ((wf or WL,WF,3,'Wi-Fi'),(bt or BL,BT,11,'Bluetooth')):
        if r>=rows: break
        g.put(2,y0,nm+(' 8' if p is WF else ' 12'),p.mid)
        for i,d in enumerate(data[:5]):
            if r>=rows: break
            y=y0+1+i; s=r==sel; c=p.hi if s else p.mid
            if s: g.put(0,y,'>',c)
            if r==flag: g.put(1,y,'!',RD.hi)
            g.put(2,y,nm15(d[0]),c); g.put(18,y,'='*bar(d[1]),c); g.right(y,str(d[1]),c); r+=1
    if hint: hints(g,('Wi-Fi','open'),('next','off'))
    return g
def detail(on='w',paused=False,flag=False):
    g=Grid(); p=WF if on=='w' else BT; header(g,'f' if flag=='flock' else on)
    main=p.mid if paused else p.hi
    if on=='w':
        name,info,v,word="Home","channel 6, locked",'-42',"getting warmer"
        h=[-71,-70,-72,-69,-70,-68,-69,-67,-66,-68,-65,-63,-64,-62,-63,-60,-61,-58,-59,-57,-58,-55,-54,-55,-52,-51,-49,-46,-44,-42]
    else:
        name,info,v,word="Watch","c8:3f:26:0a:91:5d",'-67',"getting colder"
        h=[-50,-49,-51,-48,-50,-49,-48,-50,-52,-51,-53,-52,-54,-53,-55,-54,-56,-55,-57,-56,-58,-57,-59,-58,-59,-60,-62,-64,-66,-67]
    if flag and on=='b':       # flag: 'far', 'near' (close enough to save) or 'mine'
        name,info="my tag 07:b2" if flag=='mine' else "tracker? 07:b2","a4:c1:38:5e:07:b2"
        if flag=='far':
            v,word='-67',"about the same"; h=[-66,-67,-65,-66,-68,-67,-66,-67,-65,-66,-67,-68,-66,-65,-66,-67,-66,-68,-67,-66,-65,-67,-66,-67,-68,-66,-67,-66,-68,-67]
        else:
            v,word='-31',"right here"; h=[-67,-66,-68,-66,-67,-65,-66,-64,-65,-63,-64,-61,-62,-59,-60,-57,-55,-56,-52,-50,-47,-45,-43,-42,-41,-41,-40,-41,-40,-40]
            if flag=='mine': h=[-42,-41,-41,-40,-41,-40,-40,-41,-40,-41,-40,-40,-41,-40,-41,-41,-40,-41,-40,-40,-41,-40,-41,-40,-40,-41,-40,-41,-40,-40]
        m,c={'far':('yours? hold it close to save',BN.mid),'near':('yours? bottom: mark as mine',BN.hi),'mine':('bottom: not mine',BN.mid)}[flag]; g.put(0,19,m,c)
    if flag=='flock':          # a camera looking for Wi-Fi: not a network, so no name, channel or lock
        name,info,v,word="flock? 9f:a2","heard on Wi-Fi, 2 s ago",'-71',"about the same"
        h=[-73,-73,-72,-73,-71,-72,-72,-71,-73,-72,-71,-72,-70,-71,-72,-71,-71,-72,-70,-71,-72,-71,-70,-71,-72,-71,-70,-71,-72,-71]
    g.put(0,3,name,main); g.put(0,4,info,p.mid)
    if flag: g.put(0,5,'! possible Flock camera' if flag=='flock' else '! devices being kicked off?' if on=='w' else 'mine until its address changes' if flag=='mine' else '! possible tracker, 10 min',BN.mid if flag=='mine' else RD.hi)
    f=int(bool(flag)); g.big.append((0,6+f,v,3,main)); g.put(10,8+f,'dBm',p.mid)
    g.put(15,6+f,'paused' if paused else word,BN.hi if paused else main)
    if paused: g.put(15,7,'12 s ago',BN.mid)
    for x,d in enumerate(h):
        n=(d+74)/34*15; n=max(0,min(14,round(n)))
        g.put(x,15-n//3,"_-'"[n%3],main if x>=25 else p.mid)
    g.put(0,17,'30 s ago',p.mid); g.right(17,'now',p.mid)
    if flag=='flock': g.put(0,18,'strong match',BN.hi); g.put(0,19,'searches for Wi-Fi like one',BN.mid)
    return g
def empty():
    g=Grid(); header(g,'w')
    dog(g,2,4,WF.hi); g.put(24,7,'. .',WF.mid); g.put(26,6,'.',WF.lo); g.put(28,5,'.',WF.lo); g.put(28,8,'.',WF.lo)
    g.put(2,13,'No Wi-Fi yet',WF.hi)
    g.put(2,14,'Still sniffing.',WF.mid); return g
def lost():
    g=Grid(); header(g,'b')
    dog(g,2,4,BT.hi,eye='x')
    g.put(2,13,"Can't hear the BT board",BT.hi)
    g.put(2,14,'Check its two wires.',BT.mid)
    g.put(2,16,'Wi-Fi still works.',WF.mid); return g
def lowb():
    g=Grid(); dog(g,2,4,BN.hi,eye='-'); snore(g,24,5)
    g.put(2,13,'Battery 5%',BN.hi); g.put(2,14,'Plug in USB-C.',BN.mid); return g
def idle(alert=False):
    g=Grid(); dog(g,4,5,RD.hi if alert else BN.hi,eye='O' if alert else 'o'); g.put(8,14,'8 Wi-Fi',WF.hi); g.put(17,14,'12 BT',BT.hi); g.right(19,'82%',BN.mid); return g

# ---- boot ----
random.seed(11)
CH="abcdefghijklmnopqrstuvwxyz0123456789:.-*+#%&?/"
NX,NY=NOSE[0]+1,NOSE[1]+13
P=[]
while len(P)<150:
    x,y=random.randrange(W),random.randrange(0,13)
    if any(a[0]==x and a[1]==y for a in P): continue
    P.append((x,y,random.random(),random.choice(CH),random.random()))
P=[(x,y,(0 if s<.33 else 1 if s<.66 else 2),c,j) for x,y,s,c,j in P]
WORD='s n i f r'; LX,LY=4,5   # final place of the hound
LOGO=[(12+i,14,ch,random.random()) for i,ch in enumerate(WORD) if ch!=' ']
CHECKS=[("screen","240x320"),("memory","8 MB"),("Wi-Fi","2.4 GHz"),("BT board","on the wire"),("battery","82%"),("nose","wet")]
SN=[3.0,3.9,4.8]; SZ=6.1; LAND=6.9; LIST=9.6; END=12.0
def boot(t):
    g=Grid()
    if t<2.5:
        if t<.25: 
            if int(t*8)%2==0: g.put(0,0,'_',BN.hi)
            return g
        g.put(0,0,'snifr 0.1',BN.hi)
        u=(t-.45)/.27
        for i,(a,b) in enumerate(CHECKS):
            if u<i: break
            n=min(30,int((u-i)*60)+4); line=('%-9s%s '%(a,b)); line=line+'.'*(26-len(line)); done=u-i>.65
            col=WF if a=='Wi-Fi' else BT if a=='BT board' else BN
            g.put(0,2+i,line[:n],BN.mid); g.put(0,2+i,a[:n],col.hi if col is not BN else BN.mid)
            if done: g.put(28,2+i,'ok',BN.hi)
        y=min(2+len(CHECKS),max(2,2+int(u)+1))
        if int(t*4)%2==0: g.put(0,y+ (1 if y==8 else 0),'_',BN.hi)
        return g
    if t<SZ:
        up=min(1,(t-2.5)/.3)
        sniff=-1
        for k,s in enumerate(SN):
            if s<=t<s+.55: sniff=k
        for i,(x,y,w,c,j) in enumerate(P):
            if j>up*1.01 and up<1: continue
            s=SN[w]+j*.3; e=(t-s)/.42
            if e>=1: continue
            pp=WF if x<15 else BT
            if e>0:
                e=e*e; cx,cy=NX+4,y*.55+NY*.45
                X=(1-e)**2*x+2*e*(1-e)*cx+e*e*(NX+1); Y=(1-e)**2*y+2*e*(1-e)*cy+e*e*NY
                g.put(round(X),round(Y),c,pp.hi)
            else:
                if random.Random(i*991+int(t*7.5)).random()<.12: c=random.Random(i+int(t*7.5)).choice(CH)
                g.put(x,y,c,pp.mid if j>.45 else pp.lo)
        hold=t>5.5
        dy=13-(1 if hold and t>5.75 else 0)
        dog(g,0,dy,BN.hi,eye='o' if not hold else '>',nose='O' if sniff>=0 and int(t*15)%4<2 else '@')
        if sniff>=0: g.put(22,18,'sniff',BN.mid)
        if hold: g.put(24,18,'ah..',BN.mid)
        return g
    if t<LIST:
        k=min(1,max(0,(t-SZ-.55)/.4)); k=k*k*(3-2*k)
        dx,dy=round(LX*k),round(13+(LY-13)*k); sz=t<SZ+.4
        if t<LAND+.25:
            for i in range(70):   # the sneeze: a cone of characters
                r=random.Random(i*31); a=r.uniform(-1.25,.12); v=r.uniform(14,34); e=t-SZ-r.random()*.15
                if e<=0: continue
                x=NX+math.cos(a)*v*e; y=NY+math.sin(a)*v*.62*e+5*e*e; q=x-NX
                p=WF if r.random()<.5 else BT
                g.put(round(x),round(y),r.choice(CH),p.hi if e<.35 else p.mid if e<.6 else p.lo)
        dog(g,dx,dy,BN.hi,eye='>' if sz else '^' if t<LAND+.7 else 'o')
        if sz: g.put(22,18,'CHOO!',BN.hi)
        if t>LAND+.2:
            n=int((t-LAND-.2)/.07)
            g.put(11,14,WORD[:n],BN.hi)
        if t>LAND+.95: g.put(7,16,'made by anonymous'[:int((t-LAND-.95)/.04)],BN.mid)
        if t>LAND+1.7:
            u=min(1,(t-LAND-1.7)/.5)
            g.put(8,18,'%d Wi-Fi'%round(8*u),WF.hi); g.put(17,18,'%2d BT'%round(12*u),BT.hi)
        return g
    return dual(rows=int((t-LIST)*14)+1)
SCREENS=[('Both','Both at once',dual()),('WifiList','Wi-Fi',lst()),('BtList','Bluetooth',lst('b',2)),('WifiSignal','One Wi-Fi signal',detail()),
('BtSignal','One Bluetooth signal',detail('b')),('Hints','Button help, shown briefly after a tap',dual(hint=True)),
('Idle','Left alone for a minute',idle()),('Paused','Paused',detail('w',True)),('Empty','Nothing heard yet',empty()),('NoLink','Bluetooth board not answering',lost()),('LowBattery','Low battery',lowb())]
CAM=[
"   ______________",
"  /__/__/__/__/_/",
"         ||",
"  .------||----.__",
"  | .          |  \\",
"  | :   ====   | ? |",
"  '------..----'__/",
"         ||",
"         ||"]
NOREP=('None reported within 5 mi','Reports can be missing.')      # what the reported part says when it has no rows
NOGPS=('Reported: finding GPS','Can take minutes, outdoors.')
NOLIST=('Reported: no list yet','Load one over USB.')
def flock(ms=(),ch=6,sel=0,rep=(),near=0,note=NOREP):
    """The Flock view. ms, heard: (name, dBm or None, palette, second line, kind); kind s strong, w weak, q gone quiet.
    rep, reported on the map: (brand, distance, compass word). With rep the page splits in two; without it, note fills in."""
    g=Grid(); header(g,'f'); n=len(ms)
    g.put(0,3,'listening on ch %d'%ch,BN.mid); g.right(3,'%d heard'%n,BN.mid)
    for i,(nm,d,p,l,k) in enumerate(ms[:2 if rep else 4]):
        y=5+3*i; s=i==sel; c=BN.mid if k=='q' else p.hi if s else p.mid
        if s: g.put(0,y,'>',BN.hi if k=='q' else c)
        if k=='s': g.put(1,y,'!',RD.hi)
        g.put(2,y,nm,c); g.right(y,'--' if d is None else str(d),c)
        if d is not None: g.put(18,y,'='*bar(d),c)
        g.put(2,y+1,l,RD.mid if k=='s' else BN.mid if k=='q' else p.mid)
    if rep:
        if not ms: g.put(2,5,'None heard yet',BN.hi); g.put(2,6,'Cameras can be silent.',BN.mid)
        g.put(0,11,'within 5 mi',BN.mid); g.right(11,'%d reported'%near,BN.mid)
        for i,(nm,d,w) in enumerate(rep[:5]):
            y=13+i; s=i+n==sel; c=BN.hi if s else BN.mid
            if s: g.put(0,y,'>',c)
            g.put(2,y,nm,c); g.right(y,d,c,x1=27); g.put(28,y,w,c)
        g.put(0,19,'reports can be old or missing',BN.mid)
    elif not ms:
        dog(g,2,5,BN.hi); g.put(24,8,'. .',BN.mid); g.put(26,7,'.',BN.lo); g.put(28,6,'.',BN.lo); g.put(28,9,'.',BN.lo)
        g.put(2,13,'None heard yet',BN.hi); g.put(2,14,'Cameras can be silent.',BN.mid)
        g.put(2,16,note[0],BN.hi); g.put(2,17,note[1],BN.mid)
    else:
        if n==1:
            q=ms[0][4]=='q'
            for i,t in enumerate(CAM): g.put(5,8+i,t,BN.lo if q else RD.hi,skip=True)
            g.mid(18,'it may still be there' if q else 'possible Flock camera',BN.mid if q else RD.hi)
        else: g.mid(18,'possible Flock cameras',RD.mid)
        g.mid(19,note[0][0].lower()+note[0][1:],BN.mid)
    return g
def reported():     # an opened reported camera: bone, never red, and the camera has a plain lens instead of "?"
    g=Grid(); header(g,'f')
    g.put(0,3,'Flock camera',BN.hi); g.put(0,4,'reported, so it may be gone',BN.mid)
    g.big.append((0,6,'0.3',3,BN.hi)); g.put(10,8,'mi',BN.mid)
    g.put(15,6,'NE of you',BN.hi); g.put(15,7,'straight line',BN.mid); g.put(15,8,'it faces SW',BN.mid)
    for i,t in enumerate(CAM[:7]): g.put(5,9+i,t.replace('?','o'),BN.mid,skip=True)
    g.put(0,17,'list from Dec 26, 2026',BN.mid); g.put(0,18,'(c) OpenStreetMap',BN.mid); g.put(0,19,'contributors, ODbL',BN.mid)
    return g
REP=(('Flock','0.3 mi','NE'),('Flock','0.8 mi','W'),('other brand','1.1 mi','S'),('Flock','1.9 mi','NW'),('brand unknown','2.4 mi','E'))
M1=("flock? 9f:a2",-71,WF,"strong match, now",'s'); M2=("flock? 41:0c",-64,BT,"strong match, 3 s ago",'s'); M3=("Flock-3A9F1C",-80,WF,"weak match, 8 s ago",'w'); M4=("flock? 7d:e8",None,WF,"quiet for 2 min",'q')
TR=('possible tracker','near you for 10 min'); AT=('possible Wi-Fi attack','on Home')
TB=[TAGS[0],TAGS[1],TAGS[2],TAGS[3],TAGS[4]]
FL=('possible Flock camera','heard on Wi-Fi, -71')
FW=WL[:4]+[('flock? 9f:a2',-71,0,0,'possible Flock camera')]+WL[5:]
WARN=[('WarnTracker','Tracker warning, over any view',warn(dual(flag=8,bt=TB),*TR)),('TrackerList','The three kinds of tracker',lst('b',3,flag=3,data=TAGS)),
('TrackerSignal','Opened, still too far away to save',detail('b',flag='far')),('TrackerNear','Held close, ready to save',detail('b',flag='near')),('TrackerMine','Saved as mine',detail('b',flag='mine')),
('WarnAttack','Wi-Fi attack warning',warn(lst(flag=0),*AT)),('AttackSignal','That network, opened',detail('w',flag=True)),('WarnIdle','A warning while the hound is resting',warn(idle(True),*TR)),
('FlockNone','Nothing heard, none reported',flock()),('FlockOne','One heard',flock((M1,))),('FlockMany','Several heard',flock((M2,M1,M3,M4),11)),('FlockSignal','A match, opened',detail('w',flag='flock')),('FlockQuiet','A match that went quiet',flock((M4,),1)),
('FlockReported','Heard and reported together',flock((M1,M3),rep=REP,near=14)),('ReportedOnly','Reported, none heard',flock((),11,rep=REP,near=14)),('ReportedOpen','A reported camera, opened',reported()),('FindingGps','Still finding GPS',flock((),1,note=NOGPS)),('NoList','No camera list loaded',flock(note=NOLIST)),
('FlockWarn','The alert, over any other view',warn(dual(flag=4,wf=FW),*FL)),('FlockList','A match in the Wi-Fi list',lst('w',4,flag=4,data=FW)),('FlockIdle','The alert while resting',warn(idle(True),*FL))]
