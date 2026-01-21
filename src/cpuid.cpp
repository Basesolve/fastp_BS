#include "cpuid.h"

#ifdef __APPLE__
#include <cpuid.h>
#elif defined(_WIN32)
#include <intrin.h>
#else
#include <cpuid.h>
#endif

bool CPUID::sInitialized = false;
bool CPUID::sHasAVX2 = false;
bool CPUID::sHasSSE4_2 = false;
bool CPUID::sHasSSE4_1 = false;

void CPUID::init() {
    if (sInitialized)
        return;
    
    unsigned int eax, ebx, ecx, edx;
    
#ifdef __APPLE__
    // macOS uses __cpuid_count
    __cpuid_count(7, 0, eax, ebx, ecx, edx);
    sHasAVX2 = (ebx & (1 << 5)) != 0;  // AVX2 bit
    
    __cpuid_count(1, 0, eax, ebx, ecx, edx);
    sHasSSE4_2 = (ecx & (1 << 20)) != 0;  // SSE4.2 bit
    sHasSSE4_1 = (ecx & (1 << 19)) != 0;  // SSE4.1 bit
#elif defined(_WIN32)
    // Windows uses __cpuidex
    int cpuInfo[4];
    __cpuidex(cpuInfo, 7, 0);
    sHasAVX2 = (cpuInfo[1] & (1 << 5)) != 0;
    
    __cpuidex(cpuInfo, 1, 0);
    sHasSSE4_2 = (cpuInfo[2] & (1 << 20)) != 0;
    sHasSSE4_1 = (cpuInfo[2] & (1 << 19)) != 0;
#else
    // Linux/Unix
    if (__get_cpuid_max(0, NULL) >= 7) {
        __cpuid_count(7, 0, eax, ebx, ecx, edx);
        sHasAVX2 = (ebx & (1 << 5)) != 0;
    }
    if (__get_cpuid_max(0, NULL) >= 1) {
        __cpuid_count(1, 0, eax, ebx, ecx, edx);
        sHasSSE4_2 = (ecx & (1 << 20)) != 0;
        sHasSSE4_1 = (ecx & (1 << 19)) != 0;
    }
#endif
    
    sInitialized = true;
}

bool CPUID::hasAVX2() {
    init();
    return sHasAVX2;
}

bool CPUID::hasSSE4_2() {
    init();
    return sHasSSE4_2;
}

bool CPUID::hasSSE4_1() {
    init();
    return sHasSSE4_1;
}
