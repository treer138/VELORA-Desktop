#include <process.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char *quoted(char *s){
 char *r=malloc(strlen(s)+3);sprintf(r,"\"%s\"",s);return r;
}
int main(int n,char**v){
 char *out=NULL,*src=NULL;int wasm=0;
 for(int i=1;i<n;i++){
  if(!strcmp(v[i],"-o"))out=v[++i];
  else if(strstr(v[i],"wasm32"))wasm=1;
  else if(strlen(v[i])>3&&!strcmp(v[i]+strlen(v[i])-3,".ll"))src=v[i];
 }
 if(n>=4090)return 1; if(!src||!out){const char *a[4096]={"clang"};for(int i=1;i<n;i++)a[i]=quoted(v[i]);return _spawnvp(_P_WAIT,"clang",a);}
 const char *args[48]={"zig","clang","-cc1","-triple",wasm?"wasm32-unknown-unknown":"x86_64-unknown-windows-gnu","-O3","-ffp-contract=off","-emit-llvm-bc","-o",quoted(out),quoted(src)};
 return _spawnvp(_P_WAIT,"zig",args);
}
