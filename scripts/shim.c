#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int n,char**v){
 const char *a[4096]={"zig",strstr(v[0],"wasm-ld")?"wasm-ld":"cc"};
 if(n>=4090)return 1; int j=2;for(int i=1;i<n;i++){if(!strncmp(v[i],"/IMPLIB:",8)){char *arg=malloc(strlen(v[i])+30);sprintf(arg,"-Wl,--out-implib,%s",v[i]+8);v[i]=arg;}if(!strcmp(v[i],"-lsynchronization")){a[j++]="../sync.lib";a[j++]="../jump.lib";continue;}if(!strncmp(v[i],"-Wl,/",5)||!strcmp(v[i],"-Xlinker")||!strncmp(v[i],"-fms",4)||!strncmp(v[i],"-llegacy",8)||!strncmp(v[i],"-lmsv",5)||!strncmp(v[i],"-lucrt",6)||!strncmp(v[i],"-lvcr",5)||!strcmp(v[i],"--")) continue;if(strstr(v[i],"wasm32-unknown-unknown"))v[i]=v[i][0]==45?"--target=wasm32-freestanding":"wasm32-freestanding";if(strstr(v[i],"x86_64-pc-windows-msvc"))v[i]=v[i][0]==45?"--target=x86_64-windows-gnu":"x86_64-windows-gnu";char *p=malloc(strlen(v[i])+3);sprintf(p,"\"%s\"",v[i]);a[j++]=p;}
 return _spawnvp(_P_WAIT,"zig",a);
}
