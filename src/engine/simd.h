#ifndef VE_SIMD_H
#define VE_SIMD_H
extern double ve_tanh(double);
extern double ve_pow(double,double);
// Fast steady-state implementation of core/render.blood. Always use Blood for
// validating and applying controls, tuning, transitions and disabled processing.
// Stereo lanes and independent filters are parallel; never reassociate a filter.
#if defined(__FAST_MATH__)
#error "VELORA requires ordered arithmetic"
#endif
#pragma clang fp contract(off)
#if defined(__x86_64__)
#define VE_ISA __attribute__((target("avx2")))
#else
#define VE_ISA
#endif
#define VE_INLINE static inline VE_ISA __attribute__((always_inline))
typedef double Pair __attribute__((ext_vector_type(2)));
typedef double Quad __attribute__((ext_vector_type(4)));
typedef struct {Quad a,b,c,d,e,x,y;} Bank4;
VE_INLINE Bank4 paired(double *s,int first,int second){
 double *a=s+9*first,*b=s+9*second;
 Bank4 k;
 k.a=(Quad){a[0],a[0],b[0],b[0]};k.b=(Quad){a[1],a[1],b[1],b[1]};
 k.c=(Quad){a[2],a[2],b[2],b[2]};k.d=(Quad){a[3],a[3],b[3],b[3]};
 k.e=(Quad){a[4],a[4],b[4],b[4]};
 k.x=(Quad){a[5],a[7],b[5],b[7]};k.y=(Quad){a[6],a[8],b[6],b[8]};
 return k;
}
VE_INLINE void storePair(double *s,int first,int second,const Bank4 *k){
 double *a=s+9*first,*b=s+9*second;
 a[5]=k->x[0];a[6]=k->y[0];a[7]=k->x[1];a[8]=k->y[1];
 b[5]=k->x[2];b[6]=k->y[2];b[7]=k->x[3];b[8]=k->y[3];
}
VE_INLINE Quad apply4(Bank4 *k,Quad in){
 Quad out=k->a*in+k->x;
 k->x=k->b*in-k->d*out+k->y;k->y=k->c*in-k->e*out+1e-24;
 return out;
}
VE_INLINE void eqStage(double *q,Pair *buf,unsigned n){
 Pair x={q[5],q[7]},y={q[6],q[8]};
 for(unsigned j=0;j<n;j++){
  Pair in=buf[j],out=q[0]*in+x;
  x=q[1]*in-q[3]*out+y;
  y=q[2]*in-q[4]*out+1e-24;
  buf[j]=out;
 }
 q[5]=x.x;q[7]=x.y;q[6]=y.x;q[8]=y.y;
}
// Chain the first two stages across adjacent frames. After the priming step,
// lanes 0/1 handle frame i, lanes 2/3 consume stage one's frame i-1.
// The last step advances only the second filter, preserving both histories.
VE_INLINE void cascade(double *q,Pair *buf,unsigned n){
 if(!n)return;
 Bank4 k=paired(q,0,1);
 Pair next=q[0]*buf[0]+k.x.xy;
 k.x.xy=q[1]*buf[0]-q[3]*next+k.y.xy;
 k.y.xy=q[2]*buf[0]-q[4]*next+1e-24;
 for(unsigned j=1;j<n;j++){
  Quad out=apply4(&k,(Quad){buf[j].x,buf[j].y,next.x,next.y});
  buf[j-1]=out.zw;next=out.xy;
 }
 Pair last=q[9]*next+k.x.zw;
 k.x.zw=q[10]*next-q[12]*last+k.y.zw;
 k.y.zw=q[11]*next-q[13]*last+1e-24;
 buf[n-1]=last;
 storePair(q,0,1,&k);
}
VE_INLINE double transientGain(double *s,double in){
 s[0]+=.006*(fabs(in)-s[0]);s[1]+=.00038*(fabs(in)-s[1]);
 return fmax((s[0]-1.25*s[1])/(.002+s[0]),0.);
}
VE_INLINE void matchPower(double *s){
 double a=s[150]/480.,b=s[151]/480.;
 s[150]=s[151]=s[152]=0.;
 if(a>1e-7&&b>1e-9){
  s[155]=0.;
  double k=s[153]>0?.022:1.;
  s[153]+=k*(a-s[153]);s[154]+=k*(b-s[154]);
  s[141]=fmin(fmax(sqrt(s[153]/s[154]),.354813),1.995262);
 }else if(++s[155]>=35.)s[141]=1.;
}
VE_INLINE Pair cleanInput(const float *in){
 return (Pair){fabsf(in[0])<=16?in[0]:0.f,fabsf(in[1])<=16?in[1]:0.f};
}
static VE_ISA __attribute__((noinline)) void renderVector(float *audio,double *s,unsigned n,int device,int preset){
 Pair buf[512];
 for(unsigned j=0;j<n;j++)buf[j]=cleanInput(audio+j*2);
 for(int k=0;k<8;k+=2)cascade(s+9*k,buf,n);
 if(preset==CUSTOM){
  int bands=(int)s[649],k=0;
  for(;k+1<bands;k+=2)cascade(s+9*(56+k),buf,n);
  if(k<bands)eqStage(s+9*(56+k),buf,n);
 }
 const double strength=s[640]/100.,drive=device==2?.32:.15;
 const int mask=(int)s[641],flat=preset==STUDIO;
 const double trim=ve_pow(10.,(s[646]+(preset==CUSTOM?s[648]:0.))/20.);
 Pair bass={s[156],s[157]};
 for(unsigned j=0;j<n;j++){
  Pair lr=buf[j];
  bass+=.018*(lr-bass);
  double v=fmax(fabs(bass.x),fabs(bass.y));
  s[158]+=(v>s[158]?.01:.0003)*(v-s[158]);
  if(!flat){
   double amt=strength*drive/(1.+6.*s[158]);
   Pair nonlinear={ve_tanh(4.*bass.x),ve_tanh(4.*bass.y)};
   lr+=amt*(nonlinear*.25-bass);
   if(device>=3){
    s[159]+=.085*((lr.x-lr.y)*.5-s[159]);
    double correction=.14*strength*s[159];
    lr.x-=correction;lr.y+=correction;
   }
  }
  double spread=(lr.x-lr.y)*.5*s[647]*.01*strength;
  lr.x+=spread;lr.y-=spread;
  buf[j]=lr;
 }
 s[156]=bass.x;s[157]=bass.y;

 // Mid and side at 1650 and 3250 Hz fill all four AVX lanes.
 Bank4 spatial=paired(s,8,9);
 Pair focusAvg={s[168],s[169]};
 double *low=s+90;
 for(unsigned j=0;j<n;j++){
  Pair lr=buf[j];
  double m=(lr.x+lr.y)*.5,d=(lr.x-lr.y)*.5;
  s[160]=fmin(s[160]+1./1440.,strength);
  s[161]+=.0385*(d-s[161]);
  Quad bands=apply4(&spatial,(Quad){m,d,m,d});
  double b=low[0]*m+low[5];
  low[5]=low[1]*m-low[3]*b+low[6];low[6]=low[2]*m-low[4]*b+1e-24;
  double attack=transientGain(s+166,b);
  focusAvg+=.001*(bands.xy*bands.xy-focusAvg);
  double center=0,side=0;
  if(!flat){
   if(mask&1)side+=.23*(d-s[161]);
   if(mask&2){
    center+=.24*bands.z*transientGain(s+162,bands.z);
    side+=.42*bands.w*transientGain(s+164,bands.w);
   }
   if(mask&4){
    double u=b/(.018+s[167]*2.4);
    center+=b*(.26*attack+.16*u*u/(1.+u*u));
   }
   if(mask&8){
    double focus=focusAvg.x/(1e-7+focusAvg.x+3.*focusAvg.y);
    center+=.2*focus*bands.x;
   }
  }
  center*=s[160];side*=s[160];
  buf[j]=lr+(Pair){center+side,center-side};
 }
 storePair(s,8,9,&spatial);s[168]=focusAvg.x;s[169]=focusAvg.y;

 // K-weighted input and output are independent until the power sums.
 Bank4 shelf=paired(s,11,13),hp=paired(s,12,14);
 unsigned pos=(unsigned)s[170],group=(unsigned)s[171];
 double history=s[172],limit=s[142];
 for(unsigned j=0;j<n;j++){
  Pair in=cleanInput(audio+j*2),lr=buf[j];
  Quad w=apply4(&hp,apply4(&shelf,(Quad){in.x,in.y,lr.x,lr.y}));
  w*=w;
  s[150]+=w.x+w.y;s[151]+=w.z+w.w;
  if(++s[152]==480.)matchPower(s);
  if(s[642]==0)s[141]=1.;
  s[140]+=(s[141]<s[140]?.00026:.000069)*(s[141]-s[140]);
  lr*=s[140]*trim;
  if(pos%16==0){
   group=(group+1)%10;s[180+group]=0.;history=.001;
   for(int k=180;k<190;k++)if(s[k]>history)history=s[k];
  }
  double *delay=s+200+2*pos;
  Pair delayed={delay[0],delay[1]};
  delay[0]=lr.x;delay[1]=lr.y;pos=(pos+1)%144;
  double fresh=fmax(fabs(lr.x),fabs(lr.y));
  if(fresh>s[180+group])s[180+group]=fresh;
  double current=fmax(fabs(delayed.x),fabs(delayed.y));
  double peak=fmax(fmax(history,s[180+group]),current);
  double goal=peak>.96?.96/peak:1.;
  if(goal!=limit)limit+=(goal<limit?.06:.00025)*(goal-limit);
  if(current>.96)limit=fmin(limit,.96/current);
  delayed*=limit;
  audio[2*j]=(float)delayed.x;audio[2*j+1]=(float)delayed.y;
 }
 storePair(s,11,13,&shelf);storePair(s,12,14,&hp);
 s[170]=pos;s[171]=group;s[172]=history;s[142]=limit;
}
#undef VE_INLINE
#undef VE_ISA
#endif
