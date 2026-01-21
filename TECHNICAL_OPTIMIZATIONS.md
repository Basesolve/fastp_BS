# Fastp Technical Optimization Guide

## Detailed Code-Level Optimizations

This document provides specific code examples for optimizing fastp's performance-critical sections.

## 1. Overlap Analysis - SIMD Vectorization

### Current Implementation (overlapanalysis.cpp:39-45)
```cpp
for (i=0; i<overlap_len; i++) {
    if (str1[offset + i] != str2[i]){
        diff += 1;
        if (diff > overlapDiffLimit && i < complete_compare_require)
            break;
    }
}
```

### Optimized SIMD Version
```cpp
#include <immintrin.h>  // For AVX2
#include <emmintrin.h>  // For SSE2

// SIMD-accelerated comparison
int count_mismatches_simd(const char* str1, const char* str2, int len, int max_diff) {
    int diff = 0;
    int i = 0;
    
    // Process 32 bytes at a time with AVX2
    for (; i + 32 <= len && diff <= max_diff; i += 32) {
        __m256i v1 = _mm256_loadu_si256((__m256i*)(str1 + i));
        __m256i v2 = _mm256_loadu_si256((__m256i*)(str2 + i));
        __m256i cmp = _mm256_cmpeq_epi8(v1, v2);
        int mask = _mm256_movemask_epi8(cmp);
        diff += 32 - __builtin_popcount(mask);
        
        if (diff > max_diff)
            break;
    }
    
    // Handle remaining bytes
    for (; i < len && diff <= max_diff; i++) {
        if (str1[i] != str2[i])
            diff++;
    }
    
    return diff;
}
```

**Expected Speedup**: 4-8x for overlap_len > 32

## 2. Adapter Trimming - SIMD Pattern Matching

### Current Implementation (adaptertrimmer.cpp:99-107)
```cpp
for(int i=max(0, -pos); i<cmplen; i++) {
    if( adata[i] != rdata[i+pos] ){
        mismatch++;
        if(mismatch > allowedMismatch) {
            matched = false;
            break;
        }
    }
}
```

### Optimized Version with Early Termination
```cpp
// SIMD-accelerated adapter matching with early termination
bool match_adapter_simd(const char* read, const char* adapter, 
                        int read_len, int adapter_len, int pos, int max_mismatch) {
    int cmplen = min(read_len - pos, adapter_len);
    int allowedMismatch = cmplen / 8;
    
    if (cmplen < 8) {
        // Fallback to scalar for short sequences
        return match_adapter_scalar(read, adapter, read_len, adapter_len, pos, max_mismatch);
    }
    
    int mismatch = 0;
    int i = max(0, -pos);
    
    // Process 32 bytes at a time
    for (; i + 32 <= cmplen && mismatch <= allowedMismatch; i += 32) {
        __m256i r = _mm256_loadu_si256((__m256i*)(read + pos + i));
        __m256i a = _mm256_loadu_si256((__m256i*)(adapter + i));
        __m256i cmp = _mm256_cmpeq_epi8(r, a);
        int mask = _mm256_movemask_epi8(cmp);
        mismatch += 32 - __builtin_popcount(mask);
        
        // Early termination
        if (mismatch > allowedMismatch)
            return false;
    }
    
    // Handle remaining bytes
    for (; i < cmplen && mismatch <= allowedMismatch; i++) {
        if (read[pos + i] != adapter[i])
            mismatch++;
    }
    
    return mismatch <= allowedMismatch;
}
```

**Expected Speedup**: 3-6x for adapter_len > 16

## 3. Quality Score Processing - SIMD

### Current Implementation (filter.cpp:29-40)
```cpp
for(int i=0; i<rlen; i++) {
    char base = seqstr[i];
    char qual = qualstr[i];
    
    totalQual += qual - 33;
    
    if(qual < mOptions->qualfilter.qualifiedQual)
        lowQualNum ++;
    
    if(base == 'N')
        nBaseNum++;
}
```

### Optimized SIMD Version
```cpp
void process_quality_simd(const char* seq, const char* qual, int len,
                          char qualifiedQual, int& totalQual, 
                          int& lowQualNum, int& nBaseNum) {
    totalQual = 0;
    lowQualNum = 0;
    nBaseNum = 0;
    
    // Prepare constants
    __m256i qual_offset = _mm256_set1_epi8(33);
    __m256i qual_threshold = _mm256_set1_epi8(qualifiedQual);
    __m256i n_base = _mm256_set1_epi8('N');
    
    int i = 0;
    
    // Process 32 bytes at a time
    for (; i + 32 <= len; i += 32) {
        __m256i q = _mm256_loadu_si256((__m256i*)(qual + i));
        __m256i s = _mm256_loadu_si256((__m256i*)(seq + i));
        
        // Subtract 33 from quality scores
        __m256i q_sub = _mm256_sub_epi8(q, qual_offset);
        
        // Sum quality scores (horizontal sum)
        int sum = 0;
        for (int j = 0; j < 32; j++) {
            sum += ((char*)&q_sub)[j];
        }
        totalQual += sum;
        
        // Count low quality bases
        __m256i low_qual = _mm256_cmpgt_epi8(qual_threshold, q);
        lowQualNum += __builtin_popcount(_mm256_movemask_epi8(low_qual));
        
        // Count N bases
        __m256i is_n = _mm256_cmpeq_epi8(s, n_base);
        nBaseNum += __builtin_popcount(_mm256_movemask_epi8(is_n));
    }
    
    // Handle remaining bytes
    for (; i < len; i++) {
        totalQual += qual[i] - 33;
        if (qual[i] < qualifiedQual)
            lowQualNum++;
        if (seq[i] == 'N')
            nBaseNum++;
    }
}
```

**Expected Speedup**: 4-6x for reads > 32bp

## 4. Sliding Window Quality Calculation

### Current Implementation (filter.cpp:124-133)
```cpp
for(s=front; s+w<l-tail; s++) {
    totalQual += qualstr[s+w-1];
    // rolling
    if(s > front) {
        totalQual -= qualstr[s-1];
    }
    // add 33 for phred33 transforming
    if((double)totalQual / (double)w >= 33 + mOptions->qualityCut.qualityFront)
        break;
}
```

### Optimized Version with Pre-computation
```cpp
// Pre-compute threshold to avoid division in loop
int threshold = (33 + mOptions->qualityCut.qualityFront) * w;

// Initialize window sum
int totalQual = 0;
for(int i = front; i < front + w - 1; i++) {
    totalQual += qualstr[i];
}

// Sliding window with SIMD where possible
for(int s = front; s + w < l - tail; s++) {
    totalQual += qualstr[s + w - 1];
    
    if (s > front) {
        totalQual -= qualstr[s - 1];
    }
    
    // Compare integers instead of floating point
    if (totalQual >= threshold)
        break;
}
```

**Expected Speedup**: 1.5-2x (avoids floating point division)

## 5. Complexity Filter - SIMD

### Current Implementation (filter.cpp:73-75)
```cpp
for(int i=0; i<length-1; i++) {
    if(data[i] != data[i+1])
        diff++;
}
```

### Optimized SIMD Version
```cpp
int count_differences_simd(const char* data, int length) {
    if (length < 2)
        return 0;
    
    int diff = 0;
    int i = 0;
    
    // Process 32 bytes at a time
    // Compare data[i] with data[i+1] using SIMD
    for (; i + 32 < length; i += 32) {
        __m256i current = _mm256_loadu_si256((__m256i*)(data + i));
        __m256i next = _mm256_loadu_si256((__m256i*)(data + i + 1));
        __m256i cmp = _mm256_cmpeq_epi8(current, next);
        int mask = _mm256_movemask_epi8(cmp);
        diff += 32 - __builtin_popcount(mask);
    }
    
    // Handle remaining bytes
    for (; i < length - 1; i++) {
        if (data[i] != data[i + 1])
            diff++;
    }
    
    return diff;
}
```

**Expected Speedup**: 4-6x

## 6. String Operations Optimization

### Issue: Frequent string copies and allocations

**Current Pattern**:
```cpp
string adapter1 = r1->mSeq->substr(len1, r1->length() - len1);
```

**Optimized Version**:
```cpp
// Use string_view (C++17) or raw pointers
const char* adapter_start = r1->mSeq->c_str() + len1;
int adapter_len = r1->length() - len1;

// Or pre-allocate adapter strings
static thread_local string adapter_buffer;
adapter_buffer.clear();
adapter_buffer.reserve(64);  // Typical adapter length
adapter_buffer.assign(r1->mSeq->c_str() + len1, adapter_len);
```

**Expected Speedup**: 10-20% reduction in allocations

## 7. Memory Alignment for SIMD

### Add to Makefile
```makefile
CXXFLAGS += -mavx2 -march=native -mtune=native
CXXFLAGS += -falign-loops=32 -falign-functions=32
```

### Align buffers
```cpp
// In fastqreader.cpp and writer.cpp
// Use aligned_alloc for SIMD buffers
char* aligned_buf = (char*)aligned_alloc(32, buffer_size);
```

## 8. Loop Unrolling for Small Loops

### Current
```cpp
for(int i=0; i<4; i++) {
    // process
}
```

### Optimized
```cpp
// Manual unrolling for small, hot loops
// process i=0
// process i=1
// process i=2
// process i=3
```

## 9. Branch Prediction Hints

### Add likely/unlikely hints
```cpp
// In hot paths
if (__builtin_expect(diff > overlapDiffLimit, 0)) {
    break;  // Unlikely path
}

if (__builtin_expect(matched, 1)) {
    // Likely path
    found = true;
    break;
}
```

## 10. Cache-Friendly Data Structures

### Reorganize Read structure
```cpp
// Group frequently accessed fields together
struct Read {
    // Hot path data (accessed together)
    char* seq_data;      // 8 bytes
    char* qual_data;     // 8 bytes
    int length;          // 4 bytes
    // Padding to 64-byte boundary
    
    // Cold path data (accessed less frequently)
    string* name;       // 8 bytes
    string* comment;     // 8 bytes
    // ...
};
```

## Implementation Strategy

1. **Phase 1**: Implement SIMD for overlap analysis (highest impact)
2. **Phase 2**: Implement SIMD for quality processing
3. **Phase 3**: Optimize adapter trimming
4. **Phase 4**: String operation optimizations
5. **Phase 5**: Memory and cache optimizations

## Testing and Validation

1. **Functional tests**: Ensure optimizations produce identical results
2. **Performance benchmarks**: Measure before/after on real datasets
3. **CPU feature detection**: Use runtime CPUID to enable SIMD only on supported CPUs
4. **Fallback implementations**: Provide scalar fallbacks for non-SIMD CPUs

## CPU Feature Detection

```cpp
#include <cpuid.h>

bool has_avx2() {
    unsigned int eax, ebx, ecx, edx;
    __cpuid_count(7, 0, eax, ebx, ecx, edx);
    return (ebx & (1 << 5)) != 0;  // AVX2 bit
}

// Use feature detection to select implementation
if (has_avx2()) {
    diff = count_mismatches_simd_avx2(str1, str2, len, max_diff);
} else if (has_sse4_2()) {
    diff = count_mismatches_simd_sse4(str1, str2, len, max_diff);
} else {
    diff = count_mismatches_scalar(str1, str2, len, max_diff);
}
```

## Expected Overall Performance

With all optimizations implemented:
- **Overlap analysis**: 4-8x faster
- **Adapter trimming**: 3-6x faster  
- **Quality filtering**: 4-6x faster
- **Overall PE processing**: 2-3x faster
- **Overall SE processing**: 1.5-2x faster

## Notes

- SIMD code should be in separate files for maintainability
- Always provide scalar fallbacks
- Test on multiple CPU architectures
- Profile to verify improvements
- Consider compiler auto-vectorization hints (`#pragma omp simd`)
