#include "../timing.h"
#include "../util.h"
#include <stdio.h>
#include <stdlib.h>

#define NPIPES 7
#define NDIRS 4
#define MAX_VARS (140 * 140)
#define UMASK 0b0001
#define RMASK 0b0010
#define DMASK 0b0100
#define LMASK 0b1000

void gprint(const s8list grid) {
    for (size r = 0; r < grid.len; r++) {
        s8 row = grid.data[r];
        printf("%.*s\n", (int)row.len, row.data);
    }
    printf("\n");
}

typedef struct {
    u8 g[MAX_VARS];
    size nrow, ncol;
} grid;

typedef struct {
    size r, c;
} vec2;

//                          UP      R       D       L
const vec2 DIRS[4] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};
const u8 DIR_MASKS[4] = {0b0001, 0b0010, 0b0100, 0b1000};
const u8 PIPES[NPIPES] = {'|', '-', 'F', 'J', '7', 'L', '#'};
const size PIPE_IDX[128] = {['|'] = 0, ['-'] = 1, ['F'] = 2, ['J'] = 3,
                            ['7'] = 4, ['L'] = 5, ['#'] = 6};
const u8 PIPE_MASK[128] = {
    ['|'] = 0b00000001, ['-'] = 0b00000010, ['F'] = 0b00000100,
    ['J'] = 0b00001000, ['7'] = 0b00010000, ['L'] = 0b00100000,
    ['#'] = 0b01000000, ['.'] = 0b00111111};
const u8 PIPE_TO_DIRS[7] = {UMASK | DMASK,
                            RMASK | LMASK,
                            RMASK | DMASK,
                            LMASK | UMASK,
                            LMASK | DMASK,
                            UMASK | RMASK,
                            0};
u8 PIPE_DIR_MASK[4][7] = {0};

static inline size glen(const grid *g) { return g->nrow * g->ncol; }

static inline b32 valid_idx(const grid *g, size idx) {
    return (idx >= 0 && idx < glen(g));
}

u8 gget(const grid *g, size idx) {
    if (!valid_idx(g, idx)) {
        return PIPE_MASK['#'];
    }
    return g->g[idx];
}

void gset(grid *g, size idx, u8 val) {
    assert(valid_idx(g, idx) && "Tried to set invalid grid idx");
    g->g[idx] = val;
}

void gset_coord(grid *g, size r, size c, u8 val) {
    size idx = (r * g->ncol) + c;
    gset(g, idx, val);
}

u8 gget_coord(const grid *g, size r, size c) {
    size idx = (r * g->ncol) + c;
    return gget(g, idx);
}

size ggo(const grid *g, size idx, size dir_idx) {
    vec2 dir = DIRS[dir_idx];
    size row = (idx / g->ncol) + dir.r;
    size col = (idx % g->ncol) + dir.c;
    if (col < 0)
        return -1;
    if (col >= g->ncol)
        return -1;
    if (row < 0)
        return -1;
    if (row >= g->nrow)
        return -1;
    size g_idx = (dir.r * g->ncol) + dir.c + idx;
    return g_idx;
}

static inline b32 determined(u8 val) {
    return (val && 1 == __builtin_popcount(val));
}

void init_pipe_dir_mask() {
    for (int di = 0; di < NDIRS; di++) {
        u8 to_dmask = DIR_MASKS[di];
        u8 from_dmask = DIR_MASKS[(di + 2) % NDIRS];
        for (int pi1 = 0; pi1 < NPIPES; pi1++) {
            int pdm_idx = pi1;
            for (int pi2 = 0; pi2 < NPIPES; pi2++) {
                b32 p1_connects_from_dir =
                    PIPE_TO_DIRS[pi1] & from_dmask ? 1 : 0;
                b32 p2_connects_to_dir = PIPE_TO_DIRS[pi2] & to_dmask ? 1 : 0;
                b32 p1_in_dir_allow_p2 =
                    !(p1_connects_from_dir ^ p2_connects_to_dir);
                PIPE_DIR_MASK[di][pdm_idx] |= p1_in_dir_allow_p2 << pi2;
            }
        }
    }
}

void setup_grid(s8list char_grid, grid *g) {
    for (size r = 0; r < g->nrow; r++) {
        for (size c = 0; c < g->ncol; c++) {
            u8 pipe_char = char_grid.data[r].data[c];
            gset_coord(g, r, c, PIPE_MASK[pipe_char]);
        }
    }
}

b32 _cycle_helper(const grid *g, size idx, size from_dir_idx, size nsteps,
                  const size n_possible_conns, s8 *seen) {
    if (!valid_idx(g, idx)) {
        return 0;
    }
    if (seen->data[idx]) {
        if (nsteps < n_possible_conns) {
            return 0;
        }
        return 1;
    }
    seen->data[idx] = 1;
    u8 dom = gget(g, idx);
    i32 dom_size = __builtin_popcount(dom);
    assert(0 < dom_size);
    if (dom_size > 1)
        return 1; // we hit an unassigned node
    size pipe_idx = __builtin_ctz(dom);
    u8 dmasks = PIPE_TO_DIRS[pipe_idx];
    u8 next_dmask = dmasks & (~(1U << from_dir_idx) & 0b1111);
    i32 next_dir_idx = __builtin_ctz(next_dmask);
    size next_g_idx = ggo(g, idx, next_dir_idx);
    return _cycle_helper(g, next_g_idx, (next_dir_idx + 2) % NDIRS, nsteps + 1,
                         n_possible_conns, seen);
}

b32 validate_cycle(const grid *g, size idx, const size n_possible_conns,
                   arena scratch) {
    u8 dom = gget(g, idx);
    i32 pipe_idx = __builtin_ctz(dom);
    u8 dir_mask = PIPE_TO_DIRS[pipe_idx];
    i32 dir_idx1 = __builtin_ctz(dir_mask);
    dir_mask &= dir_mask - 1;
    i32 dir_idx2 = __builtin_ctz(dir_mask);
    s8 seen = new_s8(glen(g), glen(g), &scratch);
    s8 seen2 = new_s8(glen(g), glen(g), &scratch);
    return (_cycle_helper(g, idx, dir_idx2, 0, n_possible_conns, &seen) &&
            _cycle_helper(g, idx, dir_idx1, 0, n_possible_conns, &seen2));
}

u8 prune(const grid *g, size idx) {
    u8 new_val = gget(g, idx);
    for (size di = 0; di < NDIRS; di++) {
        u8 nval = gget(g, ggo(g, idx, di));
        u8 allow_mask = 0;
        assert(nval);
        while (nval) {
            u32 npipe_idx = __builtin_ctz(nval);
            nval &= nval - 1;
            allow_mask |= PIPE_DIR_MASK[di][npipe_idx];
        }
        new_val &= allow_mask;
    }
    return new_val;
}

b32 propagate(grid *g, size idx, size n_possible_conns, arena scratch) {
    size queue[MAX_VARS] = {0};
    b32 in_queue[MAX_VARS] = {0};
    size head = 0, tail = 0, count = 0;
    for (size di = 0; di < NDIRS; di++) {
        size nidx = ggo(g, idx, di);
        if (!valid_idx(g, nidx))
            continue;
        queue[tail] = nidx;
        tail = (tail + 1) % MAX_VARS;
        in_queue[nidx] = 1;
        count++;
    }

    while (count) {
        size cidx = queue[head];
        head = (head + 1) % MAX_VARS;
        in_queue[cidx] = 0;
        count--;
        u8 new_val = prune(g, cidx);
        if (!new_val)
            return 0;
        if (new_val != gget(g, cidx)) {
            gset(g, cidx, new_val);
            if (determined(new_val)) {
                b32 valid_cyc =
                    validate_cycle(g, cidx, n_possible_conns, scratch);
                if (!valid_cyc)
                    return 0;
            }
            for (int di = 0; di < NDIRS; di++) {
                size idx_to_propagate = ggo(g, cidx, di);
                if (!valid_idx(g, idx_to_propagate))
                    continue;
                if (in_queue[idx_to_propagate])
                    continue;
                queue[tail] = idx_to_propagate;
                tail = (tail + 1) % MAX_VARS;
                in_queue[idx_to_propagate] = 1;
                count++;
            }
        }
    }
    return 1;
}

void propagate_initial_state(grid *g, size n_possible_conns, arena scratch) {
    grid gcopy = *g;
    for (size i = 0; i < glen(g); i++) {
        u8 val = gget(&gcopy, i);
        if (determined(val)) {
            propagate(g, i, n_possible_conns, scratch);
        }
    }
}

s8list charg_from_g(const grid *g, arena *perm) {
    s8list charg = new_s8list(g->nrow, 0, perm);
    for (size r = 0; r < g->nrow; r++) {
        s8 row = new_s8(g->ncol, 0, perm);
        for (size c = 0; c < g->ncol; c++) {
            u8 pchar = '.';
            u8 gval = gget_coord(g, r, c);
            if (determined(gval)) {
                i32 pipe_idx = __builtin_ctz(gval);
                pchar = PIPES[pipe_idx];
            }
            append_u8(&row, pchar);
        }
        append_s8(&charg, row);
    }
    return charg;
}

i64 calc_cost(const s8list grid) {
    size nrow = grid.len, ncol = grid.data[0].len;
    i64 cost = 0;
    for (size row = 0; row < nrow; row++) {
        for (size col = 0; col < ncol; col++) {
            i64 pos_factor = 1 + row + 1000 * col;
            u8 c = grid.data[row].data[col];
            switch (c) {
            case '|':
                cost += 2 * pos_factor;
                break;
            case '-':
                cost += 3 * pos_factor;
                break;
            case 'F':
                cost += 5 * pos_factor;
                break;
            case '7':
                cost += 7 * pos_factor;
                break;
            case 'L':
                cost += 11 * pos_factor;
                break;
            case 'J':
                cost += 13 * pos_factor;
                break;
            }
        }
    }
    return cost;
}

b32 solve(grid *g, size n_possible_conns, size depth, arena scratch) {
    size best_var_idx = -1;
    i32 min_choices = 8;
    for (size i = 0; i < glen(g); i++) {
        u8 dom = gget(g, i);
        if (!determined(dom)) {
            i32 choices = __builtin_popcount(dom);
            if (choices < min_choices) {
                best_var_idx = i;
                min_choices = choices;
            }
            if (min_choices == 2)
                break;
        }
    }
    if (-1 == best_var_idx) {
        printf("got here\n");
        size start_idx = 0;
        while (PIPE_MASK['#'] == gget(g, start_idx)) {
            start_idx++;
        }
        return validate_cycle(g, start_idx, n_possible_conns, scratch);
    }
    u8 dom = gget(g, best_var_idx);
    grid *next = new (&scratch, grid, 1);
    while (dom) {
        i32 pipe_idx = __builtin_ctz(dom);
        dom &= dom - 1;
        *next = *g;
        gset(next, best_var_idx, 1U << pipe_idx);
        if (prune(next, gget(next, best_var_idx)) &&
            propagate(next, best_var_idx, n_possible_conns, scratch) &&
            validate_cycle(next, best_var_idx, n_possible_conns, scratch) &&
            solve(next, n_possible_conns, depth + 1, scratch)) {
            *g = *next;
            return 1;
        }
    }
    // printf("Reached depth %zu\n", depth);
    return 0;
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 128);
    arena scratch = arena_create(1024L * 1024L * 256);
    timer t;
    s8 input = read_input(argc, argv, &perm);
    s8list char_grid = get_lines(input, &perm);
    timer_start(&t);
    init_pipe_dir_mask();
    grid g = {0};
    g.nrow = char_grid.len;
    g.ncol = char_grid.data[0].len;
    setup_grid(char_grid, &g);
    size brick_count = 0;
    for (size i = 0; i < glen(&g); i++) {
        if (PIPE_MASK['#'] == gget(&g, i)) {
            brick_count++;
        }
    }
    size n_possible_conns = glen(&g) - brick_count;
    propagate_initial_state(&g, n_possible_conns, scratch);
    s8list new_char_grid = charg_from_g(&g, &perm);
    timer_end(&t);
    gprint(new_char_grid);
    printf("Cost is: %lld\n", calc_cost(new_char_grid));

    b32 solved = solve(&g, n_possible_conns, 0, scratch);
    s8list final_char_grid = charg_from_g(&g, &perm);
    gprint(final_char_grid);
    printf("Final Cost is: %lld\n", calc_cost(final_char_grid));
    printf("Found a solution: %d\n", solved);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
