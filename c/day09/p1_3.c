#include "../timing.h"
#include "../util.h"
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
const u8 PIPE_TO_DIRS[128] = {['|'] = 0b1010, ['-'] = 0b0101, ['7'] = 0b0011,
                              ['J'] = 0b1001, ['F'] = 0b0110, ['L'] = 0b1100};
const u8 PIPE_FROM_DIRS[128] = {
    ['|'] = 0b1010, ['-'] = 0b0101, ['7'] = 0b1100, ['J'] = 0b0110,
    ['F'] = 0b1001, ['L'] = 0b0011, ['#'] = 0b0000};
const u8 DIRS_TO_PIPE[16] = {[0b1010] = '|', [0b0101] = '-', [0b0011] = '7',
                             [0b1001] = 'J', [0b0110] = 'F', [0b1100] = 'L'};

void gprint(const s8list grid) {
    for (size r = 0; r < grid.len; r++) {
        s8 row = grid.data[r];
        printf("%.*s\n", (int)row.len, row.data);
    }
    printf("\n");
}

static inline u8 gget(const s8list grid, size r, size c) {
    size nrow = grid.len, ncol = grid.data[0].len;
    if (r < 0 || r >= nrow)
        return '#';
    if (c < 0 || c >= ncol)
        return '#';
    return grid.data[r].data[c];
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

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 128);
    arena scratch = arena_create(1024L * 128);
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

    place_tiles(grid, unplaced, scratch);
    i64 cost = calc_cost(grid);

    timer_end(&t);
    // gprint(grid);

    printf("Cost is %lld\n", cost);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
