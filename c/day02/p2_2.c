// C implementation of my colleague Asher's cool solution
#include "../util.h"
#include "../timing.h"

static i64list make_counts(s8 prog, arena *perm) {
    i64list counts = new_i64list(26, 26, perm);
    for (size i = 0; i< prog.len; i++) {
        u8 inst = prog.data[i] - 'a';
        counts.data[inst]++;
    }
    return counts;
}

static inline i64 get_count(i64list counts, u8 inst) {
    return counts.data[inst - 'a'];
}

static i64 calc_dist(i64list counts, i64 num_inst) {
    i64 dist = 6 * num_inst;
    if (get_count(counts, 'o')) return dist - 5;
    if (get_count(counts, 'y')) return dist - 4;
    if (get_count(counts, 'g')) return dist - 3;
    if (get_count(counts, 'b')) return dist - 2;
    if (get_count(counts, 'v')) return dist - 1;
    return dist;
}

int main(int argc, char **argv) {
    timer t;
//    timer_start(&t);
    arena perm = arena_create(1024L * 4);
//    timer_pause(&t); // exclude file IO
    s8 prog = read_input(argc, argv, &perm);
//   timer_resume(&t);
    prog.len--; // chop \n
    i64list counts = make_counts(prog, &perm);
    timer_start(&t);
    i64 dist = calc_dist(counts, prog.len);
    timer_end(&t);
    printf("Distance traveled: %lld\n", dist);
    timer_print(&t, "compute_time", "ns");
    return 0;
}
