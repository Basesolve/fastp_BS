#ifndef FILTER_SIMD_H
#define FILTER_SIMD_H

// SIMD-accelerated quality filtering functions
class FilterSIMD {
public:
    // Process quality scores and sequence in one pass
    // Returns true if all processing completed, false on error
    static bool processQualitySIMD(const char* seq, const char* qual, int len,
                                   char qualifiedQual, int& totalQual, 
                                   int& lowQualNum, int& nBaseNum);
    
    // Scalar fallback version
    static bool processQualityScalar(const char* seq, const char* qual, int len,
                                     char qualifiedQual, int& totalQual, 
                                     int& lowQualNum, int& nBaseNum);
};

#endif /* FILTER_SIMD_H */
