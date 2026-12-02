#include "../util.h"

int main(int argc, char **argv) {
    arena scratch = arena_create(1024 * 4);
    arena perm = arena_create(1024L * 80);
    s8 input_text = read_input(argc, argv, &perm);
    s8list lines = get_lines(input_text, &perm);
    return 0;
}
