#include "../util.h"

const char *WAYPOINTS = "roygbv";

i64list get_inst_counts(s8 prog, arena *perm) {
    i64list inst_counts = new_i64list(256, 256, perm);
    for (size i = 0; i < prog.len; i++) {
        u8 inst = prog.data[i];
        inst_counts.data[inst]++;
    }
    return inst_counts;
}

i64 calc_dist(i64list inst_counts) {
    size wp_idx = 0;
    i64 total_dist = 0;
    for (int step_dist = 6; step_dist > 0;) {
        size cand_wp_idx = (wp_idx + step_dist) % 6;
        u8 cand_wp = WAYPOINTS[cand_wp_idx];
        i64 cand_counts = inst_counts.data[cand_wp];
        if (cand_counts > 0) {
            if (cand_wp_idx == wp_idx) { // same => drain waypoint
                total_dist += step_dist * cand_counts;
                inst_counts.data[cand_wp] = 0;
                step_dist = 5;
            } else { // decrement and transition
                total_dist += step_dist;
                inst_counts.data[cand_wp]--;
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
    arena perm = arena_create(1024L * 80);
    s8 prog = read_input(argc, argv, &perm);
    i64list inst_counts = get_inst_counts(prog, &perm);
    printf("Distance traveled: %lld\n", calc_dist(inst_counts));
    return 0;
}
