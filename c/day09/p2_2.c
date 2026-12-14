#include "../timing.h"
#include "../util.h"
#include <stdio.h>
#include <stdlib.h>

#define NPIPES 7
#define NDIRS 4
#define UMASK 0b0001
#define RMASK 0b0010
#define DMASK 0b0100
#define LMASK 0b1000
//                          UP      R       D       L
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

void init_pipe_dir_mask() {
    for (int di = 0; di < NDIRS; di++) {
        u8 to_dmask = DIR_MASKS[di];
        u8 from_dmask = DIR_MASKS[(di + 2) % NDIRS];
        for (int pi1 = 0; pi1 < NPIPES; pi1++) {
            int pdm_idx = pi1;
            for (int pi2 = 0; pi2 < NPIPES; pi2++) {
                b32 p1_connects_to_dir = PIPE_TO_DIRS[pi1] & to_dmask ? 1 : 0;
                b32 p2_connects_from_dir =
                    PIPE_TO_DIRS[pi2] & from_dmask ? 1 : 0;
                b32 p2_in_dir_allow_p1 =
                    !(p1_connects_to_dir ^ p2_connects_from_dir);
                PIPE_DIR_MASK[di][pdm_idx] |= p2_in_dir_allow_p1 << pi2;
            }
        }
    }
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 128);
    arena scratch = arena_create(1024L * 128);
    timer t;
    s8 input = read_input(argc, argv, &perm);
    s8list grid = get_lines(input, &perm);
    timer_start(&t);
    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
