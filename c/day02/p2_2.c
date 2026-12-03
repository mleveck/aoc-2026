// C implementation of my colleague Asher's cool solution
#include "../util.h"
#include "../timing.h"

static i64 inst_counts[26] = {0};

static void set_inst_counts(s8 prog) {
    for (size i = 0; i< prog.len; i++) {
        u8 inst = prog.data[i] - 'a';
        inst_counts[inst]++;
    }
}

static inline i64 get_inst_count(u8 inst) {
    return inst_counts[inst - 'a'];
}

static i64 calc_dist(i64 num_inst) {
    i64 dist = 6 * num_inst;
    if (get_inst_count('o')) return dist - 5;
    if (get_inst_count('y')) return dist - 4;
    if (get_inst_count('g')) return dist - 3;
    if (get_inst_count('b')) return dist - 2;
    if (get_inst_count('v')) return dist - 1;
    return dist;
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 4);
    s8 prog = read_input(argc, argv, &perm);
    timer t;
    timer_start(&t);
    prog.len--; // chop \n
    set_inst_counts(prog);
    timer_end(&t);
    printf("Distance traveled: %lld\n", calc_dist(prog.len));
    timer_print(&t, "compute_time", "ns");
    return 0;
}
