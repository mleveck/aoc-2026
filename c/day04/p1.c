#include "../util.h"
#include "../timing.h"

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 40);
    s8 input = read_input(argc, argv, &perm);
    s8list  lines = get_lines(input, &perm);

    timer t; 
    timer_start(&t);


    timer_end(&t);
    timer_print(&t, "computer_time", "ns");
    return 0;
}
