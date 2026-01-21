#!/bin/bash
# Script to download a small paired-end FASTQ dataset for benchmarking

set -e

BENCHMARK_DIR="testdata/benchmark"
mkdir -p "$BENCHMARK_DIR"

echo "Downloading test dataset..."

# Try to download from ENA (European Nucleotide Archive) - using a small public dataset
# Alternative: Use existing test data if download fails

# For now, let's use the existing test data and duplicate it to create a larger dataset
if [ -f "testdata/R1.fq" ] && [ -f "testdata/R2.fq" ]; then
    echo "Using existing test data and creating larger benchmark dataset..."
    
    # Create a larger dataset by concatenating the existing one multiple times
    cat testdata/R1.fq testdata/R1.fq testdata/R1.fq testdata/R1.fq testdata/R1.fq > "$BENCHMARK_DIR/test_R1.fq"
    cat testdata/R2.fq testdata/R2.fq testdata/R2.fq testdata/R2.fq testdata/R2.fq > "$BENCHMARK_DIR/test_R2.fq"
    
    echo "Benchmark dataset created:"
    ls -lh "$BENCHMARK_DIR/"
    echo "Read count:"
    echo "R1: $(grep -c '^@' "$BENCHMARK_DIR/test_R1.fq" || echo '0')"
    echo "R2: $(grep -c '^@' "$BENCHMARK_DIR/test_R2.fq" || echo '0')"
else
    echo "Error: testdata/R1.fq and testdata/R2.fq not found"
    exit 1
fi
