#ifndef CPUID_H
#define CPUID_H

// CPU feature detection for SIMD optimizations
class CPUID {
public:
    static bool hasAVX2();
    static bool hasSSE4_2();
    static bool hasSSE4_1();
    static void init();
    
private:
    static bool sInitialized;
    static bool sHasAVX2;
    static bool sHasSSE4_2;
    static bool sHasSSE4_1;
};

#endif /* CPUID_H */
