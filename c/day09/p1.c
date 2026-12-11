#include "../timing.h"
#include "../util.h"
#include <stdio.h>
#include <stdlib.h>

typedef struct {
    size r, c;
} point;

const point DIRS[4] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};
const s8 MUST_CONNECT[4] = {
    [0] = s8("F|7"), [1] = s8("-7J"), [2] = s8("|JL"), [3] = s8("-LF")};

const s8 CANT_CONNECT[4] = {
    [0] = s8("#-JL"), [1] = s8("#|LF"), [2] = s8("#-7F"), [3] = s8("#7|J")};

void gprint(const s8list grid) {
    for (size r = 0; r < grid.len; r++) {
        s8 row = grid.data[r];
        printf("%.*s\n", (int)row.len, row.data);
    }
    printf("\n");
}

b32 s8in(s8 s, u8 c) {
    for (size i = 0; i < s.len; i++) {
        if (c == s.data[i]) {
            return 1;
        }
    }
    return 0;
}

u8 gget(const s8list grid, size r, size c) {
    size nrow = grid.len, ncol = grid.data[0].len;
    if (r < 0 || r >= nrow)
        return '#';
    if (c < 0 || c >= ncol)
        return '#';
    return grid.data[r].data[c];
}

u8 must_place(const s8list grid, size r, size c) {
    u8 must_connect_bitmap = 0;
    u8 cant_connect_bitmap = 0;

    for (size di = 0; di < sizeof(DIRS) / sizeof(DIRS[0]); di++) {
        point d = DIRS[di];
        u8 neighbor = gget(grid, r + d.r, c + d.c);
        if (s8in(MUST_CONNECT[di], neighbor)) {
            must_connect_bitmap |= 1 << di;
        }
    }

    switch (must_connect_bitmap) {
    case 5:
        return '|';
    case 9:
        return 'J';
    case 10:
        return '-';
    case 3:
        return 'L';
    case 6:
        return 'F';
    case 12:
        return '7';
    }

    for (size di = 0; di < sizeof(DIRS) / sizeof(DIRS[0]); di++) {
        point d = DIRS[di];
        u8 neighbor = gget(grid, r + d.r, c + d.c);
        if (s8in(CANT_CONNECT[di], neighbor)) {
            cant_connect_bitmap |= 1 << di;
        }
    }

    switch (cant_connect_bitmap) {
    case 5:
        return '-';
    case 9:
        return 'F';
    case 10:
        return '|';
    case 3:
        return '7';
    case 6:
        return 'J';
    case 12:
        return 'L';
    }

    return 0;
}

void place_tiles(s8list *grid) {
    size nrow = grid->len, ncol = grid->data[0].len;
    b32 more_updates = 1;
    while (more_updates) {
        more_updates = 0;
        for (size r = 0; r < nrow; r++) {
            for (size c = 0; c < ncol; c++) {
                if ('.' == gget(*grid, r, c)) {
                    u8 conn = must_place(*grid, r, c);
                    if (conn) {
                        more_updates = 1;
                        grid->data[r].data[c] = conn;
                    }
                }
            }
        }
    }
}

i64 calc_cost(const s8list grid) {
    size nrow = grid.len, ncol = grid.data[0].len;
    i64 cost = 0;
    for (size row = 0; row < nrow; row++) {
        for (size col = 0; col < ncol; col++) {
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
    arena perm = arena_create(1024L * 40);
    timer t;
    s8 input = read_input(argc, argv, &perm);
    s8list grid = get_lines(input, &perm);
    gprint(grid);
    timer_start(&t);

    place_tiles(&grid);
    i64 cost = calc_cost(grid);

    timer_end(&t);
    gprint(grid);

    printf("Cost is %lld\n", cost);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
