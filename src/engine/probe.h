#ifndef VELORA_PROBE_H
#define VELORA_PROBE_H
// Same silent signal and block processing as the installer check. No OS audio I/O.
static int probeEngine(Engine *e){
 float data[1024];
 for(int i=0;i<1024;i++)data[i]=(float)(i%31-15)/64;
 if(blockPeak(data,1024)!=plainPeak(data,1024))return 31;
 init(e);process(e,data,512);
 if(e->glitch||e->peak<=0)return 32;
 for(int i=0;i<1024;i++)if(!isfinite(data[i]))return 33;
 return 0;
}
#endif
