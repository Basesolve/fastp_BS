# Fastp Performance Benchmark Results

## Test Configuration

**Date:** [Date of benchmark]  
**System:** [System specifications]  
**CPU:** [CPU model]  
**Cores:** [Number of cores]  
**Memory:** [Total memory]  
**Dataset:** testdata/benchmark/test_R1.fq, test_R2.fq  
**Read Count:** [Number of reads]

## Performance Comparison

| Metric | Original (fastp) | Optimized (fastp-opt) | Improvement |
|--------|------------------|----------------------|-------------|
| Real Time (s) | [value] | [value] | [X%] |
| User Time (s) | [value] | [value] | [X%] |
| System Time (s) | [value] | [value] | [X%] |
| Throughput (reads/s) | [value] | [value] | [X%] |
| Memory Peak (MB) | [value] | [value] | [X%] |

## Speedup Summary

- **Overall Speedup:** [X]x
- **Time Saved:** [X] seconds ([X]% reduction)
- **Throughput Increase:** [X]%

## Correctness Verification

- [ ] R1 outputs are identical
- [ ] R2 outputs are identical
- [ ] JSON reports match (functionally)
- [ ] HTML reports generated successfully

## Optimizations Applied

1. **SIMD Overlap Analysis** - AVX2/SSE4.2 accelerated mismatch counting
2. **SIMD Adapter Trimming** - Vectorized pattern matching
3. **SIMD Quality Processing** - Parallel quality score and N-base counting
4. **String Optimizations** - Reduced allocations, pre-computed thresholds
5. **Compiler Optimizations** - -mavx2 -march=native -flto
6. **Buffer Size Increases** - Larger I/O buffers for better throughput

## CPU Features Detected

- AVX2: [Yes/No]
- SSE4.2: [Yes/No]
- SSE4.1: [Yes/No]

## Notes

[Additional observations, system-specific notes, etc.]

## Raw Data

See `benchmark_output/timing.csv` for detailed timing data.
