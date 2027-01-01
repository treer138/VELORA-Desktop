#include "../src/engine/engine.h"
#include "../src/engine/probe.h"
#include <time.h>
#define CHECK(c) do{if(!(c)){fprintf(stderr,"FAIL %d %s\n",__LINE__,#c);return 1;}}while(0)
static Engine e;
static int parse(const char *text,Settings *s){
 FILE *f=fopen("eq-test.tmp","w+b");
 if(!f)return 0;
 fputs(text,f);rewind(f);int ok=importSettings(f,s);fclose(f);return ok;
}
int main(void){
 CHECK(probeEngine(&e)==0);
 init(&e);
 CHECK(recognize("USB speakers",0)==SPEAKER);
 CHECK(recognize("헤드셋 이어폰",0)==HEADPHONE);
 CHECK(recognize("MacBook Pro Speakers",0)==LAPTOP);
 CHECK(recognize("earbuds",0)==EARBUD);
 Settings s={0};
 CHECK(parse("# VELORA-1 6 150 1 0 0 -3 5 13 1",&s));
 CHECK(s.preset==BALANCED&&s.strength==150&&s.tone[0]==1&&s.cues==13);
 CHECK(!parse("# VELORA-1 7 100 0 0 0 0 0 15 1",&s));
 CHECK(parse("# VELORA-1 7 100 0 0 0 0 0 15 1\nFilter 1: ON PK Fc 220 Hz Gain 2 dB Q 1",&s));
 CHECK(s.preset==CUSTOM&&s.eq.size==1);
 CHECK(parse("Preamp: -3 dB\nFilter 1: ON PK Fc 100 Hz Gain 3 dB Q 1\nFilter 2: ON LSC Fc 80 Hz Gain -1 dB Q 0.71\nFilter 3: ON HSC Fc 5300 Hz Gain 1 dB Q 0.8",&s));
 CHECK(s.eq.size==3&&s.preset==CUSTOM);
 CHECK(!parse("Filter 1: ON PK Fc nan Hz Gain 3 dB Q 1",&s));
 CHECK(!parse("Filter 1: ON PK Fc 200 Hz Gain 3 dB Q 0",&s));
 CHECK(!parse("Include: anything.txt",&s));
 CHECK(!parse("Preamp: +30 dB",&s));
 CHECK(!parse("# VELORA-1 8 0 0 0 0 0 0 0 0",&s));
 CHECK(s.eq.size==3);
 publishEQ(&e,s.eq);
 float a[960],b[960];double energy[PRESET_COUNT]={0};
 for(int p=0;p<PRESET_COUNT;p++){
  e.preset=p;e.strength=150;e.knob[1]=1;e.cues=13;
  Settings saved=snapshot(&e),back={0};
  FILE *f=fopen("eq-test.tmp","w+b");CHECK(f);
  CHECK(exportSettings(f,&saved));rewind(f);CHECK(importSettings(f,&back));fclose(f);
  CHECK(back.preset==p&&back.strength==150&&back.tone[1]==1&&back.cues==13);
  CHECK(back.eq.size==(p==CUSTOM?3:0));
  if(p==CUSTOM)CHECK(back.eq.bands[1].type==LOW_SHELF&&back.eq.preamp==-3);
  flushAudio(&e);
  for(int j=0;j<160;j++){
   for(int i=0;i<960;i++)a[i]=.06*sin(.005*i)+.04*sin(.16*i);
   process(&e,a,480);
   for(int i=0;i<960;i++){CHECK(isfinite(a[i])&&fabs(a[i])<=.96001);if(j>100)energy[p]+=a[i]*a[i];}
  }
  CHECK(energy[p]>1);
  for(int k=0;k<p;k++)CHECK(fabs(energy[k]-energy[p])>1e-5);
 }
 remove("eq-test.tmp");
 for(int n=0;n<2;n++){
  e.compareDry=n;e.strength=n?200:0;
  for(int j=0;j<20;j++){
   for(int i=0;i<960;i++)a[i]=b[i]=.08*cos(.02*i);
   process(&e,a,480);
  }
  for(int i=288;i<960;i++)CHECK(a[i]==b[i-288]);
 }
 init(&e);e.preset=BALANCED;e.strength=200;
 Ear ref,wet;earReset(&ref);earReset(&wet);
 for(int j=0;j<380;j++){
  for(int i=0;i<480;i++){
   double t=6.283185307179586*i/480;
   a[2*i]=a[2*i+1]=.06*(sin(t)+sin(5*t)+sin(21*t));
   if(j>=300)listenFrame(&ref,a[2*i],a[2*i+1]);
  }
  process(&e,a,480);
  for(int i=0;i<480;i++){
   CHECK(a[2*i]==a[2*i+1]);
   if(j>=300)listenFrame(&wet,a[2*i],a[2*i+1]);
  }
 }
 double delta=10*log10(wet.block/ref.block);
 CHECK(fabs(delta)<.05);
 for(int j=0;j<900;j++){
  e.preset=j%PRESET_COUNT;e.mode=1+j%4;
  s.eq.bands[0].hz=20+(j*293)%19980;publishEQ(&e,s.eq);
  for(int i=0;i<960;i++)a[i]=i%9?8*sin(j+.11*i):NAN;
  push(&e,a,480);pull(&e,b,480);
  for(int i=0;i<960;i++)CHECK(isfinite(b[i])&&fabs(b[i])<=.96001);
 }
 CHECK(e.glitch==0);
 for(int j=0;j<8;j++)pull(&e,b,480);
 CHECK(e.glitch==1&&!e.peak);
 init(&e);e.preset=BALANCED;
 clock_t start=clock();
 for(int j=0;j<1000;j++){
  for(int i=0;i<960;i++)a[i]=.07*sin(.022*i);
  process(&e,a,480);
 }
 printf("PASS 7 presets, EQ import/export, 144-frame dry alignment, mono, limits, ring recovery\n");
 printf("BALANCED K-weighted difference %+.4f dB. 10 seconds synthetic render in %.3f seconds (clock).\n",delta,(clock()-start)/(double)CLOCKS_PER_SEC);
 return 0;
}
