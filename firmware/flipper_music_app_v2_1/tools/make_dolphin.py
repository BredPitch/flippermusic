"""Zeichnet den Pixel-Delfin fuer den Bildschirmschoner (images/dolphin_up.png, dolphin_down.png).
Aufruf im App-Ordner: python tools/make_dolphin.py  (braucht Pillow). Eigene Zeichnung aus Ellipsen/Polygonen."""
import os
from PIL import Image, ImageDraw, ImageFilter
import math
W,H,S=44,40,8
def ell(d,cx,cy,rx,ry,ang=0,fill=255):
    pts=[]
    for i in range(72):
        t=2*math.pi*i/72; x=rx*math.cos(t); y=ry*math.sin(t)
        a=math.radians(ang); pts.append(((cx+x*math.cos(a)-y*math.sin(a))*S,(cy+x*math.sin(a)+y*math.cos(a))*S))
    d.polygon(pts,fill=fill)
def poly(d,pts,fill=255): d.polygon([(x*S,y*S) for x,y in pts],fill=fill)
def mask(draw_fn):
    im=Image.new('L',(W*S,H*S),0); d=ImageDraw.Draw(im); draw_fn(d)
    return im.resize((W,H),Image.BOX).point(lambda v:255 if v>=110 else 0)
def outline(m):
    o=Image.new('1',(W,H),1); p=m.load()
    def inside(x,y): return 0<=x<W and 0<=y<H and p[x,y]
    for y in range(H):
        for x in range(W):
            if p[x,y] and not (inside(x-1,y) and inside(x+1,y) and inside(x,y-1) and inside(x,y+1)): o.putpixel((x,y),0)
    return o
def body(d):
    ell(d,18,24,8,13,-22)        # Koerper, nach vorn geneigt
    ell(d,23,11.5,6.8,6.3)       # Kopf (Melone)
    ell(d,32,13.6,6.2,2.3,6)     # Schnauze
    poly(d,[(12,14),(5,9),(6,13),(9,22)])     # Rueckenflosse, nach hinten oben
    poly(d,[(12,33),(16,34),(12,37.5),(8,36)])  # Schwanzstiel
    ell(d,7.5,37.5,6.5,1.8,-12)  # Fluke links
    ell(d,15.5,38,5,1.6,10)      # Fluke rechts
def flip_up(d): poly(d,[(23,25),(32,19),(34,21),(26,29)])
def flip_down(d): poly(d,[(23,25),(34,30),(33,33),(24,30)])
def sprite(fl):
    m=mask(body); o=outline(m)
    fm=mask(fl); fo=outline(fm)
    px=o.load(); fp=fo.load(); fmp=fm.load()
    for y in range(H):
        for x in range(W):
            if fmp[x,y]: px[x,y]=fp[x,y]   # Flosse deckt Koerperlinie ab
    d=ImageDraw.Draw(o)
    d.rectangle((24,10,25,11),fill=0)            # Auge
    d.line([(30,15),(36,15)],fill=0)             # Maul
    d.point([(29,14)],fill=0)                    # Mundwinkel (Laecheln)
    d.arc((14,14,34,44),205,262,fill=0)          # Bauchlinie
    return o
ims={'up':sprite(flip_up),'down':sprite(flip_down)}
OUT=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','images')
for k,v in ims.items(): v.save(os.path.join(OUT,f'dolphin_{k}.png'))
big=Image.new('1',(W*12+12,H*6),1)
for i,k in enumerate(ims): big.paste(ims[k].resize((W*6,H*6),Image.NEAREST),(i*(W*6+12),0))
big.save(os.path.join(os.path.dirname(os.path.abspath(__file__)),'dolphin_preview.png'))
