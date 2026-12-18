(()=>{
"use strict";
const WASM_B64="__WASM__";
const $=id=>document.getElementById(id);
const PIN_PB14=10;
let X=null, mem=null;
/* ---------------- Display 128 x 64, 1 Bit */
const W=128,H=64, fb=new Uint8Array(W*H);
let color=1, font=0, dirty=true;
const lcd=$('emuLcd'), lctx=lcd.getContext('2d');
/* Original-Schriften des Flipper (u8g2 helvB08 = FontPrimary, haxrcorp4089 = FontSecondary), aus der Firmware dekodiert */
const FONTS=[{"ascent":8,"g":{"32":[3,0,1,0,0,[]],"33":[4,1,0,2,8,[3,3,3,3,1,1,0,3]],"34":[5,1,5,3,3,[5,5,5]],"35":[6,-1,0,7,7,[20,20,126,20,63,10,10]],"36":[6,0,-1,5,10,[4,14,21,7,14,28,20,21,14,4]],"37":[8,0,0,7,8,[70,45,22,8,8,52,106,49]],"38":[8,0,0,7,8,[14,27,27,14,123,51,59,110]],"39":[3,1,5,1,3,[1,1,1]],"40":[4,0,-2,3,10,[4,6,2,3,3,3,3,2,6,4]],"41":[4,0,-2,3,10,[1,3,2,6,6,6,6,2,3,1]],"42":[4,0,5,3,3,[5,2,5]],"43":[6,0,1,6,5,[12,12,63,12,12]],"44":[3,0,-2,2,4,[3,3,2,1]],"45":[5,0,3,4,1,[15]],"46":[3,0,0,2,2,[3,3]],"47":[4,0,0,4,8,[8,8,4,4,2,2,1,1]],"48":[6,0,0,5,8,[14,27,27,27,27,27,27,14]],"49":[6,1,0,3,8,[6,7,6,6,6,6,6,6]],"50":[6,0,0,5,8,[14,27,24,24,12,6,3,31]],"51":[6,0,0,5,8,[14,27,24,12,24,24,27,14]],"52":[6,0,0,6,8,[16,24,28,26,25,63,24,24]],"53":[6,0,0,5,8,[31,3,3,15,24,25,27,14]],"54":[6,0,0,5,8,[14,27,3,15,27,27,27,14]],"55":[6,0,0,5,8,[31,24,24,12,12,6,6,6]],"56":[6,0,0,5,8,[14,27,27,14,27,27,27,14]],"57":[6,0,0,5,8,[14,27,27,27,30,24,27,14]],"58":[3,0,0,2,6,[3,3,0,0,3,3]],"59":[3,0,-2,2,8,[3,3,0,0,3,3,2,1]],"60":[5,0,1,4,5,[12,6,3,6,12]],"61":[6,0,2,5,3,[31,0,31]],"62":[5,0,1,4,5,[3,6,12,6,3]],"63":[6,0,0,5,8,[14,27,24,12,6,6,0,6]],"64":[11,0,-1,10,9,[248,262,690,585,581,293,217,2,124]],"65":[8,0,0,7,8,[28,28,54,54,54,127,99,99]],"66":[7,0,0,6,8,[31,51,51,31,51,51,51,31]],"67":[8,0,0,7,8,[60,102,67,3,3,67,102,60]],"68":[7,0,0,6,8,[15,27,51,51,51,51,27,15]],"69":[6,0,0,5,8,[31,3,3,31,3,3,3,31]],"70":[6,0,0,5,8,[31,3,3,15,3,3,3,3]],"71":[8,0,0,7,8,[60,102,67,3,115,99,102,92]],"72":[7,0,0,6,8,[51,51,51,63,51,51,51,51]],"73":[3,0,0,2,8,[3,3,3,3,3,3,3,3]],"74":[6,0,0,5,8,[24,24,24,24,24,24,27,14]],"75":[7,0,0,7,8,[51,27,15,7,15,27,51,99]],"76":[6,0,0,5,8,[3,3,3,3,3,3,3,31]],"77":[10,0,0,9,8,[387,455,455,495,427,443,403,403]],"78":[8,0,0,7,8,[99,103,103,107,107,115,115,99]],"79":[8,0,0,7,8,[28,54,99,99,99,99,54,28]],"80":[7,0,0,6,8,[31,51,51,51,31,3,3,3]],"81":[8,0,-1,7,9,[28,54,99,99,99,107,54,60,64]],"82":[7,0,0,6,8,[31,51,51,51,31,51,51,51]],"83":[7,0,0,6,8,[30,51,7,30,56,49,51,30]],"84":[7,0,0,6,8,[63,12,12,12,12,12,12,12]],"85":[7,0,0,6,8,[51,51,51,51,51,51,51,30]],"86":[8,0,0,7,8,[99,99,54,54,54,28,28,8]],"87":[11,0,0,10,8,[819,819,819,438,438,510,204,204]],"88":[8,0,0,7,8,[99,99,54,28,28,54,99,99]],"89":[9,0,0,8,8,[195,195,102,102,60,24,24,24]],"90":[7,0,0,6,8,[63,48,24,12,14,6,3,63]],"91":[4,0,-2,3,10,[7,3,3,3,3,3,3,3,3,7]],"92":[4,0,0,4,8,[1,1,2,2,4,4,8,8]],"93":[4,0,-2,3,10,[7,6,6,6,6,6,6,6,6,7]],"94":[5,0,4,4,4,[6,15,9,9]],"95":[6,0,-2,6,1,[63]],"96":[3,0,7,2,2,[1,2]],"97":[6,0,0,6,6,[14,25,30,27,27,54]],"98":[6,0,0,5,8,[3,3,15,27,27,27,27,15]],"99":[5,0,0,4,6,[14,11,3,3,11,14]],"100":[6,0,0,5,8,[24,24,30,27,27,27,27,30]],"101":[6,0,0,5,6,[14,27,31,3,27,14]],"102":[4,-1,0,5,8,[28,6,15,6,6,6,6,6]],"103":[6,0,-2,5,8,[22,27,27,27,27,30,24,14]],"104":[6,0,0,5,8,[3,3,15,27,27,27,27,27]],"105":[3,0,0,2,8,[3,0,3,3,3,3,3,3]],"106":[3,-1,-2,3,10,[6,0,6,6,6,6,6,6,6,3]],"107":[6,0,0,6,8,[3,3,27,15,7,15,27,51]],"108":[3,0,0,2,8,[3,3,3,3,3,3,3,3]],"109":[9,0,0,8,6,[109,219,219,219,219,219]],"110":[6,0,0,5,6,[13,27,27,27,27,27]],"111":[6,0,0,5,6,[14,27,27,27,27,14]],"112":[6,0,-2,5,8,[13,27,27,27,27,15,3,3]],"113":[6,0,-2,5,8,[22,27,27,27,27,30,24,24]],"114":[4,0,0,4,6,[13,7,3,3,3,3]],"115":[6,0,0,5,6,[14,27,14,24,27,14]],"116":[4,-1,0,4,8,[6,6,15,6,6,6,6,12]],"117":[6,0,0,5,6,[27,27,27,27,27,22]],"118":[6,0,0,5,6,[27,27,27,10,14,4]],"119":[8,0,0,7,6,[107,107,107,54,54,54]],"120":[7,0,0,6,6,[51,30,12,30,51,51]],"121":[6,0,-2,5,8,[27,27,27,27,30,12,12,6]],"122":[6,0,0,5,6,[31,24,12,6,3,31]],"123":[5,0,-2,4,10,[12,6,6,6,3,6,6,6,6,12]],"124":[3,1,-2,1,10,[1,1,1,1,1,1,1,1,1,1]],"125":[5,0,-2,4,10,[3,6,6,6,12,6,6,6,6,3]],"126":[6,0,3,5,2,[22,13]]}},{"ascent":7,"g":{"32":[2,0,0,0,0,[]],"33":[2,0,0,1,7,[1,1,1,1,1,0,1]],"34":[4,0,4,3,3,[5,5,5]],"35":[6,0,1,5,5,[10,31,10,31,10]],"36":[6,0,-1,5,9,[4,14,21,5,14,20,21,14,4]],"37":[8,0,0,7,7,[66,37,18,8,36,82,33]],"38":[7,0,0,6,7,[6,9,9,38,41,17,46]],"39":[2,0,4,1,3,[1,1,1]],"40":[4,0,-1,3,9,[4,2,1,1,1,1,1,2,4]],"41":[4,0,-1,3,9,[1,2,4,4,4,4,4,2,1]],"42":[6,0,2,5,5,[4,21,14,21,4]],"43":[6,0,1,5,5,[4,4,31,4,4]],"44":[3,0,-1,2,3,[2,2,1]],"45":[6,0,3,5,1,[31]],"46":[2,0,0,1,1,[1]],"47":[8,0,0,7,7,[64,32,16,8,4,2,1]],"48":[6,0,0,5,7,[14,17,25,21,19,17,14]],"49":[3,0,0,2,7,[2,3,2,2,2,2,2]],"50":[6,0,0,5,7,[14,17,16,8,4,2,31]],"51":[6,0,0,5,7,[14,17,16,12,16,17,14]],"52":[6,0,0,5,7,[8,12,10,9,31,8,8]],"53":[6,0,0,5,7,[31,1,15,16,16,17,14]],"54":[6,0,0,5,7,[14,17,1,15,17,17,14]],"55":[6,0,0,5,7,[31,16,16,8,8,4,4]],"56":[6,0,0,5,7,[14,17,17,14,17,17,14]],"57":[6,0,0,5,7,[14,17,17,30,16,17,14]],"58":[2,0,1,1,4,[1,0,0,1]],"59":[3,0,-1,2,6,[2,0,0,2,2,1]],"60":[4,0,1,3,5,[4,2,1,2,4]],"61":[6,0,2,5,3,[31,0,31]],"62":[4,0,1,3,5,[1,2,4,2,1]],"63":[6,0,0,5,7,[14,17,16,8,4,0,4]],"64":[9,0,0,8,8,[126,129,185,165,165,121,1,126]],"65":[6,0,0,5,7,[14,17,17,31,17,17,17]],"66":[6,0,0,5,7,[15,17,17,15,17,17,15]],"67":[6,0,0,5,7,[14,17,1,1,1,17,14]],"68":[6,0,0,5,7,[15,17,17,17,17,17,15]],"69":[6,0,0,5,7,[31,1,1,15,1,1,31]],"70":[6,0,0,5,7,[31,1,1,15,1,1,1]],"71":[6,0,0,5,7,[14,17,1,25,17,17,14]],"72":[6,0,0,5,7,[17,17,17,31,17,17,17]],"73":[2,0,0,1,7,[1,1,1,1,1,1,1]],"74":[6,0,0,5,7,[16,16,16,16,16,17,14]],"75":[6,0,0,5,7,[17,9,5,3,5,9,17]],"76":[6,0,0,5,7,[1,1,1,1,1,1,31]],"77":[8,0,0,7,7,[65,99,85,73,65,65,65]],"78":[6,0,0,5,7,[17,17,19,21,25,17,17]],"79":[6,0,0,5,7,[14,17,17,17,17,17,14]],"80":[6,0,0,5,7,[15,17,17,15,1,1,1]],"81":[6,0,-1,5,8,[14,17,17,17,17,17,14,16]],"82":[6,0,0,5,7,[15,17,17,15,5,9,17]],"83":[6,0,0,5,7,[14,17,1,14,16,17,14]],"84":[6,0,0,5,7,[31,4,4,4,4,4,4]],"85":[6,0,0,5,7,[17,17,17,17,17,17,14]],"86":[6,0,0,5,7,[17,17,17,10,10,4,4]],"87":[8,0,0,7,7,[73,73,73,73,73,73,54]],"88":[6,0,0,5,7,[17,17,10,4,10,17,17]],"89":[6,0,0,5,7,[17,17,10,4,4,4,4]],"90":[6,0,0,5,7,[31,16,8,4,2,1,31]],"91":[4,0,-1,3,9,[7,1,1,1,1,1,1,1,7]],"92":[8,0,0,7,7,[1,2,4,8,16,32,64]],"93":[4,0,-1,3,9,[7,4,4,4,4,4,4,4,7]],"94":[6,0,4,5,3,[4,10,17]],"95":[6,0,0,5,1,[31]],"96":[4,0,4,3,3,[1,2,4]],"97":[5,0,0,4,5,[14,9,9,9,14]],"98":[5,0,0,4,7,[1,1,7,9,9,9,7]],"99":[5,0,0,4,5,[6,9,1,9,6]],"100":[5,0,0,4,7,[8,8,14,9,9,9,14]],"101":[5,0,0,4,5,[6,9,15,1,6]],"102":[3,0,0,2,7,[2,1,1,3,1,1,1]],"103":[5,0,-2,4,7,[14,9,9,9,14,8,6]],"104":[5,0,0,4,7,[1,1,7,9,9,9,9]],"105":[2,0,0,1,7,[1,0,1,1,1,1,1]],"106":[3,0,-2,2,9,[2,0,2,2,2,2,2,2,1]],"107":[5,0,0,4,7,[1,1,9,5,3,5,9]],"108":[2,0,0,1,7,[1,1,1,1,1,1,1]],"109":[8,0,0,7,5,[55,73,73,73,73]],"110":[5,0,0,4,5,[7,9,9,9,9]],"111":[5,0,0,4,5,[6,9,9,9,6]],"112":[5,0,-2,4,7,[7,9,9,9,7,1,1]],"113":[5,0,-2,4,7,[14,9,9,9,14,8,8]],"114":[4,0,0,3,5,[7,1,1,1,1]],"115":[4,0,0,3,5,[6,1,2,4,3]],"116":[4,0,0,3,7,[2,2,7,2,2,2,2]],"117":[5,0,0,4,5,[9,9,9,9,14]],"118":[5,0,0,4,5,[9,9,9,9,6]],"119":[8,0,0,7,5,[73,73,73,73,54]],"120":[5,0,0,4,5,[9,9,6,9,9]],"121":[5,0,-2,4,7,[9,9,9,9,14,8,6]],"122":[5,0,0,4,5,[15,8,6,1,15]],"123":[4,0,-1,3,9,[4,2,2,2,1,2,2,2,4]],"124":[2,0,-1,1,9,[1,1,1,1,1,1,1,1,1]],"125":[4,0,-1,3,9,[1,2,2,2,4,2,2,2,1]],"126":[7,0,3,6,2,[38,25]]}}];
function px(x,y){ if(x<0||y<0||x>=W||y>=H)return; const i=y*W+x; fb[i]= color===2? fb[i]^1 : color; }
function box(x,y,w,h){ for(let j=y;j<y+h;j++)for(let i=x;i<x+w;i++)px(i,j); }
function frame(x,y,w,h){ if(w<=0||h<=0)return; for(let i=x;i<x+w;i++){px(i,y);px(i,y+h-1);} for(let j=y;j<y+h;j++){px(x,j);px(x+w-1,j);} }
function line(x0,y0,x1,y1){ let dx=Math.abs(x1-x0),sx=x0<x1?1:-1,dy=-Math.abs(y1-y0),sy=y0<y1?1:-1,e=dx+dy;
  for(;;){px(x0,y0); if(x0===x1&&y0===y1)break; const e2=2*e; if(e2>=dy){e+=dy;x0+=sx;} if(e2<=dx){e+=dx;y0+=sy;}} }
function inCorner(dx,dy,r){ const cx=r-dx-0.5, cy=r-dy-0.5; return cx>0&&cy>0&&cx*cx+cy*cy>r*r; }
function rbox(x,y,w,h,r){ for(let j=0;j<h;j++)for(let i=0;i<w;i++){
  const dx=Math.min(i,w-1-i), dy=Math.min(j,h-1-j); if(dx<r&&dy<r&&inCorner(dx,dy,r))continue; px(x+i,y+j);} }
function rframe(x,y,w,h,r){ for(let j=0;j<h;j++)for(let i=0;i<w;i++){
  const dx=Math.min(i,w-1-i), dy=Math.min(j,h-1-j); if(dx<r&&dy<r&&inCorner(dx,dy,r))continue;
  const edge= i===0||j===0||i===w-1||j===h-1 || (dx<r&&dy<r&&(inCorner(Math.max(0,dx-1),dy,r)||inCorner(dx,Math.max(0,dy-1),r)));
  if(edge)px(x+i,y+j);} }
function cstr(p){ const u=new Uint8Array(mem.buffer); let s=''; while(u[p])s+=String.fromCharCode(u[p++]); return s; }
function glyph(ch){ return FONTS[font].g[ch.charCodeAt(0)]||FONTS[font].g[63]; }
function textWidth(s){ let w=0,last=null; for(const ch of s){ last=glyph(ch); w+=last[0]; }
  if(last&&last[3]) w=w-last[0]+last[3]+last[1]; return w; }
function ascent(){ return FONTS[font].ascent; }
function text(x,y,s){ /* y = Grundlinie, nur gesetzte Pixel zeichnen (Font-Modus 1) */
  for(const ch of s){ const [dx,ox,oy,w,h,rows]=glyph(ch); const top=y-(h+oy);
    for(let j=0;j<h;j++){ const r=rows[j]; for(let i=0;i<w;i++) if((r>>i)&1) px(x+ox+i,top+j); }
    x+=dx; } }
const env={
  cv_clear:()=>{fb.fill(0);color=1;dirty=true;},
  cv_font:(c,f)=>{font=f;}, cv_color:(c,col)=>{color=col;},
  cv_str:(c,x,y,s)=>text(x,y,cstr(s)),
  cv_str_al:(c,x,y,h,v,s)=>{ s=cstr(s); const w=textWidth(s);
    if(h===1)x-=w; else if(h===4)x-=Math.floor(w/2);
    if(v===2)y+=ascent(); else if(v===4)y+=Math.floor(ascent()/2);
    text(x,y,s); },
  cv_line:(c,a,b,d,e)=>line(a,b,d,e), cv_box:(c,x,y,w,h)=>box(x,y,w,h), cv_frame:(c,x,y,w,h)=>frame(x,y,w,h),
  cv_rbox:(c,x,y,w,h,r)=>rbox(x,y,w,h,r), cv_rframe:(c,x,y,w,h,r)=>rframe(x,y,w,h,r), cv_dot:(c,x,y)=>px(x,y),
  pin_write:(id,l)=>{ if(id===PIN_PB14) $('emuLedRec').classList.toggle('on',!!l); },
  notify:k=>notifyFx(k)
};
const img=lctx.createImageData(W,H);
function paint(){ const css=getComputedStyle(document.documentElement);
  const on=[0x1a,0x12,0x06], off=[0xff,0x82,0x00];
  for(let i=0;i<W*H;i++){ const c=fb[i]?on:off; img.data[i*4]=c[0];img.data[i*4+1]=c[1];img.data[i*4+2]=c[2];img.data[i*4+3]=255; }
  lctx.putImageData(img,0,0); }

/* ---------------- LED und Vibration */
let rgb=[0,0,0];
function notifyFx(k){
  if(k===20)rgb=[0,0,0]; else if(k===1)rgb[0]=1; else if(k===2)rgb[1]=1; else if(k===3)rgb[2]=1;
  else if(k===10){ const d=$('emuDev'); d.classList.remove('shake'); void d.offsetWidth; d.classList.add('shake'); }
  const el=$('emuRgb'), on=rgb.some(v=>v);
  el.style.background= on? `rgb(${rgb[0]*255},${rgb[1]*255},${rgb[2]*255})` : '#555';
  el.style.boxShadow= on? `0 0 8px rgb(${rgb[0]*255},${rgb[1]*255},${rgb[2]*255})` : 'inset 0 0 0 1px #0005';
}

/* ---------------- WebAssembly laden */
async function load(){
  const bin=Uint8Array.from(atob(WASM_B64),c=>c.charCodeAt(0));
  const {instance}=await WebAssembly.instantiate(bin,{env});
  X=instance.exports; mem=X.memory;
  X.emu_init((Math.random()*0xffffffff)>>>0);
  for(let i=0;i<4;i++) X.emu_set_pot(i,potVal[i]);
  X.emu_draw(); paint();
}

/* ---------------- Flipper-Tasten wie im Input-Dienst: Press, nach 300 ms Long, dann alle 150 ms Repeat; Short + Release beim Loslassen */
const held=new Map();
function keyDown(k){ if(!X||held.has(k))return; X.emu_input(k,0); const st={n:0};
  st.t=setInterval(()=>{ st.n++; if(st.n===2)X.emu_input(k,3); else if(st.n>2)X.emu_input(k,4); },150);
  held.set(k,st); document.querySelector(`.dk[data-key="${k}"]`)?.classList.add('down-held'); }
function keyUp(k){ const st=held.get(k); if(!st)return; clearInterval(st.t); held.delete(k);
  if(st.n<2)X.emu_input(k,2); X.emu_input(k,1); document.querySelector(`.dk[data-key="${k}"]`)?.classList.remove('down-held'); }
document.querySelectorAll('#emu .dk').forEach(b=>{ const k=+b.dataset.key;
  b.addEventListener('pointerdown',e=>{e.preventDefault();b.setPointerCapture(e.pointerId);keyDown(k);});
  b.addEventListener('pointerup',()=>keyUp(k)); b.addEventListener('pointercancel',()=>keyUp(k));
  b.addEventListener('keydown',e=>{ if((e.key==='Enter'||e.key===' ')&&!e.repeat){e.preventDefault();e.stopPropagation();keyDown(k);} });
  b.addEventListener('keyup',e=>{ if(e.key==='Enter'||e.key===' '){e.preventDefault();keyUp(k);} });
});

/* ---------------- Shield: Potis und Taster */
const potNames=[['FILTER','RV1 · PA6'],['RESONANCE','RV2 · PA4'],['ATTACK','RV3 · PC1'],['RELEASE','RV4 · PC0']];
const potVal=[100/127,20/127,10/127,40/127];
const kn=$('emuKnobs');
potNames.forEach(([n,p],i)=>{
  const w=document.createElement('div'); w.className='knobwrap';
  w.innerHTML=`<div class="knob" tabindex="0" role="slider" aria-label="${n}" aria-valuemin="0" aria-valuemax="100"></div><span class="klabel">${n}</span><span class="klabel">${p}</span>`;
  kn.appendChild(w); const k=w.firstChild;
  const set=v=>{ v=Math.max(0,Math.min(1,v)); potVal[i]=v; k.style.setProperty('--rot',(-150+v*300)+'deg'); k.setAttribute('aria-valuenow',Math.round(v*100)); if(X)X.emu_set_pot(i,v); };
  set(potVal[i]);
  let y0=0,v0=0; k.addEventListener('pointerdown',e=>{k.setPointerCapture(e.pointerId);y0=e.clientY;v0=potVal[i];});
  k.addEventListener('pointermove',e=>{ if(k.hasPointerCapture(e.pointerId)) set(v0+(y0-e.clientY)/150); });
  k.addEventListener('keydown',e=>{ const m={ArrowUp:.03,ArrowRight:.03,ArrowDown:-.03,ArrowLeft:-.03,PageUp:.1,PageDown:-.1}[e.key];
    if(m!==undefined){e.preventDefault();e.stopPropagation();set(potVal[i]+m);} });
  k.addEventListener('wheel',e=>{e.preventDefault();set(potVal[i]-Math.sign(e.deltaY)*.03);},{passive:false});
});
function holdButton(el,on,off){ const d=e=>{e.preventDefault();el.setPointerCapture?.(e.pointerId);el.classList.add('held');on();};
  const u=()=>{ if(el.classList.contains('held')){el.classList.remove('held');off();} };
  el.addEventListener('pointerdown',d); el.addEventListener('pointerup',u); el.addEventListener('pointercancel',u);
  el.addEventListener('keydown',e=>{ if((e.key==='Enter'||e.key===' ')&&!e.repeat){e.preventDefault();e.stopPropagation();el.classList.add('held');on();} });
  el.addEventListener('keyup',e=>{ if(e.key==='Enter'||e.key===' '){e.preventDefault();u();} });
  return {on:()=>{el.classList.add('held');on();},off:u}; }
const sb=[0,1,2,3].map(i=>holdButton($('eb'+i),()=>X&&X.emu_set_button(i,1),()=>X&&X.emu_set_button(i,0)));
const irB=holdButton($('emuIr'),()=>X&&X.emu_ir_hold(1),()=>X&&X.emu_ir_hold(0));
const txB=holdButton($('emuTx'),()=>X&&X.emu_rf_tx(1),()=>X&&X.emu_rf_tx(0));
$('emuNoise').addEventListener('input',e=>{ $('emuNoiseV').textContent=e.target.value; X&&X.emu_rf_noise(+e.target.value); });

/* ---------------- Tastatur (nur solange der Flipper an ist) */
const KEYMAP={ArrowUp:0,ArrowDown:1,ArrowRight:2,ArrowLeft:3,Enter:4,Backspace:5,Escape:5};
const SHIELDKEY={' ':0,r:1,R:1,Shift:2,c:3,C:3};
window.addEventListener('keydown',e=>{
  if(!running||e.target.closest?.('input,select,[role=slider],.dk,.tact button,.srcrow button'))return;
  if(e.key in KEYMAP){ e.preventDefault(); e.stopImmediatePropagation(); if(!e.repeat)keyDown(KEYMAP[e.key]); return; }
  if(e.key in SHIELDKEY){ e.preventDefault(); e.stopImmediatePropagation(); if(!e.repeat)sb[SHIELDKEY[e.key]].on(); return; }
  if(e.key==='i'||e.key==='I'){ e.preventDefault(); e.stopImmediatePropagation(); if(!e.repeat)irB.on(); return; }
  if(e.key==='f'||e.key==='F'){ e.preventDefault(); e.stopImmediatePropagation(); if(!e.repeat)txB.on(); return; }
},true);
window.addEventListener('keyup',e=>{
  if(!running)return;
  if(e.key in KEYMAP){ e.stopImmediatePropagation(); keyUp(KEYMAP[e.key]); }
  else if(e.key in SHIELDKEY){ e.stopImmediatePropagation(); sb[SHIELDKEY[e.key]].off(); }
  else if(e.key==='i'||e.key==='I'){ e.stopImmediatePropagation(); irB.off(); }
  else if(e.key==='f'||e.key==='F'){ e.stopImmediatePropagation(); txB.off(); }
},true);

/* ---------------- Audio: Emulator taktet mit 15.625 Hz, Browser resampelt */
let actx=null, node=null, gain=null, running=false, srcPos=0, prev=128, cur=128, msAcc=0;
const SR_APP=15625;
let hp=0,hpPrev=0,lp=0,b1=0,b2=0;
function process(e){
  const out=e.outputBuffer.getChannelData(0), n=out.length, sr=actx.sampleRate, step=SR_APP/sr;
  const need=Math.ceil(srcPos+n*step)+1;
  const src=new Uint8Array(need+1); src[0]=cur;
  let got=1; while(got<need+1){ const k=Math.min(4096,need+1-got); const p=X.emu_render(k); src.set(new Uint8Array(mem.buffer,p,k),got); got+=k;
    msAcc+=k/15.625; const ms=Math.floor(msAcc); if(ms>0){X.emu_advance_ms(ms);msAcc-=ms;} }
  const internal=X.emu_output()===1;
  const aHp=Math.exp(-2*Math.PI*(internal?450:3)/sr), aLp=1-Math.exp(-2*Math.PI*(internal?4000:7900)/sr);
  let pos=srcPos;
  for(let i=0;i<n;i++){ const i0=Math.floor(pos), f=pos-i0; const v=((src[i0]*(1-f)+src[i0+1]*f)-128)/128;
    const h=aHp*(hp+v-hpPrev); hpPrev=v; hp=h;           /* Koppel-C bzw. Lautsprecher-Hochpass */
    lp+=aLp*(h-lp); out[i]=lp; pos+=step; }
  const used=Math.floor(pos); cur=src[used]; srcPos=pos-used;
}
async function power(){
  if(!X)await load();
  if(!actx){
    actx=new (window.AudioContext||window.webkitAudioContext)();
    gain=actx.createGain(); gain.gain.value=+$('emuVol').value/100;
    node=actx.createScriptProcessor(1024,0,1); node.onaudioprocess=process; node.connect(gain); gain.connect(actx.destination);
  }
  if(running){ await actx.suspend(); running=false; }
  else{
    try{ if(typeof ctx!=='undefined'&&ctx&&ctx.state==='running') await ctx.suspend(); }catch(e){}
    await actx.resume(); running=true;
  }
  $('emuPower').textContent=running?'Flipper ausschalten':'Flipper einschalten';
  $('emuLedPwr').classList.toggle('on',running);
}
$('emuPower').addEventListener('click',power);
$('emuVol').addEventListener('input',e=>{ if(gain)gain.gain.value=+e.target.value/100; });
document.getElementById('audioBtn')?.addEventListener('click',()=>{ if(running)power(); });

/* ---------------- Anzeige */
function frameLoop(){
  if(X&&running){ X.emu_draw(); paint();
    const pages=['DRUMS','SYNTH','SOUND','CHAOS'];
    $('emuStat').textContent=(X.emu_chaos_on()?'Chaos an':'Chaos aus')+' · Seite '+pages[X.emu_page()]+(X.emu_underruns()?' · Aussetzer '+X.emu_underruns():'');
    if(!X.emu_running()){ power(); }
  }
  requestAnimationFrame(frameLoop);
}
load().then(()=>requestAnimationFrame(frameLoop));
window.__emu={get X(){return X;},fb,get running(){return running;}};
})();
