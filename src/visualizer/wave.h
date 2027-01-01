// Read-only tap on the final 48 kHz stereo stream. Publish one peak per band
// per UI interval. No sample buffers, drawing or locks on the audio thread.
typedef struct {
 float low[2],wide[2],energy[3],average[3],previous[3];
 int frames,hold;
} WaveTap;
static _Atomic unsigned waveHit;
static _Atomic unsigned wavePeak[3];
static void waveListen(WaveTap *s,const float *samples,unsigned frames){
 float *energy=s->energy;
 if(!frames)return;
 for(unsigned i=0;i<frames;i++){
  for(int c=0;c<2;c++){
  float x=samples[i*2+c];
  s->low[c]+=.02329f*(x-s->low[c]);
  s->wide[c]+=.32477f*(x-s->wide[c]);
  float l=s->low[c],m=s->wide[c]-l,h=x-s->wide[c];
  energy[0]+=l*l;energy[1]+=m*m;energy[2]+=h*h;
  }
  // Fixed 10 ms analysis windows, independent of WASAPI packet boundaries.
  if(++s->frames<480)continue;
  s->frames=0;
  float strike=0;
  for(int j=0;j<3;j++){
   float rms=sqrtf(energy[j]/960.f);
   energy[j]=0;
   unsigned v=(unsigned)(rms*65536);
   if(v>atomic_load_explicit(wavePeak+j,memory_order_relaxed))
    atomic_store_explicit(wavePeak+j,v,memory_order_relaxed);
   // Require both a sharp leading edge and excess above the local background.
   float floor=j==2?.0018f:.003f;
   float rise=(rms-1.12f*s->previous[j])/(rms+floor);
   float excess=(rms-1.14f*s->average[j]-floor)/(rms+floor);
   if(rise>0&&excess>0)
    strike+=rise*excess*(j==0?3.8f:j==1?2.6f:1.55f);
   s->previous[j]=rms;
   s->average[j]+=(rms-s->average[j])*(rms>s->average[j]?.09f:.034f);
  }
  if(s->hold)s->hold--;
  if(!s->hold&&strike>.19f){
   atomic_store_explicit(&waveHit,(unsigned)(1000*fminf(1,.35f+strike*.84f)),memory_order_relaxed);
   s->hold=10;
  }
 }
}
static double pulse;
static double band[3],flow;
static RECT waveRect(void){
 return details?(RECT){339,0,455,116}:(RECT){244,0,338,94};
}
static void waveTick(HWND h){
 static ULONGLONG last;
 ULONGLONG now=GetTickCount64();
 double dt=last&&now>last?fmin(64.,(double)(now-last)):16.;
 last=now;
 unsigned attack=atomic_exchange_explicit(&waveHit,0,memory_order_relaxed);
 double old=pulse;
 pulse=fmax(running&&switched?attack*.001:0,pulse*exp(-dt/92.));
 if(pulse<.002)pulse=0;
 int changes=old!=pulse;
 for(int i=0;i<3;i++){
  unsigned peak=atomic_exchange_explicit(wavePeak+i,0,memory_order_relaxed);
  double level=running&&switched&&peak>5?peak*(i==2?2.4:1.)/65536.:0;
  double goal=level/(.045+level);
  double before=band[i];
  band[i]+=(goal-band[i])*(1-exp(-dt/(goal>band[i]?10.:93.)));
  if(band[i]<.001)band[i]=0;
  changes|=band[i]!=before||band[i]>0;
 }
 if(!changes||IsIconic(h))return;
 flow=fmod(flow+dt*(.004*band[0]+.003*band[1]+.002*band[2]+.011*pulse),6.283185307179586);
 RECT r=waveRect();InvalidateRect(h,&r,FALSE);
}
static float ink[116][116][3];
static void ringLight(double x,double y,double radius,double strength,double tint){
 int a=max(0,(int)(x-radius)),b=min(115,(int)(x+radius));
 int c=max(0,(int)(y-radius)),d=min(115,(int)(y+radius));
 float r=1-.48*tint,g=.27+.27*fabs(tint*2-1),blue=.18+.85*tint;
 for(int j=c;j<=d;j++)for(int i=a;i<=b;i++){
  double u=(i-x)/radius,v=(j-y)/radius,k=fmax(0,1-u*u-v*v);
  float l=strength*k*k;
  ink[j][i][0]+=l*r;ink[j][i][1]+=l*g;ink[j][i][2]+=l*blue;
 }
}

static void paintWave(HDC dc){
 RECT r=waveRect();int n=r.bottom;
 double scale=n/94.,center=n*.5,p=pulse,f=flow;
 memset(ink,0,sizeof ink);
 // Aurora ring: thirteen illuminated contours with a common beat envelope.
 for(int j=0;j<13;j++){
  double a=j/12.;
  for(int i=0;i<320;i++){
   double t=6.28318530718*i/320;
   double radius=20+8*p+6*a+(2+3*band[0]+3*p)*sin(3*t+f*2+a*3.6)
                +(1.35+1.3*band[2])*cos(5*t-3*f+2*a);
   double x=center+scale*radius*cos(t),y=center+scale*radius*sin(t);
   double tint=.5+.47*cos(t-f);
   ringLight(x,y,1.15*scale,.17+.28*(j==0||j==12),tint);
   if(!(i%4))ringLight(x,y,8*scale,.008+.005*p,tint);
  }
 }
 for(int j=-2;j<=2;j++){
  double level=band[abs(j)];
  int h=(int)round(scale*(1.6+5*level+(.5+.5*cos(j*2+f*4))*(1+4*p)));
  for(int k=-h;k<=h;k++)ringLight(center+scale*4*j,center+k,1.45*scale,.9,.5+j*.23);
 }
 static DWORD pixels[116*116];
 for(int y=0;y<n;y++)for(int x=0;x<n;x++){
  const float *v=ink[y][x];
  unsigned red=min(255,14+v[0]*242),green=min(255,15+v[1]*240),blue=min(255,21+v[2]*234);
  pixels[y*n+x]=(red<<16)|(green<<8)|blue;
 }
 BITMAPINFO info={.bmiHeader={sizeof(BITMAPINFOHEADER),n,-n,1,32,BI_RGB}};
 SetDIBitsToDevice(dc,r.left,0,n,n,0,0,0,n,pixels,&info,DIB_RGB_COLORS);
}
