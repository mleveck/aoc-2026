#include "../util.h"
#include "../timing.h"

const char *WAYPOINTS = "roygbv";

static i64list make_inst_counts(s8 prog, arena *perm) {
    i64list inst_counts = new_i64list(26, 26, perm);
    for (size i = 0; i < prog.len; i++) {
        u8 inst = prog.data[i] - 'a';
        inst_counts.data[inst]++;
    }
    return inst_counts;
}

static inline i64 get_inst_count(i64list inst_counts, u8 inst) {
    return inst_counts.data[inst - 'a'];
}

static inline void dec_inst_count(i64list inst_counts, u8 inst) {
    inst_counts.data[inst - 'a']--;
}

static inline void set_inst_count(i64list inst_counts, u8 inst, i64 val) {
    inst_counts.data[inst - 'a'] = val;
}

i64 calc_dist(i64list inst_counts) {
    size wp_idx = 0;
    i64 total_dist = 0;
    for (int step_dist = 6; step_dist > 0;) {
        size cand_wp_idx = (wp_idx + step_dist) % 6;
        u8 cand_wp = WAYPOINTS[cand_wp_idx];
        i64 cand_counts = get_inst_count(inst_counts, cand_wp);
        if (cand_counts > 0) {
            if (cand_wp_idx == wp_idx) { // same => drain waypoint
                total_dist += step_dist * cand_counts;
                set_inst_count(inst_counts, cand_wp, 0);
                step_dist = 5;
            } else { // decrement and transition
                total_dist += step_dist;
                dec_inst_count(inst_counts, cand_wp);
                step_dist = 6;
            }
            wp_idx = cand_wp_idx;
            continue;
        }
        step_dist--;
    }
    return total_dist;
}

int main(int argc, char **argv) {
    timer t;
//    timer_start(&t);
    arena perm = arena_create(1024L * 4);
 //   timer_pause(&t); // exclude file IO
    s8 prog = read_input(argc, argv, &perm);
  //  timer_resume(&t);
    prog.len--; // chop \n
    i64list inst_counts = make_inst_counts(prog, &perm);
    timer_start(&t);
    i64 dist = calc_dist(inst_counts);
    timer_end(&t);
    printf("Distance traveled: %lld\n", dist);
    timer_print(&t, "compute_time", "ns");
    return 0;
}
