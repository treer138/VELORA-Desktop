#ifndef VELORA_PEAK_H
#define VELORA_PEAK_H
#include <math.h>
static double plainPeak(const float *x,unsigned n){
 double peak=0;
 for(unsigned i=0;i<n;i++)peak=fmax(peak,fabs(x[i]));
 return peak;
}
#ifdef VELORA_ADAPTIVE
#if defined(__x86_64__)
#include <immintrin.h>
/* Isolate AVX2 in dispatched functions. Read the samples, never write back.
   Positive IEEE-754 float bits sort like unsigned integers. Ignore NaNs as
   in fmax(peak,NaN), and finish any partial vector in scalar code. */
__attribute__((target("avx2"),noinline))
static double vectorPeak(const float *x,unsigned n){
 __m256i m=_mm256_setzero_si256();
 const __m256i mask=_mm256_set1_epi32(0x7fffffff),inf=_mm256_set1_epi32(0x7f800000);
 while(n>=8){
  __m256i v=_mm256_and_si256(_mm256_castps_si256(_mm256_loadu_ps(x)),mask);
  m=_mm256_max_epi32(m,_mm256_andnot_si256(_mm256_cmpgt_epi32(v,inf),v));
  x+=8;n-=8;
 }
 float lanes[8];
 _mm256_storeu_ps(lanes,_mm256_castsi256_ps(m));
 return fmax(plainPeak(lanes,8),plainPeak(x,n));
}
#else
#include <arm_neon.h>
static double vectorPeak(const float *x,unsigned n){
 uint32x4_t m=vdupq_n_u32(0);
 while(n>=4){
  uint32x4_t v=vreinterpretq_u32_f32(vabsq_f32(vld1q_f32(x)));
  m=vmaxq_u32(m,vbicq_u32(v,vcgtq_u32(v,vdupq_n_u32(0x7f800000))));
  x+=4;n-=4;
 }
 float f;uint32_t bits=vmaxvq_u32(m);__builtin_memcpy(&f,&bits,4);
 return fmax(f,plainPeak(x,n));
}
#endif
static double (*blockPeak)(const float*,unsigned)=plainPeak;
#else
#define blockPeak plainPeak
#endif
#endif
