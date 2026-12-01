#include "../util.h"
#include <assert.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>

i32list parse_input(s8list lines, arena *perm, arena scratch) {
    i32list ids = new_i32list(lines.len, 0, perm);
    for (int i = 0; i < lines.len; i++) {
        s8 num_str = lines.data[i];
        append_i32(&ids, to_long(num_str, scratch));
    }
    return ids;
}

i32list get_counts(i32list ids, arena *perm) {
    i32list counts = new_i32list(1000, 1000, perm);
    for (size i = 0; i < ids.len; i++) {
        counts.data[ids.data[i]]++;
    }
    return counts;
}

i32list least3(i32list counts, arena *perm) {
    i32list _least3 = new_i32list(3, 3, perm);
    i32list _least3_counts = new_i32list(3, 3, perm);
    _least3_counts.data[0] = INT32_MAX;
    _least3_counts.data[1] = INT32_MAX;
    _least3_counts.data[2] = INT32_MAX;
    for (int i = 0; i < 1000; i++) {
        if (counts.data[i] > 0) {
            for (int j = 0; j < 3; j++) {
                if (counts.data[i] < _least3_counts.data[j]) {
                    // shift lower counts down
                    for (int k = 2; k > j; k--) {
                        _least3.data[k] = _least3.data[k - 1];
                        _least3_counts.data[k] = _least3_counts.data[k - 1];
                    }
                    _least3.data[j] = i;
                    _least3_counts.data[j] = counts.data[i];
                    break;
                }
            }
        }
    }
    return _least3;
}

int main(int argc, char **argv) {
    arena scratch = arena_create(1024 * 4);
    arena perm = arena_create(1024L * 80);
    s8 input_text = read_input(argc, argv, &perm);
    s8list lines = get_lines(input_text, &perm);
    i32list ids = parse_input(lines, &perm, scratch);
    i32list counts = get_counts(ids, &perm);
    printf("answer: %d\n", prodi32(least3(counts, &perm)));
    return 0;
}
