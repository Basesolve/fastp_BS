#include "adaptertrimmer_simd.h"
#include "cpuid.h"
#include <immintrin.h>
#include <emmintrin.h>

bool AdapterTrimmerSIMD::matchAdapterScalar(const char* read, const char* adapter, int pos, int cmplen, int allowedMismatch) {
    int mismatch = 0;
    for(int i = 0; i < cmplen; i++) {
        if(adapter[i] != read[pos + i]) {
            mismatch++;
            if(mismatch > allowedMismatch) {
                return false;
            }
        }
    }
    return mismatch <= allowedMismatch;
}

__attribute__((target("avx2")))
static bool matchAdapterAVX2(const char* read, const char* adapter, int pos, int cmplen, int allowedMismatch) {
    int mismatch = 0;
    int i = 0;
    
    for (; i + 32 <= cmplen && mismatch <= allowedMismatch; i += 32) {
        __m256i r = _mm256_loadu_si256((__m256i*)(read + pos + i));
        __m256i a = _mm256_loadu_si256((__m256i*)(adapter + i));
        __m256i cmp = _mm256_cmpeq_epi8(r, a);
        int mask = _mm256_movemask_epi8(cmp);
        mismatch += 32 - __builtin_popcount(mask);
        
        if (mismatch > allowedMismatch)
            return false;
    }
    
    for (; i < cmplen && mismatch <= allowedMismatch; i++) {
        if(adapter[i] != read[pos + i]) {
            mismatch++;
            if(mismatch > allowedMismatch)
                return false;
        }
    }
    
    return mismatch <= allowedMismatch;
}

__attribute__((target("sse4.2")))
static bool matchAdapterSSE4(const char* read, const char* adapter, int pos, int cmplen, int allowedMismatch) {
    int mismatch = 0;
    int i = 0;
    
    for (; i + 16 <= cmplen && mismatch <= allowedMismatch; i += 16) {
        __m128i r = _mm_loadu_si128((__m128i*)(read + pos + i));
        __m128i a = _mm_loadu_si128((__m128i*)(adapter + i));
        __m128i cmp = _mm_cmpeq_epi8(r, a);
        int mask = _mm_movemask_epi8(cmp);
        mismatch += 16 - __builtin_popcount(mask);
        
        if (mismatch > allowedMismatch)
            return false;
    }
    
    for (; i < cmplen && mismatch <= allowedMismatch; i++) {
        if(adapter[i] != read[pos + i]) {
            mismatch++;
            if(mismatch > allowedMismatch)
                return false;
        }
    }
    
    return mismatch <= allowedMismatch;
}

bool AdapterTrimmerSIMD::matchAdapterSIMD(const char* read, const char* adapter, int pos, int cmplen, int allowedMismatch) {
    if (CPUID::hasAVX2() && cmplen >= 32) {
        return matchAdapterAVX2(read, adapter, pos, cmplen, allowedMismatch);
    } else if (CPUID::hasSSE4_2() && cmplen >= 16) {
        return matchAdapterSSE4(read, adapter, pos, cmplen, allowedMismatch);
    } else {
        return matchAdapterScalar(read, adapter, pos, cmplen, allowedMismatch);
    }
}
