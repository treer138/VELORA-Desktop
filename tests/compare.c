// Standalone offline comparison: same executable, DLL, samples, settings and block size.
#ifdef _WIN32
#include "../src/windows/cpu.h"
#else
#include <time.h>
#endif
#include "../src/engine/engine.h"
#include "../src/engine/verify.h"
static double cpuSeconds(void){
#ifdef _WIN32
 FILETIME start,end,k,u;
 if(!GetThreadTimes(GetCurrentThread(),&start,&end,&k,&u))abort();
 return ((double)k.dwHighDateTime*4294967296.+k.dwLowDateTime+
         (double)u.dwHighDateTime*4294967296.+u.dwLowDateTime)*1e-7;
#else
 struct timespec t;
 if(clock_gettime(CLOCK_THREAD_CPUTIME_ID,&t))abort();
 return t.tv_sec+t.tv_nsec*1e-9;
#endif
}
static float signalData[200][960];
static Engine bench;
static volatile double sink;
static void source(void){
 unsigned seed=733;
 for(int i=0;i<96000;i++){
  double w=i*6.283185307179586/48000.;
  for(int ch=0;ch<2;ch++){
   seed=seed*1664525u+1013904223u;
   signalData[i/480][2*(i%480)+ch]=(.16*sin(83*w+.34*ch)+.06*cos(725*w)+
    .035*sin(5103*w+.91*ch)+.035*((double)seed/4294967296.-.5))*(.57+.42*sin(2*w));
  }
 }
}
// Exercise the same ring buffer and clock correction as the native host.
static int checkStream(int dev,int preset){
 static Engine a,b;
 float x[960],y[960];
 benchProfile(&a,dev,preset,12);benchProfile(&b,dev,preset,12);
 for(int i=0;i<1000;i++){
  push(&a,signalData[i%200],480);push(&b,signalData[i%200],480);
  setVectorMode(0);pull(&a,x,480);
  setVectorMode(1);pull(&b,y,480);
  if(memcmp(x,y,sizeof x)||memcmp(a.v4,b.v4,sizeof a.v4)||a.glitch||b.glitch||
     a.peak!=b.peak||a.matchTenths!=b.matchTenths||(i>3&&b.vectorFrames!=480))return 0;
 }
 return 1;
}
static double run(int dev,int preset,int mode,int blocks,int buffered){
 float block[960];
 setVectorMode(mode!=0);
 if(mode==2)vectorMode=0; // previous peak-only accelerated host
 benchProfile(&bench,dev,preset,12);
 double begin=0,check=0;
 for(int i=-200;i<blocks;i++){
  if(!i)begin=cpuSeconds();
  const float *in=signalData[(i+200)%200];
  if(buffered){push(&bench,in,480);pull(&bench,block,480);}
  else{memcpy(block,in,sizeof block);process(&bench,block,480);}
  check+=block[123]+bench.peak;
 }
 double elapsed=cpuSeconds()-begin;
 sink=check;
 if(!isfinite(check)||bench.glitch||(mode==1&&!bench.vectorFrames)||elapsed<=0)abort();
 return elapsed*100000./blocks;
}
static int cmp(const void *a,const void *b){
 double x=*(const double*)a,y=*(const double*)b;
 return (x>y)-(x<y);
}
#define REPS 9
static int compare(FILE *log){
#ifdef _WIN32
 if(detectTarget(0)!=V_AVX2){fprintf(log,"AVX2 unavailable. Use the x64 base edition.\n");return 2;}
#endif
 if(!compareEngines(1,log)){fprintf(log,"STOP: use x64 base.\n");return 1;}
 source();
 const int devices[]={1,2,3,4,4,4,1,4},presets[]={0,0,0,0,3,6,0,6};
 for(int i=0;i<6;i++)if(!checkStream(devices[i],presets[i])){
  fprintf(log,"Buffered stream mismatch on profile %d. Use x64 base.\n",i);return 1;
 }
 fprintf(log,"PASS 6 buffered streams, 10 seconds each, identical output and filter states.\n");
 const char *names[]={"Speaker","Laptop","Earbuds","Headphones","Cinema (headphones)","12-band EQ (headphones)","Speaker + buffer","12-band EQ (headphones) + buffer"};
 enum {profiles=sizeof devices/sizeof devices[0]};
 double times[profiles][3][REPS];
 int blocks=3000;
#ifdef _WIN32
 blocks=10000;
#endif
 fprintf(log,"48 kHz stereo, 480 frames/block. CPU ms per audio second. 9 runs, %d audio seconds/run.\n",blocks/100);
 for(int r=0;r<REPS;r++){
  for(int i=0;i<profiles;i++){
   int k=(i+r)%profiles;
   for(int j=0;j<3;j++){
    int mode=(j+r+k)%3;
    times[k][mode][r]=run(devices[k],presets[k],mode,blocks,k>=6);
   }
  }
  printf("Round %d/%d\n",r+1,REPS);fflush(stdout);
 }
 fprintf(log,"Profile | base | peak-only | full SIMD | reduction vs base\n");
 for(int i=0;i<profiles;i++){
  double v[3];
  for(int m=0;m<3;m++){
   double a[REPS];memcpy(a,times[i][m],sizeof a);
   qsort(a,REPS,sizeof(double),cmp);
   v[m]=a[REPS/2];
  }
  fprintf(log,"%s | %.5f | %.5f | %.5f | %+.2f%%\n",names[i],v[0],v[2],v[1],100*(1.-v[1]/v[0]));
 }
 fprintf(log,"\nProfile,run,base,peak-only,full SIMD\n");
 for(int k=0;k<profiles;k++)for(int r=0;r<REPS;r++)
  fprintf(log,"%s,%d,%.6f,%.6f,%.6f\n",names[k],r+1,times[k][0][r],times[k][2][r],times[k][1][r]);
 return 0;
}
int main(int argc,char **argv){
#ifdef _WIN32
 if(argc>1&&!strcmp(argv[1],"--batch"))return compare(stdout);
 WCHAR path[MAX_PATH];
 DWORD length=GetModuleFileNameW(NULL,path,MAX_PATH);
 WCHAR *name=length&&length<MAX_PATH?wcsrchr(path,L'\\'):NULL;
 FILE *log=NULL;
 if(name&&name-path<MAX_PATH-30){
  wcscpy(name+1,L"Velora-CPU-results.txt");
  log=_wfopen(path,L"w");
 }
 if(!log){MessageBoxW(NULL,L"압축을 풀고 쓰기 가능한 짧은 경로에서 실행하세요.",L"VELORA CPU",MB_OK);return 3;}
 fprintf(log,"Windows x64, AVX2 vs baseline. CPU time on the DSP thread.\n");
 int result=compare(log);
 fclose(log);
 MessageBoxW(NULL,result?L"가속 검사를 통과하지 못했습니다. 기본판을 사용하세요. Velora-CPU-results.txt에서 결과를 확인하세요.":L"비교가 끝났습니다. 같은 폴더의 Velora-CPU-results.txt에서 결과를 확인하세요.",L"VELORA CPU",MB_OK);
 return result;
#else
#ifdef __aarch64__
 puts("macOS ARM64, NEON vs baseline. CPU time on the DSP thread.");
#endif
 return compare(stdout);
#endif
}
