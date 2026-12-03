// naive solution just for benchmarking purposes
#include "../util.h"
#include "../timing.h"

const char WPS[6] = {'r', 'o', 'y', 'g', 'b', 'v'};

static inline char next_wp() {
    static i64 ptr = 0;
    ptr = (ptr +1) % 6;
    return WPS[ptr];
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 4);
    s8 prog = read_input(argc, argv, &perm);
    prog.len--; // chop \n

    timer t; 
    timer_start(&t);

    i64 dist = 0;
    for (size i = 0; i < prog.len; i++) {
        u8 inst = prog.data[i];
        while (inst != next_wp()) {
            dist++;
        }
        dist++;
    }

    timer_end(&t);
    printf("Distance traveled: %lld\n", dist);
    timer_print(&t, "computer_time", "ns");
    return 0;
}
