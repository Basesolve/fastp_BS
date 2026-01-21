#include "filter_simd.h"
#include "cpuid.h"
#include <immintrin.h>
#include <emmintrin.h>

bool FilterSIMD::processQualityScalar(const char* seq, const char* qual, int len,
                                      char qualifiedQual, int& totalQual, 
                                      int& lowQualNum, int& nBaseNum) {
    totalQual = 0;
    lowQualNum = 0;
    nBaseNum = 0;
    
    for(int i=0; i<len; i++) {
        char base = seq[i];
        char q = qual[i];
        
        totalQual += q - 33;
        
        if(q < qualifiedQual)
            lowQualNum++;
        
        if(base == 'N')
            nBaseNum++;
    }
    
    return true;
}

__attribute__((target("avx2")))
static bool processQualityAVX2(const char* seq, const char* qual, int len,
                               char qualifiedQual, int& totalQual, 
                               int& lowQualNum, int& nBaseNum) {
    __m256i qual_offset = _mm256_set1_epi8(33);
    __m256i qual_threshold = _mm256_set1_epi8(qualifiedQual);
    __m256i n_base = _mm256_set1_epi8('N');
    
    int i = 0;
    
    for (; i + 32 <= len; i += 32) {
        __m256i q = _mm256_loadu_si256((__m256i*)(qual + i));
        __m256i s = _mm256_loadu_si256((__m256i*)(seq + i));
        
        __m256i q_sub = _mm256_sub_epi8(q, qual_offset);
        for (int j = 0; j < 32; j++) {
            totalQual += ((signed char*)&q_sub)[j];
        }
        
        __m256i low_qual = _mm256_cmpgt_epi8(qual_threshold, q);
        lowQualNum += __builtin_popcount(_mm256_movemask_epi8(low_qual));
        
        __m256i is_n = _mm256_cmpeq_epi8(s, n_base);
        nBaseNum += __builtin_popcount(_mm256_movemask_epi8(is_n));
    }
    
    for (; i < len; i++) {
        totalQual += qual[i] - 33;
        if (qual[i] < qualifiedQual)
            lowQualNum++;
        if (seq[i] == 'N')
            nBaseNum++;
    }
    
    return true;
}

__attribute__((target("sse4.2")))
static bool processQualitySSE4(const char* seq, const char* qual, int len,
                              char qualifiedQual, int& totalQual, 
                              int& lowQualNum, int& nBaseNum) {
    __m128i qual_offset = _mm_set1_epi8(33);
    __m128i qual_threshold = _mm_set1_epi8(qualifiedQual);
    __m128i n_base = _mm_set1_epi8('N');
    
    int i = 0;
    
    for (; i + 16 <= len; i += 16) {
        __m128i q = _mm_loadu_si128((__m128i*)(qual + i));
        __m128i s = _mm_loadu_si128((__m128i*)(seq + i));
        
        __m128i q_sub = _mm_sub_epi8(q, qual_offset);
        for (int j = 0; j < 16; j++) {
            totalQual += ((signed char*)&q_sub)[j];
        }
        
        __m128i low_qual = _mm_cmpgt_epi8(qual_threshold, q);
        lowQualNum += __builtin_popcount(_mm_movemask_epi8(low_qual));
        
        __m128i is_n = _mm_cmpeq_epi8(s, n_base);
        nBaseNum += __builtin_popcount(_mm_movemask_epi8(is_n));
    }
    
    for (; i < len; i++) {
        totalQual += qual[i] - 33;
        if (qual[i] < qualifiedQual)
            lowQualNum++;
        if (seq[i] == 'N')
            nBaseNum++;
    }
    
    return true;
}

bool FilterSIMD::processQualitySIMD(const char* seq, const char* qual, int len,
                                    char qualifiedQual, int& totalQual, 
                                    int& lowQualNum, int& nBaseNum) {
    totalQual = 0;
    lowQualNum = 0;
    nBaseNum = 0;
    
    if (CPUID::hasAVX2() && len >= 32) {
        return processQualityAVX2(seq, qual, len, qualifiedQual, totalQual, lowQualNum, nBaseNum);
    } else if (CPUID::hasSSE4_2() && len >= 16) {
        return processQualitySSE4(seq, qual, len, qualifiedQual, totalQual, lowQualNum, nBaseNum);
    } else {
        return processQualityScalar(seq, qual, len, qualifiedQual, totalQual, lowQualNum, nBaseNum);
    }
}
