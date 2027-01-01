#ifndef VE_VERIFY
#define VE_VERIFY
// A stream comparison includes the state used on the following callback.
static void benchProfile(Engine *e,int device,int preset,int bands){
 init(e);e->mode=device;e->preset=preset;
 if(preset==CUSTOM){
  UserEQ eq={.size=bands,.preamp=-2};
  for(int j=0;j<bands;j++)eq.bands[j]=(Band){j%3,42.*pow(1.7,j),j%2?-2.:2.,.8+.05*j};
  publishEQ(e,eq);
 }
}
static int compareEngines(int extensive,FILE *log){
 static Engine reference,trial;
 static const int sizes[]={480,128,1,511,256,512,17,64,960,479};
 unsigned seed=5555;
 unsigned long long compared=0,fast=0;
 for(int d=1;d<=4;d++)for(int p=0;p<7;p++){
  int count=extensive?1+(d*7+p)%12:12;
  benchProfile(&reference,d,p,12);benchProfile(&trial,d,p,12);
  for(int j=0;j<(extensive?204:6);j++){
   int n=j<6?480:sizes[j%10];
   if((extensive&&j==3)||j==40||j==70||j==105||j==135||j==170){
    reference.knob[0]=trial.knob[0]=j%7-3;
    reference.knob[1]=trial.knob[1]=1;
    reference.knob[2]=trial.knob[2]=-2;
    reference.knob[3]=trial.knob[3]=j%5-4;
    reference.knob[4]=trial.knob[4]=j%101-50;
    reference.strength=trial.strength=j==70?0:j==40?200:125;
    reference.cues=trial.cues=j%16;
    reference.automatic=trial.automatic=j%2;
    if(j==170){
     reference.preset=trial.preset=CUSTOM;
     UserEQ eq={.size=count,.preamp=-1.5};
     for(int i=0;i<count;i++)eq.bands[i]=(Band){i%3,100.+800.*i,i%2?-4.:5.,1.3};
     publishEQ(&reference,eq);publishEQ(&trial,eq);
    }
    if(j==135){reference.mode=trial.mode=1+d%4;reference.preset=trial.preset=(p+1)%7;}
   }
   float x[1920],y[1920];
   for(int i=0;i<2*n;i++){
    seed=seed*1664525u+1013904223u;
    x[i]=((int)(seed>>8)-8388608)*(j%7==1?8.f:.18f)/8388608.f;
    if(j%11==9)x[i]=0;
    if(j%13==10&&i%2)x[i]=x[i-1];
   }
   if(j==12){x[0]=NAN;x[1]=INFINITY;}
   memcpy(y,x,n*2*sizeof(float));
   setVectorMode(0);process(&reference,x,n);
   setVectorMode(1);process(&trial,y,n);
   if(memcmp(x,y,2*n*sizeof(float))||memcmp(reference.v4,trial.v4,sizeof trial.v4)||
      trial.peak!=reference.peak||trial.glitch||reference.glitch||trial.matchTenths!=reference.matchTenths){
    if(log){
     fprintf(log,"Mismatch device=%d preset=%d block=%d\n",d,p,j);
     for(int i=0;i<2*n;i++)if(x[i]!=y[i]){fprintf(log,"out[%d]=%.14g %.14g\n",i,x[i],y[i]);break;}
     for(int i=0;i<1472;i++)if(reference.v4[i]!=trial.v4[i]){
      fprintf(log,"s[%d]=%.17g %.17g\n",i,reference.v4[i],trial.v4[i]);break;
     }
    }
    setVectorMode(0);return 0;
   }
   compared+=(unsigned)n*2;
   fast+=2u*trial.vectorFrames;
  }
 }
 if(log)fprintf(log,"PASS output=%llu vector=%llu, all states identical\n",compared,fast);
 setVectorMode(0);
 return fast>compared/2;
}
#endif
