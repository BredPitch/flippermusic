"""Zeichnet den Pixel-Delfin fuer den Bildschirmschoner (seit App 2.3) - eigene Zeichnung im Stil der Flipper-Animationen.
Aufruf im App-Ordner: python tools/make_dolphin.py  (braucht Pillow). Schreibt nach images/:
  dph_body.png / dph_body_m.png   Kopf und Oberkoerper mit Kopfhoerer: Linien samt Aussenkontur (schwarz) und Maske (Flaeche)
  dph_arm_l/_r(.png, _m.png)      Flossen-Arme mit Umriss und Maske
  dph_up_l(.png, _m.png)          linker Arm hochgerissen (Break am Szenenende)
In der App wird erst die Maske weiss, dann die Linien schwarz gezeichnet (Szene hat schwarzen Hintergrund)."""
import os
from PIL import Image, ImageDraw
import math
S=8
def blank(w,h): return Image.new('L',(w*S,h*S),0)
def ell(img,cx,cy,rx,ry,ang=0,fill=255):
    d=ImageDraw.Draw(img); a=math.radians(ang); pts=[]
    for i in range(96):
        t=2*math.pi*i/96; x=rx*math.cos(t); y=ry*math.sin(t)
        pts.append(((cx+x*math.cos(a)-y*math.sin(a))*S,(cy+x*math.sin(a)+y*math.cos(a))*S))
    d.polygon(pts,fill=fill)
def poly(img,pts,fill=255): ImageDraw.Draw(img).polygon([(x*S,y*S) for x,y in pts],fill=fill)
def down(img,thr=128):
    w,h=img.width//S,img.height//S
    return img.resize((w,h),Image.BOX).point(lambda v:1 if v>=thr else 0)
def to_px(m):  # 0/1 image -> set of pixels
    w,h=m.size; p=m.load(); return {(x,y) for y in range(h) for x in range(w) if p[x,y]}
def edge(px):
    return {(x,y) for (x,y) in px if not all(q in px for q in ((x-1,y),(x+1,y),(x,y-1),(x,y+1)))}

def ring(px):  # schwarze Kontur aussen herum, trennt die Figur von Licht und Smiley dahinter
    return {(x+i,y+j) for x,y in px for i,j in ((1,0),(-1,0),(0,1),(0,-1))}-px
def shift(px): return {(x+1,y+1) for x,y in px}  # 1 Pixel Rand fuer die Kontur
W,H=56,46
# --- Koerper-Silhouette
sil=blank(W,H)
ell(sil,23,17,16.5,15)          # Kopf (Melone), gross
poly(sil,[(30,15.5),(40,18.5),(47,20.3)]+[(46.5+3.8*math.cos(math.radians(a)),24.2+3.9*math.sin(math.radians(a))) for a in range(-90,91,15)]+[(40,28.6),(32,29.5),(29,28)])  # Schnauze, runde Spitze
ell(sil,23,41,19,14)            # Rumpf
poly(sil,[(8,24),(38,24),(42,42),(4,42)])
body=to_px(down(sil))
lines=set()
def L(x0,y0,x1,y1):
    n=max(abs(x1-x0),abs(y1-y0),1)
    for i in range(n+1): lines.add((round(x0+(x1-x0)*i/n),round(y0+(y1-y0)*i/n)))
def P(*pts):
    for a,b in zip(pts,pts[1:]): L(*a,*b)
# grosses Auge mit Glanzpunkt, Braue
eye={(x,y) for x in range(28,34) for y in range(11,18) if ((x-30.5)/3.0)**2+((y-14)/3.6)**2<=1}
lines|=eye
hl={(29,12),(30,12),(29,13)}
P((27,8),(29,7),(32,7),(34,8))
# Stirnfalte zur Schnauze, Maul mit Laecheln, Kinn
P((36,17),(38,18))
P((35,22),(37,23.5),(42,24.2),(46,24.2),(48,23.6),(49,22.8))
P((33,21),(35,22))
P((39,27.6),(43,27.2))
# Kopfhoerer
band=set()
for t in range(0,121):
    a=math.radians(195+1.25*t)
    for r in (13.4,14.4):
        band.add((round(23+r*math.cos(a)),round(17+r*math.sin(a)*0.95)))
band={(x,y) for (x,y) in band if y<=12 and x<=26}
cup={(x,y) for x in range(4,14) for y in range(11,25) if ((x-8.7)/4.6)**2+((y-18)/6.4)**2<=1}
cup_in={(x,y) for (x,y) in cup if ((x-8.7)/2.6)**2+((y-18)/4.4)**2<=1}
# Bauch
P((26,33),(29,37),(30,42),(29,46))
body|=cup
img_lines=(lines|band|(cup-cup_in)|{(9,17),(9,18),(9,19)})-hl
OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','images')
os.makedirs(OUT,exist_ok=True)
def save(pxset,w,h,name):
    name=os.path.join(OUT,name)
    im=Image.new('1',(w,h),1)
    for (x,y) in pxset:
        if 0<=x<w and 0<=y<h: im.putpixel((x,y),0)
    im.save(name)
save(shift(body),W+2,H+2,'dph_body_m.png'); save(shift(img_lines|ring(body)),W+2,H+2,'dph_body.png')
# --- Flossen-Arme (mit Umriss), Schulter oben links im Sprite
def arm(ang,name,mirror=False):
    a=blank(20,20); ell(a,10,9.5,4.3,9.2,22); ell(a,7,16,3.2,3.0)
    px=to_px(down(a))
    if ang>0: px={(19-x,y) for x,y in px}
    if mirror: px={(19-x,y) for x,y in px}
    save(px,20,20,name+'_m.png'); save(edge(px),20,20,name+'.png')
arm(-1,'dph_arm_l'); arm(1,'dph_arm_r')
# --- Arm hoch: Schulter unten rechts, Spitze oben links
a=blank(20,20); ell(a,9.5,10,4.0,10.2,-38); ell(a,14.5,16,3.4,3.2)
px=to_px(down(a)); save(shift(px),22,22,'dph_up_l_m.png'); save(shift(ring(px)),22,22,'dph_up_l.png')
