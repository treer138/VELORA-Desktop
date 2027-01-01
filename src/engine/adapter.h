// 48 kHz host. Blood owns setup, control validation and transition state.
#include "core.h"
#include "peak.h"
#ifdef VELORA_ADAPTIVE
#include "simd.h"
static int vectorMode;
static void setVectorMode(int enabled){
 vectorMode=enabled;blockPeak=enabled?vectorPeak:plainPeak;
}
#endif
static void process(Engine *e,float *out,unsigned n){
 double *s=e->v4, *o=s+1408;
 if(atomic_load(&e->mailbox)&4)e->reader=atomic_exchange(&e->mailbox,e->reader)&3;
 int preset=e->preset,mode=e->mode;
 if(preset<0||preset>CUSTOM)preset=BALANCED;
 if(mode<1||mode>4)mode=1;
 memset(o,0,58*sizeof(double));
 o[0]=e->compareDry?0:e->strength;o[1]=e->cues;o[2]=e->automatic;
 for(int i=0;i<5;i++)o[3+i]=e->knob[i];
 if(preset==CUSTOM && o[0]>0){
  const UserEQ *eq=e->slots+e->reader;
  o[8]=eq->preamp;o[9]=eq->size;
  for(int i=0;i<eq->size&&i<12;i++){
   const Band *b=eq->bands+i;
   double *v=o+10+4*i;
   v[0]=b->type;v[1]=b->hz;v[2]=b->db;v[3]=b->q;
  }
 }
 s[1466]=1;
 double peak=0;e->vectorFrames=0;
 for(unsigned i=0;i<n;i+=512){
  unsigned len=(n-i>512?512:n-i)*2;
  float *a=out+2*i;
#ifdef VELORA_ADAPTIVE
  double *bank=s+(s[1467]==704.?704:0);
  if(vectorMode&&s[1468]==0.&&o[0]>0&&bank[143]==mode&&bank[144]==preset&&
     !memcmp(o,bank+640,58*sizeof(double))){
   renderVector(a,bank,len/2,mode,preset);
   e->vectorFrames+=len/2;
  }else
#endif
  if(v4_process(a,len,s,1472,mode,preset)!=1){
   memset(a,0,len*sizeof(float));memset(s,0,1472*sizeof(double));e->glitch++;
  }
  peak=fmax(peak,blockPeak(a,len));
 }
 e->peak=(int)(peak*1000);
 e->matchTenths=(int)round(200*log10(fmax(.001,s[(int)s[1467]+140])));
}
