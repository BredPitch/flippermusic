#include <math.h>
#include "../../flipper_music_app_v2_1/audio_engine.c"
#include "midi_stub.h"
static void wav(const char*fn,uint8_t*d,int n){FILE*f=fopen(fn,"wb");int sr=MS_SAMPLE_RATE;int bytes=n*2;
 fwrite("RIFF",1,4,f);int v=36+bytes;fwrite(&v,4,1,f);fwrite("WAVEfmt ",1,8,f);v=16;fwrite(&v,4,1,f);short s=1;fwrite(&s,2,1,f);fwrite(&s,2,1,f);
 fwrite(&sr,4,1,f);v=sr*2;fwrite(&v,4,1,f);s=2;fwrite(&s,2,1,f);s=16;fwrite(&s,2,1,f);fwrite("data",1,4,f);fwrite(&bytes,4,1,f);
 for(int i=0;i<n;i++){short x=(short)((d[i]-128)*256);fwrite(&x,2,1,f);}fclose(f);}
static uint32_t lcg=1; static uint32_t rr(void){lcg=lcg*1664525u+1013904223u;return lcg>>8;}
int main(){MsParams p={.filter=70,.resonance=40,.attack=10,.release=40,.decay=40,.sustain=90,.volume=100,.wave=MsWaveSaw,.bpm=120,
  .chaos_on=true,.chaos_ir=true,.chaos_rf=true,.chaos_random=true,.chaos_depth=64,.ir_ready=true};
 MsPattern pats[2];memset(pats,0,sizeof pats);MsPattern*pp=&pats[0];
 #define pat (*pp)
for(int i=0;i<16;i++){pat.notes[i]=MS_NO_NOTE;pat.chaos_notes[i]=MS_NO_NOTE;}
 for(int i=0;i<16;i+=4)pat.steps[0][i]=1;pat.steps[1][4]=pat.steps[1][12]=1;for(int i=0;i<16;i+=2)pat.steps[2][i]=1;
 memcpy(&pats[1],&pats[0],sizeof(MsPattern));MsEngine*e=ms_engine_alloc(&p,pats);const int SEC=MS_SAMPLE_RATE;int N=SEC*16;uint8_t*out=malloc(N);
 /* Puffer vorfuellen wie ms_engine_start */
 e->rb_r=0;for(int i=0;i<128;i++)e->rb[i]=128;e->rb_w=128;
 ms_engine_send(e,MsEvPlay,0,0);
 int claps=0; uint32_t clap_ir_prev=0; int maxfc_open=0;
 for(int i=0;i<N;i++){
   double t=(double)i/SEC;
   /* Render-Thread: Puffer auffuellen */
   while(MS_RB_SIZE-(e->rb_w-e->rb_r)>=MS_BLOCK){uint8_t b[MS_BLOCK];handle_events(e);render_block(e,b,MS_BLOCK);for(int k=0;k<MS_BLOCK;k++)e->rb[(e->rb_w+k)&RB_MASK]=b[k];e->rb_w+=MS_BLOCK;}
   /* IR: 4..7 s Fernbedienung gehalten (NEC: 9 ms Burst + Wiederholcode alle 108 ms) */
   mock_ir_pin=true;
   if(t>=4&&t<7){double ph=fmod(t-4,0.108); if(ph<0.009) mock_ir_pin=(fmod(ph,0.00112)<0.00056)?false:true; }
   /* Funk: Grundrauschen ~2000 Flanken/s; 9..12 s ein Sender (Pulse 400 us) */
   double rate = (t>=9&&t<12)? 0: 2000.0;
   if(t>=9&&t<12){ bool lv=fmod(t,0.0008)<0.0004; if(lv!=p.rf_level){p.rf_level=lv;p.rf_edges++;} }
   else if((rr()%100000)<rate*100000.0/SEC){p.rf_level=!p.rf_level;p.rf_edges++;}
   if(t>=9&&t<10&&p.meter_rf>maxfc_open)maxfc_open=p.meter_rf;
   audio_isr(e); out[i]=(uint8_t)isr_out;
 }
 int flips=0,cn=0;for(int t=0;t<4;t++)for(int s=0;s<16;s++)flips+=pat.flip[t][s];for(int s=0;s<16;s++)cn+=pat.chaos_notes[s]!=MS_NO_NOTE;
 printf("underruns %u  ir_edges %u  rf_edges %u  flips %d  chaos_notes %d  meter_rf_max(9-12s) %d\n",e->underruns,e->ir_edges,p.rf_edges,flips,cn,maxfc_open);
 /* Original-Pattern unveraendert? */
 int base=0;for(int s=0;s<16;s+=4)base+=pat.steps[0][s];printf("kick base steps %d (4 erwartet)\n",base);
 wav("chaos_demo.wav",out,N);return 0;}
