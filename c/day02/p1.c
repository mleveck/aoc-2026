#include "../util.h"
#include "../timing.h"

const i32 COLOR_MAP[256][256] = {
    ['r'] = {['r'] = 6, ['o'] = 1, ['y'] = 2, ['g'] = 3, ['b'] = 4, ['v'] = 5},
    ['o'] = {['r'] = 5, ['o'] = 6, ['y'] = 1, ['g'] = 2, ['b'] = 3, ['v'] = 4},
    ['y'] = {['r'] = 4, ['o'] = 5, ['y'] = 6, ['g'] = 1, ['b'] = 2, ['v'] = 3},
    ['g'] = {['r'] = 3, ['o'] = 4, ['y'] = 5, ['g'] = 6, ['b'] = 1, ['v'] = 2},
    ['b'] = {['r'] = 2, ['o'] = 3, ['y'] = 4, ['g'] = 5, ['b'] = 6, ['v'] = 1},
    ['v'] = {['r'] = 1, ['o'] = 2, ['y'] = 3, ['g'] = 4, ['b'] = 5, ['v'] = 6},
};
int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 4);
    s8 prog = read_input(argc, argv, &perm);
    prog.len--; // chop \n

    timer t; 
    timer_start(&t);

    i64 dist = 0;
    i64 pos = 'r';
    for (size i = 0; i < prog.len; i++) {
        u8 inst = prog.data[i];
        dist += COLOR_MAP[pos][inst];
        pos = inst;
    }

    timer_end(&t);
    printf("Distance traveled: %lld\n", dist);
    timer_print(&t, "computer_time", "ns");
    return 0;
}
