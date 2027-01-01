#include "../src/windows/cpu.h"
#include "../src/engine/peak.h"
#include <assert.h>
#include <stdio.h>
int main(void){
 for(int v=0;v<64;v++){
  int r=chooseTarget(v&1,v&2,v&4,v&8,v&16,v&32);
  if(!(v&1))assert(r==((v&2)?V_BASE:V_UNSUPPORTED));
  else if((v&61)==29)assert(r==V_AVX2);
  else assert(r==V_BASE);
 }
 puts("CPU selection: 64 combinations OK");
#ifdef VELORA_ADAPTIVE
#ifdef _WIN32
 if(detectTarget(0)!=V_AVX2)return 0;
#elif defined(__x86_64__)
 if(!__builtin_cpu_supports("avx2"))return 0;
#endif
 float data[1026];
 for(int k=0;k<4;k++){
  for(int i=0;i<1026;i++)data[i]=k==0?0:(float)sin(i*.173);
  if(k>=2){data[9]=NAN;data[14]=-0.f;data[17]=1.45f;}
  if(k==3)data[32]=-INFINITY;
  for(int n=0;n<=1024;n++)assert(vectorPeak(data+1,n)==plainPeak(data+1,n));
 }
 puts("Peak equivalence: 4100 sizes and signals OK");
#endif
}
