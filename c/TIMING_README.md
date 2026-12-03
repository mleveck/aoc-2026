# Timing Utilities

Simple timing infrastructure for benchmarking C code.

## Quick Start

### 1. Add timing to your code (3 lines!)

```c
#include "timing.h"

int main() {
    // Your setup code here...

    timer t;
    timer_start(&t);
    // Code you want to time
    timer_end(&t);

    // Print result in parseable format
    timer_print(&t, "my_operation", "ms");  // or "us" or "ns"

    return 0;
}
```

### 2. Run benchmarks with the script

```bash
# Basic usage (default: 100 runs, 10 warmup)
./benchmark.sh ./my_program input.txt

# Custom runs and warmup
./benchmark.sh ./my_program input.txt --runs 200 --warmup 20

# Multiple timers in one program
./benchmark.sh ./my_program --runs 50
```

## Output Format

Your program outputs:
```
Answer: 42
TIMER: solve 4.123456 ms
```

The benchmark script aggregates across runs:
```
Results:
========

solve:
  Mean:     4.123 ms
  Min:      3.987 ms
  Max:      5.234 ms
  Range:    1.247 ms
```

## Available Functions

### Starting/Stopping Timers
- `timer_start(timer *t)` - Start timing
- `timer_end(timer *t)` - Stop timing
- `timer_pause(timer *t)` / `timer_resume(timer *t)` - Exclude a section (e.g. file IO) from the measurement; time before the pause and after the resume is summed

### Getting Elapsed Time
- `timer_elapsed_ms(timer *t)` - Returns milliseconds
- `timer_elapsed_us(timer *t)` - Returns microseconds
- `timer_elapsed_ns(timer *t)` - Returns nanoseconds

### Printing Results
- `timer_print(timer *t, const char *label, const char *unit)` - Print in parseable format
  - `unit` can be "ms", "us", or "ns"

## Multiple Timers Example

```c
timer parse_time, solve_time;

timer_start(&parse_time);
data = parse_input(input);
timer_end(&parse_time);

timer_start(&solve_time);
result = solve(data);
timer_end(&solve_time);

printf("Result: %d\n", result);
timer_print(&parse_time, "parse", "us");
timer_print(&solve_time, "solve", "ms");
```

Output:
```
Result: 42
TIMER: parse 123.456789 us
TIMER: solve 4.567890 ms
```

Benchmark aggregates each timer separately:
```
Results:
========

parse:
  Mean:      124.123 us
  ...

solve:
  Mean:        4.568 ms
  ...
```

## Notes

- Timer resolution: nanosecond precision (actual resolution ~1 microsecond on most systems)
- Uses `clock_gettime(CLOCK_MONOTONIC)` for reliable timing
- Benchmark script automatically handles warmup and statistical aggregation
- All functions are `static inline` for zero overhead
