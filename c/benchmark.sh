#!/bin/bash

# Usage: benchmark.sh <executable> [args...] [--runs N] [--warmup N]
# Example: benchmark.sh ./p2 input.txt --runs 100 --warmup 10

# Default values
RUNS=100
WARMUP=10

# Parse arguments
ARGS=()
while [[ $# -gt 0 ]]; do
    case $1 in
        --runs)
            RUNS="$2"
            shift 2
            ;;
        --warmup)
            WARMUP="$2"
            shift 2
            ;;
        *)
            ARGS+=("$1")
            shift
            ;;
    esac
done

if [ ${#ARGS[@]} -eq 0 ]; then
    echo "Usage: $0 <executable> [args...] [--runs N] [--warmup N]"
    exit 1
fi

EXECUTABLE="${ARGS[0]}"
EXEC_ARGS=("${ARGS[@]:1}")

if [ ! -x "$EXECUTABLE" ]; then
    echo "Error: $EXECUTABLE is not executable"
    exit 1
fi

echo "Benchmarking: $EXECUTABLE ${EXEC_ARGS[*]}"
echo "Warmup: $WARMUP runs, Benchmark: $RUNS runs"
echo ""

# Sanity check: one run up front so a broken binary reports its own error
# instead of silently yielding zero samples.
if ! CHECK_OUT=$("$EXECUTABLE" "${EXEC_ARGS[@]}" 2>&1); then
    echo "Error: $EXECUTABLE exited non-zero. Output:" >&2
    printf '%s\n' "$CHECK_OUT" >&2
    exit 1
fi
if ! printf '%s\n' "$CHECK_OUT" | grep -q "^TIMER:"; then
    echo "Error: $EXECUTABLE produced no TIMER: lines. Output:" >&2
    printf '%s\n' "$CHECK_OUT" >&2
    exit 1
fi

TEMP_FILE=$(mktemp)
trap 'rm -f "$TEMP_FILE"' EXIT

# Warmup runs. The first exec of a freshly built binary also pays macOS code
# signing / Gatekeeper verification, which these absorb.
for ((i=1; i<=WARMUP; i++)); do
    "$EXECUTABLE" "${EXEC_ARGS[@]}" > /dev/null 2>&1
done

# Collect timing data
FAILED=0
for ((i=1; i<=RUNS; i++)); do
    if OUT=$("$EXECUTABLE" "${EXEC_ARGS[@]}" 2>&1); then
        printf '%s\n' "$OUT" | grep "^TIMER:" >> "$TEMP_FILE"
    else
        FAILED=$((FAILED + 1))
    fi
done

if [ "$FAILED" -gt 0 ]; then
    echo "Warning: $FAILED of $RUNS runs exited non-zero and were discarded" >&2
    echo "" >&2
fi

# Process results per label
awk '
function swap(A, i, j,   t) { t = A[i]; A[i] = A[j]; A[j] = t }
function qsort(A, left, right,   i, last) {
    if (left >= right) return
    swap(A, left, left + int((right - left + 1) * rand()))
    last = left
    for (i = left + 1; i <= right; i++)
        if (A[i] < A[left]) swap(A, ++last, i)
    swap(A, left, last)
    qsort(A, left, last - 1)
    qsort(A, last + 1, right)
}
function pct(A, n, p,   idx) {
    idx = int(p * (n - 1)) + 1
    return A[idx]
}
BEGIN {
    FS = " "
    srand()
}
/^TIMER:/ {
    label = $2
    value = $3 + 0
    unit = $4

    if (!(label in count)) {
        count[label] = 0
        mean[label] = 0
        m2[label] = 0
        min[label] = value
        max[label] = value
        units[label] = unit
        order[++nlabels] = label
    }

    n = ++count[label]
    vals[label SUBSEP n] = value

    # Welford: numerically stable running mean/variance
    delta = value - mean[label]
    mean[label] += delta / n
    m2[label] += delta * (value - mean[label])

    if (value < min[label]) min[label] = value
    if (value > max[label]) max[label] = value
}
END {
    printf "Results:\n"
    printf "========\n\n"
    for (li = 1; li <= nlabels; li++) {
        label = order[li]
        n = count[label]
        unit = units[label]

        delete A
        for (i = 1; i <= n; i++) A[i] = vals[label SUBSEP i]
        qsort(A, 1, n)

        median = (n % 2) ? A[(n + 1) / 2] : (A[n / 2] + A[n / 2 + 1]) / 2
        sd = (n > 1) ? sqrt(m2[label] / (n - 1)) : 0

        # Min and median are the robust numbers here: process-level noise is
        # one-sided, so it can only ever inflate the mean.
        printf "%s:  (%d runs)\n", label, n
        printf "  Min:    %9.3f %s\n", min[label], unit
        printf "  Median: %9.3f %s\n", median, unit
        printf "  Mean:   %9.3f %s  +/- %.3f\n", mean[label], unit, sd
        printf "  p95:    %9.3f %s\n", pct(A, n, 0.95), unit
        printf "  Max:    %9.3f %s\n", max[label], unit
        printf "\n"
    }
}
' "$TEMP_FILE"
