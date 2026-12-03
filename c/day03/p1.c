#include "../util.h"
#include "../timing.h"


u8 get_item(s8list grid, size r, size c) {
    size nrows = grid.len, ncols = grid.data[0].len;
    if (r < 0 || r >= nrows) return '.';
    if (c < 0 || r >= ncols) return '.';
    return grid.data[r].data[c];
}

i64 count_squares(s8list grid) {
    size nrows = grid.len, ncols = grid.data[0].len;
    i64 nsquares = 0;
    for (size r = 0; r < nrows; r++){
        for (size c = 0; c < ncols; c++) {
            u8 item = get_item(grid, r, c);
            if ('#' == item) {
                for(size offset = 1; offset + r < nrows && offset + c < ncols; offset++){
                    u8 lr_corner = get_item(grid, r + offset, c + offset);
                    if ('#' == lr_corner){
                        if('#' == get_item(grid, r, c + offset) && '#' == get_item(grid, r + offset, c)){
                            nsquares++;
                        }
                    }
                }
            }
        }
    }
    return nsquares;
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 40);
    s8 input = read_input(argc, argv, &perm);
    s8list  lines = get_lines(input, &perm);

    timer t; 
    timer_start(&t);

    i64 nsquares = count_squares(lines);

    timer_end(&t);
    timer_print(&t, "computer_time", "ns");
    printf("Number of squares: %lld\n", nsquares);
    return 0;
}
