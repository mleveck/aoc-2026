#include "../timing.h"
#include "../util.h"
#include <stdio.h>
#include <stdlib.h>

void extend_s8(s8 *s1, s8 s2) {
    for(size i = 0; i < s2.len; i ++){
        append_u8(s1, s2.data[i]);
    }
}

s8 get_seed(s8 line0, arena scratch){
    return splitws(line0, &scratch).data[1];
}

i64 get_start(s8 line1, arena scratch) {
    return to_long(splitws(line1, &scratch).data[2], scratch);
}

i64 get_pw_len(s8 line2, arena scratch) {
    return to_long(splitws(line2, &scratch).data[2], scratch);
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 160);
    arena scratch = arena_create(1024L * 4);
    s8 input = read_input(argc, argv, &perm);
    s8list lines = get_lines(input, &perm);
    timer t;
    timer_start(&t);

    s8 seed = get_seed(lines.data[0], scratch);
    i64 pw_start = get_start(lines.data[1], scratch);
    i64 pw_len = get_pw_len(lines.data[2], scratch);

    s8 pw_stream = new_s8(1024, 0, &perm);
    extend_s8(&pw_stream, seed);
    for(size step = 1, idx = 0; pw_stream.len < (pw_start -1) + pw_len; step++, idx++){
        s8 substr = slice(pw_stream, idx, idx + step);
        for (size j = substr.len - 1; j >= 0; j--) {
            u8 c = substr.data[j];
            append_u8(&pw_stream, c);
        }
    }
    printf("Password is %.*s\n", (int)pw_len, pw_stream.data + (pw_start - 1));

    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
