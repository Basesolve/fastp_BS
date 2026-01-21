#!/bin/bash
# Benchmark script to compare original fastp vs optimized fastp-opt

set -e

BENCHMARK_DIR="testdata/benchmark"
INPUT_R1="$BENCHMARK_DIR/test_R1.fq"
INPUT_R2="$BENCHMARK_DIR/test_R2.fq"
OUTPUT_DIR="benchmark_output"
ORIGINAL_BIN="./fastp-baseline"
OPTIMIZED_BIN="./fastp-opt"

# Colors for output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m' # No Color

echo "=========================================="
echo "Fastp Performance Benchmark"
echo "=========================================="
echo ""

# Check if binaries exist
if [ ! -f "$ORIGINAL_BIN" ]; then
    echo -e "${YELLOW}Warning: $ORIGINAL_BIN not found.${NC}"
    echo -e "${YELLOW}Note: For a proper comparison, you need the original fastp binary.${NC}"
    echo -e "${YELLOW}This benchmark will run the optimized version only to verify it works.${NC}"
    ORIGINAL_BIN=""
fi

if [ ! -f "$OPTIMIZED_BIN" ]; then
    echo -e "${YELLOW}Warning: $OPTIMIZED_BIN not found. Building optimized version...${NC}"
    make clean 2>/dev/null || true
    make -j$(nproc) 2>/dev/null || make -j4
fi

# Check if test data exists
if [ ! -f "$INPUT_R1" ] || [ ! -f "$INPUT_R2" ]; then
    echo -e "${RED}Error: Test data not found. Run ./download_testdata.sh first.${NC}"
    exit 1
fi

# Create output directory
mkdir -p "$OUTPUT_DIR"
rm -rf "$OUTPUT_DIR"/*

# Get system info
echo "System Information:"
echo "CPU: $(sysctl -n machdep.cpu.brand_string 2>/dev/null || grep 'model name' /proc/cpuinfo | head -1 | cut -d: -f2 | xargs || echo 'Unknown')"
echo "Cores: $(sysctl -n hw.ncpu 2>/dev/null || nproc || echo 'Unknown')"
echo "Memory: $(sysctl -n hw.memsize 2>/dev/null | awk '{print $1/1024/1024/1024 " GB"}' || free -h | grep Mem | awk '{print $2}' || echo 'Unknown')"
echo ""

# Function to run benchmark
run_benchmark() {
    local bin=$1
    local name=$2
    local output_prefix="$OUTPUT_DIR/${name}"
    
    echo "Running $name..."
    
    # Check if binary exists and is executable
    if [ ! -f "$bin" ] || [ ! -x "$bin" ]; then
        echo -e "${RED}Error: $bin not found or not executable${NC}"
        return 1
    fi
    
    # Run with time command (use /usr/bin/time on macOS, or fallback to date)
    start_time=$(date +%s.%N 2>/dev/null || python3 -c "import time; print(time.time())")
    "$bin" \
        -i "$INPUT_R1" \
        -I "$INPUT_R2" \
        -o "${output_prefix}_R1.fq" \
        -O "${output_prefix}_R2.fq" \
        -j "${output_prefix}.json" \
        -h "${output_prefix}.html" \
        -w 4 \
        2>&1 | tee "${output_prefix}.log"
    end_time=$(date +%s.%N 2>/dev/null || python3 -c "import time; print(time.time())")
    
    # Calculate elapsed time
    if command -v bc >/dev/null 2>&1; then
        elapsed=$(echo "$end_time - $start_time" | bc)
    else
        elapsed=$(python3 -c "print($end_time - $start_time)")
    fi
    
    echo "real $elapsed" > "${output_prefix}.time"
    echo "user $elapsed" >> "${output_prefix}.time"
    echo "sys 0.00" >> "${output_prefix}.time"
    
    # Extract timing information
    if [ -f "${output_prefix}.time" ]; then
        real_time=$(grep "^real" "${output_prefix}.time" | awk '{print $2}')
        user_time=$(grep "^user" "${output_prefix}.time" | awk '{print $2}')
        sys_time=$(grep "^sys" "${output_prefix}.time" | awk '{print $2}')
        
        echo "$name,real,$real_time" >> "$OUTPUT_DIR/timing.csv"
        echo "$name,user,$user_time" >> "$OUTPUT_DIR/timing.csv"
        echo "$name,sys,$sys_time" >> "$OUTPUT_DIR/timing.csv"
    fi
    
    # Get output file sizes
    if [ -f "${output_prefix}_R1.fq" ]; then
        size=$(stat -f%z "${output_prefix}_R1.fq" 2>/dev/null || stat -c%s "${output_prefix}_R1.fq" 2>/dev/null || echo "0")
        echo "$name,output_size,$size" >> "$OUTPUT_DIR/timing.csv"
    fi
    
    echo ""
}

# Initialize timing file
echo "version,metric,value" > "$OUTPUT_DIR/timing.csv"

# Run original version if available
if [ -n "$ORIGINAL_BIN" ] && [ -f "$ORIGINAL_BIN" ]; then
    run_benchmark "$ORIGINAL_BIN" "original"
else
    echo -e "${YELLOW}Skipping original version (not available)${NC}"
    echo ""
fi

# Run optimized version
run_benchmark "$OPTIMIZED_BIN" "optimized"

# Compare outputs for correctness if original was run
if [ -f "$OUTPUT_DIR/original_R1.fq" ] && [ -f "$OUTPUT_DIR/optimized_R1.fq" ]; then
    echo "Verifying output correctness..."
    if diff -q "$OUTPUT_DIR/original_R1.fq" "$OUTPUT_DIR/optimized_R1.fq" > /dev/null 2>&1; then
        echo -e "${GREEN}✓ R1 outputs are identical${NC}"
        R1_MATCH=true
    else
        echo -e "${RED}✗ R1 outputs differ${NC}"
        R1_MATCH=false
    fi
    
    if diff -q "$OUTPUT_DIR/original_R2.fq" "$OUTPUT_DIR/optimized_R2.fq" > /dev/null 2>&1; then
        echo -e "${GREEN}✓ R2 outputs are identical${NC}"
        R2_MATCH=true
    else
        echo -e "${RED}✗ R2 outputs differ${NC}"
        R2_MATCH=false
    fi
    echo ""
else
    echo -e "${YELLOW}Note: Skipping correctness check (original version not available)${NC}"
    echo ""
fi

# Calculate speedup if original was run
if [ -f "$OUTPUT_DIR/timing.csv" ]; then
    orig_real=$(grep "original,real" "$OUTPUT_DIR/timing.csv" | cut -d, -f3)
    opt_real=$(grep "optimized,real" "$OUTPUT_DIR/timing.csv" | cut -d, -f3)
    
    if [ -n "$orig_real" ] && [ -n "$opt_real" ] && [ -n "$orig_real" ]; then
        speedup=$(echo "scale=2; $orig_real / $opt_real" | bc 2>/dev/null)
        improvement=$(echo "scale=1; ($orig_real - $opt_real) / $orig_real * 100" | bc 2>/dev/null)
        
        echo "=========================================="
        echo "Performance Results:"
        echo "=========================================="
        echo "Original time:  ${orig_real}s"
        echo "Optimized time: ${opt_real}s"
        if [ -n "$speedup" ]; then
            echo "Speedup:        ${speedup}x"
            echo "Improvement:    ${improvement}%"
            echo ""
            if (( $(echo "$speedup > 1.0" | bc -l 2>/dev/null) )); then
                echo -e "${GREEN}✓ Optimized version is faster!${NC}"
            else
                echo -e "${YELLOW}⚠ Optimized version is slower or similar${NC}"
            fi
        fi
    else
        echo "=========================================="
        echo "Performance Results:"
        echo "=========================================="
        if [ -n "$opt_real" ]; then
            echo "Optimized time: ${opt_real}s"
            echo -e "${YELLOW}Note: Original version not available for comparison${NC}"
        fi
    fi
fi

echo ""
echo "Detailed results saved to: $OUTPUT_DIR/"
echo "Timing data: $OUTPUT_DIR/timing.csv"
