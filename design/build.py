from snifr import *
from scope import scope, END as REND
import os,subprocess,glob
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
O='/mnt/project-files/snifr-screens/'
for f in glob.glob(O+'*.png')+glob.glob(O+'model/*.png'): os.remove(f)
enc=lambda out:subprocess.Popen(['ffmpeg','-y','-loglevel','error','-f','rawvideo','-pix_fmt','rgb24','-s','960x1280','-r','15','-i','-','-r','30','-c:v','libx264','-preset','slow','-crf','14','-pix_fmt','yuv420p','-vf','scale=out_color_matrix=bt709','-colorspace','bt709','-color_primaries','bt709','-color_trc','bt709','-movflags','+faststart',out],stdin=subprocess.PIPE)
p=enc(S+'boot.mp4')
fs=[]
for i in range(int(END*15)): p.stdin.write(boot(i/15).img(4).tobytes())
p.stdin.close(); assert p.wait()==0
subprocess.run(['cp',S+'boot.mp4',O+'snifr-boot.mp4'])
for i,(f,n,g) in enumerate(SCREENS+WARN): g.img(2).save(O+f+'.png')
boot(9.4).img(4).save(S+'poster.png')
# radar view: example video, two stills, and one sweep (4 s, loops) for the model
p=enc(S+'radar.mp4')
for i in range(int(REND*15)): p.stdin.write(scope(i/15).resize((960,1280),0).tobytes())
p.stdin.close(); assert p.wait()==0
subprocess.run(['cp',S+'radar.mp4',O+'snifr-radar.mp4'])
RAD=(('RadarTurn',5.0),('Radar',7.0))
for f,t in RAD: scope(t).resize((480,640),0).save(O+f+'.png')
scope(7.0).resize((960,1280),0).save(S+'radar-poster.png')
# webfont from the same bitmaps
U=64; names=['.notdef']+['c%02x'%c for c in range(32,127)]; gl={};
for n in names:
    pen=TTGlyphPen(None)
    if n!='.notdef':
        o=int(n[1:],16)*16
        for y in range(16):
            v=FONT[o+y]; x=0
            while x<8:
                if v>>(7-x)&1:
                    e=x
                    while e<8 and v>>(7-e)&1: e+=1
                    a,b,c,d=x*U,e*U,(13-y)*U,(12-y)*U
                    pen.moveTo((a,d));pen.lineTo((a,c));pen.lineTo((b,c));pen.lineTo((b,d));pen.closePath(); x=e
                else: x+=1
    gl[n]=pen.glyph()
fb=FontBuilder(1024,isTTF=True); fb.setupGlyphOrder(names); fb.setupCharacterMap({c:'c%02x'%c for c in range(32,127)})
fb.setupGlyf(gl); fb.setupHorizontalMetrics({n:(512,getattr(gl[n],'xMin',0) or 0) for n in names}); fb.setupHorizontalHeader(ascent=832,descent=-192)
fb.setupNameTable({'familyName':'Snifr Screen','styleName':'Regular'}); fb.setupOS2(sTypoAscender=832,sTypoDescender=-192,sTypoLineGap=0,usWinAscent=832,usWinDescent=192); fb.setupPost(isFixedPitch=1)
fb.font.flavor='woff2'; fb.save(S+'snifr.woff2')

# hand-off for the 3D model: raw 240x320 screens and one sheet of boot frames
os.makedirs(O+'model',exist_ok=True)
for f,n,g in SCREENS+WARN: g.img(1).save(O+'model/'+f+'-240x320.png')
for n,t in (('boot-1-checks',2.4),('boot-2-sniff',3.35),('boot-3-sneeze',6.5),('boot-4-logo',9.4)): boot(t).img().save(O+'model/'+n+'-240x320.png')
for f,t in RAD: scope(t).save(O+'model/'+f+'-240x320.png')
rs=Image.new('RGB',(10*240,6*320))
for i in range(60): rs.paste(scope(6+i/15),((i%10)*240,(i//10)*320))
rs.quantize(64).save(O+'model/radar-sweep-10x6-240x320-15fps.png',optimize=True)
N=int(END*15); C=15; assert -(-N//C)==12; sh=Image.new('RGB',(C*240,-(-N//C)*320))
for i in range(N): sh.paste(boot(i/15).img(1),((i%C)*240,(i//C)*320))
sh.quantize(64).save(O+'model/boot-frames-15x12-240x320-15fps.png',optimize=True); print(N,sh.size)
for f in ('snifr.py','scope.py','build.py'): subprocess.run(['cp',S+f,O+'model/'])
subprocess.run(['cp',S+'snifr.woff2',O+'model/'])

subprocess.run(['cp',S+'a8.h',O+'model/AsciiFont8x16-from-LovyanGFX.h'])
print({f:len(g.img().getcolors()) for f,n,g in SCREENS+WARN})
