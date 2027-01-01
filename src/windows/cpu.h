#ifndef VELORA_CPU_H
#define VELORA_CPU_H
/* Never assume that a particular vendor, model or build machine has the same
   usable ISA as the PC on which the app starts. */
enum VTarget { V_UNSUPPORTED, V_BASE, V_AVX2 };
static enum VTarget chooseTarget(int nativeX64,int emulatedX64,int osAVX,int osAVX2,int cpuAVX2,int forceBase){
 if(!nativeX64)return emulatedX64?V_BASE:V_UNSUPPORTED;
 return !forceBase&&osAVX&&osAVX2&&cpuAVX2?V_AVX2:V_BASE;
}
#ifdef _WIN32
#include <windows.h>
#include <cpuid.h>
static int hasAVX2(void){
 unsigned a,b,c,d,lo,hi;
 if(!__get_cpuid(1,&a,&b,&c,&d)||(c&0x1c000000u)!=0x1c000000u)return 0;
 /* CPU supports XSAVE, OSXSAVE and AVX. Require XMM and YMM context saves. */
 __asm__ volatile("xgetbv":"=a"(lo),"=d"(hi):"c"(0));
 return (lo&6)==6&&__get_cpuid_count(7,0,&a,&b,&c,&d)&&(b&(1u<<5));
}
static enum VTarget detectTarget(int forceBase){
 typedef BOOL (WINAPI *Wow2)(HANDLE,USHORT*,USHORT*);
 typedef HRESULT (WINAPI *Guest)(USHORT,BOOL*);
 HMODULE kernel=GetModuleHandleW(L"kernel32.dll");
 Wow2 wow=(Wow2)(void*)GetProcAddress(kernel,"IsWow64Process2");
 USHORT process=0,machine=0;
 if(!wow||!wow(GetCurrentProcess(),&process,&machine)){
  SYSTEM_INFO si;GetNativeSystemInfo(&si);
  return si.wProcessorArchitecture==PROCESSOR_ARCHITECTURE_AMD64?V_BASE:V_UNSUPPORTED;
 }
 int native=machine==IMAGE_FILE_MACHINE_AMD64;
 BOOL emulate=FALSE;
 if(machine==IMAGE_FILE_MACHINE_ARM64){
  Guest guest=(Guest)(void*)GetProcAddress(kernel,"IsWow64GuestMachineSupported");
  if(!guest||FAILED(guest(IMAGE_FILE_MACHINE_AMD64,&emulate)))emulate=FALSE;
 }
 int avx=native&&!forceBase&&IsProcessorFeaturePresent(PF_AVX_INSTRUCTIONS_AVAILABLE);
 int avx2=avx&&IsProcessorFeaturePresent(PF_AVX2_INSTRUCTIONS_AVAILABLE);
 return chooseTarget(native,emulate,avx,avx2,avx2&&hasAVX2(),forceBase);
}
#endif
#endif
