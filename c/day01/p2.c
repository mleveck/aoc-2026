#include "../util.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


static i64 counts[1000] = {0};

int countcmp (const void *n1_ptr, const void *n2_ptr) {
    i64 n1 = *(i64*)n1_ptr;
    i64 n2 = *(i64*)n2_ptr;
    if (counts[n1] == counts[n2]) return 0;
    return counts[n1] < counts[n2] ? -1 : 1; //reverse sort
}

i64list parse_input(s8list lines, arena *perm, arena scratch) {
    i64list ids = new_i64list(lines.len, 0, perm);
    for (int i = 0; i < lines.len; i++) {
        s8 num_str = lines.data[i];
        append_i64(&ids, to_long(num_str, scratch));
    }
    return ids;
}

void least_common(i64list ids){
    for (size i = 0; i < ids.len; i++) {
        counts[ids.data[i]]++;
    }
    qsort(ids.data, ids.len, sizeof(i64), countcmp);
}

i64list dedupe(i64list ids, arena* perm) {
    i64list unique_ids = new_i64list(ids.len, 0, perm);
    append_i64(&unique_ids, ids.data[0]);
    for(size i = 1; i < ids.len; i++){
        i64 prev = ids.data[i -1];
        i64 curr = ids.data[i];
        if (curr != prev) {
            append_i64(&unique_ids, curr);
        }
    }
    return unique_ids;
}

int main(int argc, char **argv) {
    arena scratch = arena_create(1024 * 4);
    arena perm = arena_create(1024L * 80);
    s8 input_text = read_input(argc, argv, &perm);
    s8list lines = get_lines(input_text, &perm);

    i64list ids = parse_input(lines, &perm, scratch);
    least_common(ids);
    i64list unique_ids = dedupe(ids, &perm);
    i64list top3 = slice_i64l(unique_ids, 0, 3);
    printf("answer: %lld\n", product(top3));
    return 0;
}
