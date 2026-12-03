#ifndef TIMING_H
#define TIMING_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

// CLOCK_MONOTONIC is quantized to 1us on macOS (clock_getres reports 1000ns),
// which is far too coarse for tens-of-microseconds measurements. CLOCK_UPTIME_RAW
// maps to the raw 24MHz timebase (~42ns) and, unlike CLOCK_MONOTONIC_RAW, does not
// advance while the system is asleep.
#ifdef CLOCK_UPTIME_RAW
#define TIMER_CLOCK CLOCK_UPTIME_RAW
#else
#define TIMER_CLOCK CLOCK_MONOTONIC
#endif

typedef struct {
    struct timespec start;
    struct timespec end;
    int64_t accum_ns; // time accumulated from earlier start/pause segments
} timer;

static inline int64_t timespec_diff_ns(struct timespec *a, struct timespec *b) {
    return (int64_t)(b->tv_sec - a->tv_sec) * 1000000000 +
           (int64_t)(b->tv_nsec - a->tv_nsec);
}

static inline void timer_start(timer *t) {
    t->accum_ns = 0;
    clock_gettime(TIMER_CLOCK, &t->start);
}

// Stop counting without ending the timer, e.g. to exclude file IO. Must be
// followed by timer_resume before the next pause or timer_end.
static inline void timer_pause(timer *t) {
    clock_gettime(TIMER_CLOCK, &t->end);
    t->accum_ns += timespec_diff_ns(&t->start, &t->end);
}

static inline void timer_resume(timer *t) {
    clock_gettime(TIMER_CLOCK, &t->start);
}

static inline void timer_end(timer *t) {
    clock_gettime(TIMER_CLOCK, &t->end);
}

// Subtract as integers before converting. The clock counts from boot, so going
// through double first would subtract two ~1e12 values to recover a small delta.
static inline int64_t timer_elapsed_raw_ns(timer *t) {
    return t->accum_ns + timespec_diff_ns(&t->start, &t->end);
}

static inline double timer_elapsed_ms(timer *t) {
    return (double)timer_elapsed_raw_ns(t) / 1000000.0;
}

static inline double timer_elapsed_us(timer *t) {
    return (double)timer_elapsed_raw_ns(t) / 1000.0;
}

static inline double timer_elapsed_ns(timer *t) {
    return (double)timer_elapsed_raw_ns(t);
}

// Print timing result in parseable format
// Format: TIMER: <label> <value> <unit>
static inline void timer_print(timer *t, const char *label, const char *unit) {
    double elapsed;
    if (strcmp(unit, "ms") == 0) {
        elapsed = timer_elapsed_ms(t);
    } else if (strcmp(unit, "us") == 0) {
        elapsed = timer_elapsed_us(t);
    } else if (strcmp(unit, "ns") == 0) {
        elapsed = timer_elapsed_ns(t);
    } else {
        fprintf(stderr, "Unknown unit: %s\n", unit);
        return;
    }
    printf("TIMER: %s %.6f %s\n", label, elapsed, unit);
}

// Run a benchmark N times and print statistics
static inline void benchmark(const char *name, void (*fn)(void *), void *arg, int iterations) {
    double total = 0.0;
    double min = 1e9;
    double max = 0.0;

    // Warmup
    for (int i = 0; i < 10; i++) {
        fn(arg);
    }

    // Actual runs
    for (int i = 0; i < iterations; i++) {
        timer t;
        timer_start(&t);
        fn(arg);
        timer_end(&t);

        double elapsed = timer_elapsed_ms(&t);
        total += elapsed;
        if (elapsed < min) min = elapsed;
        if (elapsed > max) max = elapsed;
    }

    double mean = total / iterations;
    printf("%s: %.3f ms (min: %.3f, max: %.3f, avg: %.3f over %d runs)\n",
           name, mean, min, max, mean, iterations);
}

#endif // TIMING_H
