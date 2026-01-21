#ifndef ADAPTER_TRIMMER_SIMD_H
#define ADAPTER_TRIMMER_SIMD_H

// SIMD-accelerated adapter matching functions
class AdapterTrimmerSIMD {
public:
    // Match adapter sequence against read sequence with allowed mismatches
    // Returns true if match found within allowedMismatch, false otherwise
    // pos: starting position in read
    // cmplen: length to compare
    static bool matchAdapterSIMD(const char* read, const char* adapter, int pos, int cmplen, int allowedMismatch);
    
    // Scalar fallback version
    static bool matchAdapterScalar(const char* read, const char* adapter, int pos, int cmplen, int allowedMismatch);
};

#endif /* ADAPTER_TRIMMER_SIMD_H */
