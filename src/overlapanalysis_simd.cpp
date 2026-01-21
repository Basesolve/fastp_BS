#include "overlapanalysis_simd.h"
#include "cpuid.h"
#include <immintrin.h>
#include <emmintrin.h>
#include <cstring>

int OverlapAnalysisSIMD::countMismatchesScalar(const char* str1, const char* str2, int len, int maxDiff) {
    int diff = 0;
    for (int i = 0; i < len; i++) {
        if (str1[i] != str2[i]) {
            diff++;
            if (diff > maxDiff)
                return diff;
        }
    }
    return diff;
}

__attribute__((target("avx2")))
static int countMismatchesAVX2(const char* str1, const char* str2, int len, int maxDiff) {
    int diff = 0;
    int i = 0;
    
    // Process 32 bytes at a time with AVX2
    for (; i + 32 <= len && diff <= maxDiff; i += 32) {
        __m256i v1 = _mm256_loadu_si256((__m256i*)(str1 + i));
        __m256i v2 = _mm256_loadu_si256((__m256i*)(str2 + i));
        __m256i cmp = _mm256_cmpeq_epi8(v1, v2);
        int mask = _mm256_movemask_epi8(cmp);
        diff += 32 - __builtin_popcount(mask);
        
        if (diff > maxDiff)
            return diff;
    }
    
    // Handle remaining bytes with scalar
    for (; i < len && diff <= maxDiff; i++) {
        if (str1[i] != str2[i]) {
            diff++;
            if (diff > maxDiff)
                return diff;
        }
    }
    
    return diff;
}

__attribute__((target("sse4.2")))
static int countMismatchesSSE4(const char* str1, const char* str2, int len, int maxDiff) {
    int diff = 0;
    int i = 0;
    
    // Process 16 bytes at a time with SSE4.2
    for (; i + 16 <= len && diff <= maxDiff; i += 16) {
        __m128i v1 = _mm_loadu_si128((__m128i*)(str1 + i));
        __m128i v2 = _mm_loadu_si128((__m128i*)(str2 + i));
        __m128i cmp = _mm_cmpeq_epi8(v1, v2);
        int mask = _mm_movemask_epi8(cmp);
        diff += 16 - __builtin_popcount(mask);
        
        if (diff > maxDiff)
            return diff;
    }
    
    // Handle remaining bytes with scalar
    for (; i < len && diff <= maxDiff; i++) {
        if (str1[i] != str2[i]) {
            diff++;
            if (diff > maxDiff)
                return diff;
        }
    }
    
    return diff;
}

int OverlapAnalysisSIMD::countMismatchesSIMD(const char* str1, const char* str2, int len, int maxDiff) {
    // Use AVX2 if available, otherwise SSE4.2, otherwise scalar
    if (CPUID::hasAVX2() && len >= 32) {
        return countMismatchesAVX2(str1, str2, len, maxDiff);
    } else if (CPUID::hasSSE4_2() && len >= 16) {
        return countMismatchesSSE4(str1, str2, len, maxDiff);
    } else {
        // Fallback to scalar
        return countMismatchesScalar(str1, str2, len, maxDiff);
    }
}
