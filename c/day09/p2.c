#include "../timing.h"
#include "../util.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    i16 r, c;
} point;

typedef struct pointlist {
    point *data;
    size len;
} pointlist;

static inline pointlist new_pointlist(size cap, size len, arena *a) {
    pointlist l = {0};
    l.len = len;
    l.data = new (a, point, cap);
    return l;
}

static inline void append_point(pointlist *l, point p) {
    l->data[l->len++] = p;
}

//                       UP        R      D       L
const point DIRS[4] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};
const u8 LOWER4_MASK = 0b1111;
const u8 DIR_MASKS[4] = {0b1000, 0b0100, 0b0010, 0b0001};
const u8 DMASK_TO_DIDX[16] = {
    [0b1000] = 0, [0b0100] = 1, [0b0010] = 2, [0b0001] = 3};
const u8 PIPE_TO_DIRS[128] = {['|'] = 0b1010, ['-'] = 0b0101, ['7'] = 0b0011,
                              ['J'] = 0b1001, ['F'] = 0b0110, ['L'] = 0b1100};
const u8 PIPE_FROM_DIRS[128] = {
    ['|'] = 0b1010, ['-'] = 0b0101, ['7'] = 0b1100, ['J'] = 0b0110,
    ['F'] = 0b1001, ['L'] = 0b0011, ['#'] = 0b0000};
const u8 DIRS_TO_PIPE[16] = {
    [0b1010] = '|', [0b0101] = '-', [0b0011] = '7', [0b1001] = 'J',
    [0b0110] = 'F', [0b1100] = 'L', [0b0000] = '#'};

void print_bin8(u8 val) {
    for (int i = 7; i >= 0; i--) {
        putchar((val & (1U << i)) ? '1' : '0');
    }
    putchar('\n');
}

void gprint(const s8list grid) {
    for (size r = 0; r < grid.len; r++) {
        s8 row = grid.data[r];
        for (size c = 0; c < row.len; c++) {
            printf("%c", row.data[c]);
            // printf("%.*s\n", (int)row.len, row.data);
        }
        printf("\n");
    }
    printf("\n");
}

u8 rev_dir_mask(u8 dir_mask) {
    return DIR_MASKS[(DMASK_TO_DIDX[dir_mask] + 2) % countof(DIR_MASKS)];
}

static inline u8 gget(const s8list grid, size r, size c) {
    size nrow = grid.len, ncol = grid.data[0].len;
    if (r < 0 || r >= nrow)
        return '#';
    if (c < 0 || c >= ncol)
        return '#';
    return grid.data[r].data[c];
}

static inline u8 gg_get(const s8list grid_graph, size r, size c) {
    size nrow = grid_graph.len, ncol = grid_graph.data[0].len;
    if (r < 0 || r >= nrow)
        return 0;
    if (c < 0 || c >= ncol)
        return 0;
    return grid_graph.data[r].data[c];
}

static inline u8 get_must_conns(u8 graph_val) {
    return (graph_val >> 4) & LOWER4_MASK;
}

static inline u8 get_can_conns(u8 graph_val) { return graph_val & LOWER4_MASK; }

static inline b32 is_determined(u8 must_conns) {
    return 2 == __builtin_popcount(must_conns);
}

u8 must_place(const s8list grid, i16 r, i16 c) {
    u8 must_connect_dirs = 0;
    u8 cant_connect_dirs = 0;
    for (size di = 0; di < countof(DIRS); di++) {
        point d = DIRS[di];
        u8 neighbor = gget(grid, r + d.r, c + d.c);
        if ('.' == neighbor)
            continue;
        u8 dmask = DIR_MASKS[di];
        u8 ndirs = PIPE_FROM_DIRS[neighbor];
        must_connect_dirs |= (dmask & ndirs);
        cant_connect_dirs |= (dmask & (~ndirs & LOWER4_MASK));
    }
    if (2 == __builtin_popcount(must_connect_dirs)) {
        return DIRS_TO_PIPE[must_connect_dirs];
    }

    if (2 == __builtin_popcount(cant_connect_dirs)) {
        return DIRS_TO_PIPE[~cant_connect_dirs & LOWER4_MASK];
    }
    return 0;
}

u8 calc_conns(const s8list grid, i16 r, i16 c) {
    if ('#' == gget(grid, r, c))
        return 0;
    u8 must_connect_dirs = 0;
    u8 cant_connect_dirs = 0;
    for (size di = 0; di < countof(DIRS); di++) {
        point d = DIRS[di];
        u8 neighbor = gget(grid, r + d.r, c + d.c);
        if ('.' == neighbor)
            continue;
        u8 dmask = DIR_MASKS[di];
        u8 ndirs = PIPE_FROM_DIRS[neighbor];
        must_connect_dirs |= (dmask & ndirs);
        cant_connect_dirs |= (dmask & (~ndirs & LOWER4_MASK));
    }
    if (2 == __builtin_popcount(must_connect_dirs)) {
        return must_connect_dirs * 0x11;
    }

    if (2 == __builtin_popcount(cant_connect_dirs)) {
        return (~cant_connect_dirs & LOWER4_MASK) * 0x11;
    }
    return (must_connect_dirs << 4) | ((~cant_connect_dirs) & LOWER4_MASK);
}

void place_tiles(s8list grid, pointlist unplaced, arena scratch) {
    pointlist remaining_unplaced = new_pointlist(unplaced.len, 0, &scratch);
    b32 more_updates = 1;
    while (more_updates) {
        more_updates = 0;
        for (size i = 0; i < unplaced.len; i++) {
            point candidate = unplaced.data[i];
            i16 r = candidate.r;
            i16 c = candidate.c;
            u8 conn = must_place(grid, r, c);
            if (conn) {
                more_updates = 1;
                grid.data[r].data[c] = conn;
                continue;
            }
            append_point(&remaining_unplaced, candidate);
        }
        pointlist temp = unplaced;
        unplaced = remaining_unplaced;
        remaining_unplaced = temp;
        remaining_unplaced.len = 0;
    }
}

s8list make_ggraph(s8list grid, arena *perm) {
    s8list ggraph = new_s8list(grid.len, 0, perm);
    for (size ridx = 0; ridx < grid.len; ridx++) {
        s8 g_row = grid.data[ridx];
        s8 gg_row = new_s8(g_row.len, 0, perm);
        for (size cidx = 0; cidx < g_row.len; cidx++) {
            append_u8(&gg_row, calc_conns(grid, ridx, cidx));
        }
        append_s8(&ggraph, gg_row);
    }
    return ggraph;
}

s8list make_seen(s8list grid, arena *perm) {
    s8list seen = new_s8list(grid.len, 0, perm);
    for (size r = 0; r < grid.len; r++) {
        s8 g_row = grid.data[r];
        s8 seen_row = new_s8(g_row.len, g_row.len, perm);
        append_s8(&seen, seen_row);
    }
    return seen;
}

void set_starts(s8list ggraph, size *start_row, size *start_col,
                u8 *start_dmask) {
    for (size ridx = 0; ridx < ggraph.len; ridx++) {
        s8 row = ggraph.data[ridx];
        for (size cidx = 0; cidx < row.len; cidx++) {
            u8 graph_val = row.data[cidx];
            u8 must_conns = get_must_conns(graph_val);
            if (is_determined(must_conns)) {
                *start_row = ridx;
                *start_col = cidx;
                for (size i = 0; i < countof(DIR_MASKS); i++) {
                    if (DIR_MASKS[i] & must_conns) {
                        *start_dmask = DIR_MASKS[i];
                        return;
                    }
                }
            }
        }
    }
    assert(0 && "Failed to find a start");
}

i64 calc_cost(const s8list grid) {
    i16 nrow = grid.len, ncol = grid.data[0].len;
    i64 cost = 0;
    for (i16 row = 0; row < nrow; row++) {
        for (i16 col = 0; col < ncol; col++) {
            i64 pos_factor = 1 + row + 1000 * col;
            u8 c = gget(grid, row, col);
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

b32 repair_ggraph(s8list *ggraph, size r, size c, arena scratch) {
    // printf("Starting with repair (%zu, %zu)\n", r, c);
    size nrows = ggraph->len, ncols = ggraph->data[0].len;
    size cap = nrows * ncols;
    pointlist queue = new_pointlist(cap, cap, &scratch);
    u8 *in_queue = new (&scratch, u8, cap);
    queue.data[0] = (point){.r = r, .c = c};
    in_queue[r * ncols + c] = 1;
    u32 count = 1;
    u32 head = 0, tail = count == cap ? 0 : count;
    b32 modified = 0;
    while (count) {
        size row = queue.data[head].r;
        size col = queue.data[head].c;
        head = head + 1 == cap ? 0 : head + 1;
        count--;
        in_queue[row * ncols + col] = 0;
        u8 curr_graph_val = ggraph->data[row].data[col];
        if (!curr_graph_val)
            continue;
        u8 must_conns = 0;
        u8 cant_conns = 0;
        for (size di = 0; di < countof(DIRS); di++) {
            point d = DIRS[di];
            u8 dmask = DIR_MASKS[di];
            // if (row + d.r < 0 || row + d.r >= nrows)
            //     continue;
            // if (col + d.c < 0 || col + d.c >= ncols)
            //     continue;
            u8 neighbor = gg_get(*ggraph, row + d.r, col + d.c);
            u8 neighbor_must_conns = get_must_conns(neighbor);
            u8 neighbor_can_conns = get_can_conns(neighbor);
            // cant_connect_dirs |= (dmask & (~ndirs & LOWER4_MASK));
            if (rev_dir_mask(dmask) & neighbor_must_conns) {
                must_conns |= dmask;
            }
            if (rev_dir_mask(dmask) & (~neighbor_can_conns & LOWER4_MASK)) {
                cant_conns |= dmask;
            }
        }
        u8 can_conns = ~cant_conns & LOWER4_MASK;
        if (must_conns != get_must_conns(curr_graph_val) ||
            can_conns != get_can_conns(curr_graph_val)) {
            printf("Repairing (%zu, %zu)\n", row, col);
            modified = 1;
            u8 new_graph_val = (must_conns << 4) | can_conns;
            ggraph->data[row].data[col] = new_graph_val;
            for (size di = 0; di < countof(DIRS); di++) {
                point d = DIRS[di];
                point p = {.r = row + d.r, .c = col + d.c};
                if (p.r < 0 || p.r >= nrows)
                    continue;
                if (p.c < 0 || p.c >= nrows)
                    continue;
                if (ggraph->data[p.r].data[p.c] == 0)
                    continue;
                if (!in_queue[p.r * ncols + p.c]) {
                    printf("enqueing (%hd, %hd)\n", p.r, p.c);
                    queue.data[tail] = p;
                    in_queue[p.r * ncols + p.c] = 1;
                    tail++;
                    tail = tail == cap ? 0 : tail;
                    count++;
                }
            }
        }
        // if (2 == __builtin_popcount(must_conns)) {
        //     u8 new_graph_val = must_conns * 0x11;
        //     if (curr_graph_val != new_graph_val) {
        //         ggraph->data[row].data[col] = new_graph_val;
        //         for (size di = 0; di < countof(DIRS); di++) {
        //             point d = DIRS[di];
        //             if (!in_queue[d.r * ncols + d.c]) {
        //                 queue.data[tail] = d;
        //                 in_queue[d.r * ncols + d.c] = 1;
        //                 tail++;
        //                 tail = tail == cap ? 0 : tail;
        //                 count++;
        //             }
        //         }
        //     }
        // } else if (2 == __builtin_popcount(cant_conns)) {
        //     u8 new_graph_val = (~cant_conns & LOWER4_MASK) * 0x11;
        //     if (curr_graph_val != new_graph_val) {
        //         ggraph->data[row].data[col] = new_graph_val;
        //         for (size di = 0; di < countof(DIRS); di++) {
        //             point d = DIRS[di];
        //             if (!in_queue[d.r * ncols + d.c]) {
        //                 queue.data[tail] = d;
        //                 in_queue[d.r * ncols + d.c] = 1;
        //                 tail++;
        //                 tail = tail == cap ? 0 : tail;
        //                 count++;
        //             }
        //         }
        //     }
        // }
    }
    return modified;
}

typedef struct tuple {
    u8 fdmask;
    size r, c;
    int nmconns;
} tuple;

int tuplecmp(const void *t1ptr, const void *t2ptr) {
    tuple t1 = *(tuple *)t1ptr;
    tuple t2 = *(tuple *)t2ptr;
    return (t1.nmconns < t2.nmconns) - (t1.nmconns > t2.nmconns);
}

b32 set_path(s8list *ggraph, size row, size col, u8 from_dmask, size nvisit,
             const size nnodes, b32 from_hard_path, s8list *seen,
             arena scratch) {
    // printf("Arrived at (%zu, %zu)\n", row, col);
    if (from_hard_path) {
        printf("On hard path (%zu, %zu)\n", row, col);
    }
    u8 already_visited = seen->data[row].data[col];
    if (already_visited) {
        if (nvisit < nnodes) {
            // printf("Failed at (%zu, %zu)\n", row, col);
            return 0;
        }
        // printf("Succeed at (%zu, %zu)\n", row, col);
        return 1;
    }
    seen->data[row].data[col] = 1;
    u8 graph_val = gg_get(*ggraph, row, col);
    assert(UINT8_MAX != graph_val);
    u8 must_conns = get_must_conns(graph_val);
    u8 can_conns = get_can_conns(graph_val);
    u8 next_must_dmask = must_conns & (~from_dmask & LOWER4_MASK);
    u8 next_can_dmask = can_conns & (~from_dmask & LOWER4_MASK);
    // print_bin8(must_conns);
    // print_bin8(can_conns);
    // print_bin8(next_must_dmask);
    // print_bin8(next_can_dmask);
    if (next_must_dmask) {
        point next_dir = DIRS[DMASK_TO_DIDX[next_must_dmask]];
        size next_r = row + next_dir.r;
        size next_c = col + next_dir.c;
        // printf("Traveling from (%zu, %zu) to (%zu, %zu)\n", row, col, next_r,
        // next_c);

        u8 next_dmask = rev_dir_mask(next_must_dmask);
        b32 succeeded = set_path(ggraph, next_r, next_c, next_dmask, nvisit + 1,
                                 nnodes, from_hard_path, seen, scratch);
        if (succeeded) {
            ggraph->data[row].data[col] |= (from_dmask | next_must_dmask) << 4;
        }
        seen->data[row].data[col] = 0;
        return succeeded;
    }

    b32 succeeded = 0;
    tuple to_visit[4] = {0};
    int to_visit_len = 0;
    for (size dmidx = 0; dmidx < countof(DIR_MASKS); dmidx++) {
        u8 dmask = DIR_MASKS[dmidx];
        u8 next_dmask = dmask & next_can_dmask;
        if (next_dmask) {
            point next_dir = DIRS[DMASK_TO_DIDX[next_dmask]];
            size next_r = row + next_dir.r;
            size next_c = col + next_dir.c;
            u8 neighbor = gg_get(*ggraph, next_r, next_c);
            u8 next_fdmask = rev_dir_mask(next_dmask);
            to_visit[to_visit_len++] =
                (tuple){.fdmask = next_fdmask,
                        .r = next_r,
                        .c = next_c,
                        .nmconns = get_must_conns(neighbor)};
        }
    }
    qsort(to_visit, to_visit_len, sizeof(tuple), tuplecmp);
    // printf("Traveling from (%zu, %zu) to (%zu, %zu)\n", row, col,
    // next_r, next_c);
    b32 on_hard_path = from_hard_path && to_visit_len < 2;
    for (int i = 0; i < to_visit_len; i++) {
        tuple t = to_visit[i];
        succeeded = set_path(ggraph, t.r, t.c, t.fdmask, nvisit + 1, nnodes,
                             on_hard_path, seen, scratch);
        if (succeeded) {
            ggraph->data[row].data[col] |= (from_dmask | rev_dir_mask(t.fdmask))
                                           << 4;
            break;
        } else {
            if (from_hard_path) {
                u8 new_can_conns = get_can_conns(gg_get(*ggraph, row, col)) &
                                   (~rev_dir_mask(t.fdmask) & LOWER4_MASK);
                u8 new_must_conns = get_must_conns(gg_get(*ggraph, row, col));
                if (2 == __builtin_popcount(new_can_conns)) {
                    new_must_conns = new_can_conns;
                }
                ggraph->data[row].data[col] =
                    (new_must_conns << 4) | new_can_conns;
                for (size di = 0; di < 4; di++) {
                    point d = DIRS[di];
                    point n = {.r = row + d.r, .c = col + d.c};
                    if (gg_get(*ggraph, n.r, n.c)) {
                        repair_ggraph(ggraph, n.r, n.c, scratch);
                    }
                }
                on_hard_path = 1;
                //         next_can_dmask &= (~rev_dir_mask(t.fdmask) &
                //         LOWER4_MASK);
                //     }
                //     if (1 == __builtin_popcount(next_can_dmask) &&
                //     from_hard_path) {
                //         u8 must_dmask = next_can_dmask;
                //         // next_can_dmask & (~rev_dir_mask(t.fdmask) &
                //         LOWER4_MASK); ggraph->data[row].data[col] |=
                //         (must_dmask) << 4; if (is_determined(
                //                 get_must_conns(ggraph->data[row].data[col])))
                //                 {
                //             ggraph->data[row].data[col] =
                //                 get_must_conns(ggraph->data[row].data[col]) *
                //                 0x11;
                //         }
                //         on_hard_path = 1;
                //         repair_ggraph(ggraph, row, col, scratch);
                //     }
                // }
            }
        }
    }

    seen->data[row].data[col] = 0;
    return succeeded;
}

s8list grid_from_ggraph(s8list ggraph, arena *perm) {
    size nrow = ggraph.len, ncol = ggraph.data[0].len;
    s8list final_grid = new_s8list(nrow, 0, perm);
    for (size row = 0; row < nrow; row++) {
        s8 gg_row = ggraph.data[row];
        s8 fg_row = new_s8(gg_row.len, 0, perm);
        for (size col = 0; col < ncol; col++) {
            u8 must_conns = get_must_conns(gg_row.data[col]);
            append_u8(&fg_row, DIRS_TO_PIPE[must_conns]);
        }
        append_s8(&final_grid, fg_row);
    }
    return final_grid;
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 512);
    arena scratch = arena_create(1024L * 512);
    timer t;
    s8 input = read_input(argc, argv, &perm);
    s8list grid = get_lines(input, &perm);
    // gprint(grid);
    timer_start(&t);
    size nrow = grid.len;
    size ncol = grid.data[0].len;
    pointlist unplaced = new_pointlist(nrow * ncol, 0, &perm);
    for (i16 row = 0; row < nrow; row++) {
        for (i16 col = 0; col < ncol; col++) {
            u8 c = gget(grid, row, col);
            if ('.' == c) {
                append_point(&unplaced, (point){.r = row, .c = col});
            }
        }
    }
    size nnodes = 0;

    for (i16 row = 0; row < nrow; row++) {
        for (i16 col = 0; col < ncol; col++) {
            u8 c = gget(grid, row, col);
            if ('#' != c)
                nnodes++;
        }
    }

    place_tiles(grid, unplaced, scratch);
    s8list ggraph = make_ggraph(grid, &perm);
    s8list seen = make_seen(grid, &perm);
    size start_row = -1, start_col = -1;
    u8 start_dmask = -1;
    set_starts(ggraph, &start_row, &start_col, &start_dmask);
    b32 to_repair = 1;
    while (to_repair) {
        to_repair = 0;
        for (size r = 0; r < nrow; r++) {
            for (size c = 0; c < ncol; c++) {
                u8 grid_char = gget(grid, r, c);
                if ('#' != grid_char) {
                    if (repair_ggraph(&ggraph, r, c, scratch)) {
                        to_repair = 1;
                    }
                }
            }
        }
    }
    printf("Starting at %zu, %zu, %d\n", start_row, start_col, start_dmask);
    b32 found_path = set_path(&ggraph, start_row, start_col, start_dmask, 0,
                              nnodes, 1, &seen, scratch);
    printf("Found path = %d\n", found_path);
    s8list final_grid = grid_from_ggraph(ggraph, &perm);
    i64 cost = calc_cost(final_grid);

    timer_end(&t);
    gprint(final_grid);

    printf("Cost is %lld\n", cost);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
