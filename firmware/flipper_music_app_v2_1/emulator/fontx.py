import re,json,sys
src=open('/tmp/claude-0/-home-claude/0abea68a-0c74-5b3c-bfa0-64a45ba493b7/scratchpad/fwsrc/fw/lib/u8g2/u8g2_fonts.c',encoding='latin-1').read()
def arr(name):
    i=src.index('const uint8_t '+name+'[')
    j=src.index('=',i); k=src.index('";\n',j)+1
    parts=re.findall(r'"((?:[^"\\]|\\.)*)"',src[j+1:k])
    s=''.join(parts); out=bytearray(); t=0
    while t<len(s):
        c=s[t]
        if c=='\\':
            m=re.match(r'[0-7]{1,3}',s[t+1:])
            if m: out.append(int(m.group(0),8)); t+=1+len(m.group(0)); continue
            e=s[t+1]; out.append({'n':10,'t':9,'r':13,'\\':92,'"':34,"'":39,'?':63}[e]); t+=2; continue
        out.append(ord(c)); t+=1
    return bytes(out)
class BR:
    def __init__(s,d,p): s.d=d; s.p=p; s.b=0
    def u(s,n):
        v=s.d[s.p]>>s.b; bp=s.b+n
        if bp>=8:
            sh=8-s.b; s.p+=1; v|=(s.d[s.p] if s.p<len(s.d) else 0)<<sh; bp-=8
        s.b=bp; return v&((1<<n)-1)
    def s(s,n): return s.u(n)-(1<<(n-1))
def decode(name):
    d=arr(name); h=d[:23]
    b0,b1,bw,bh,bx,by,bdx=h[2],h[3],h[4],h[5],h[6],h[7],h[8]
    ascA=h[13] if h[13]<128 else h[13]-256
    glyphs={}; p=23
    while p<len(d):
        enc=d[p]; jmp=d[p+1]
        if jmp==0: break
        r=BR(d,p+2); w=r.u(bw); hh=r.u(bh); x=r.s(bx); y=r.s(by); dx=r.s(bdx)
        bits=[]
        if w>0:
            total=w*hh
            while len(bits)<total:
                a=r.u(b0); b=r.u(b1)
                while True:
                    bits+=[0]*a+[1]*b
                    if r.u(1)==0: break
            bits=bits[:total]
        rows=[sum(bits[j*w+i]<<i for i in range(w)) for j in range(hh)]
        glyphs[enc]=[dx,x,y,w,hh,rows]; p+=jmp
    return {'ascent':ascA,'g':{str(k):v for k,v in glyphs.items() if 32<=k<127}}
F=[decode('u8g2_font_helvB08_tr'),decode('u8g2_font_haxrcorp4089_tr')]
for f in F: print(f['ascent'],len(f['g']))
open('fonts.json','w').write(json.dumps(F,separators=(',',':')))
def show(f,s):
    rows=[[' ']*100 for _ in range(14)]; cx=0
    for ch in s:
        dx,x,y,w,h,rr=f['g'][str(ord(ch))]; top=10-(h+y)
        for j in range(h):
            for i in range(w):
                if rr[j]>>i&1: rows[top+j][cx+x+i]='#'
        cx+=dx
    print('\n'.join(''.join(r).rstrip() for r in rows))
show(F[0],'DRUMS 120'); show(F[1],'Kick 1 OK lang=Play')
