#ifndef OVERLAP_ANALYSIS_SIMD_H
#define OVERLAP_ANALYSIS_SIMD_H

#include "overlapanalysis.h"

// SIMD-accelerated overlap analysis functions
class OverlapAnalysisSIMD {
public:
    // Count mismatches between two sequences using SIMD
    // Returns number of mismatches, or -1 if exceeds maxDiff early
    static int countMismatchesSIMD(const char* str1, const char* str2, int len, int maxDiff);
    
    // Scalar fallback version
    static int countMismatchesScalar(const char* str1, const char* str2, int len, int maxDiff);
};

#endif /* OVERLAP_ANALYSIS_SIMD_H */
