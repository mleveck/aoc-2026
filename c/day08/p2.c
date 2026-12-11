#include "../timing.h"
#include "../util.h"

const i64 BIG_CONST = 100000000000000LL;
typedef struct {
    i64 start, end;
} range;

typedef struct {
    range *data;
    size len;
} rangelist;

static inline rangelist new_rangelist(size cap, size len, arena *a) {
    rangelist l = {0};
    l.len = len;
    l.data = new(a, range, cap);
    return l;
}

static inline void append_range(rangelist *l, range r) {
    l->data[l->len++] = r;
}

b32 in_range(range r, i64 idx) { return idx >= r.start && idx < r.end; }

b32 lt_range(range r, i64 idx) { return idx < r.start; }

b32 gt_range(range r, i64 idx) { return idx >= r.end; }

s8 get_seed(s8 line0, arena scratch) {
    return splitws(line0, &scratch).data[1];
}

i64 get_start(s8 line1, arena scratch) {
    return to_long(splitws(line1, &scratch).data[2], scratch);
}

i64 get_pw_len(s8 line2, arena scratch) {
    return to_long(splitws(line2, &scratch).data[2], scratch);
}

size find_range(i64 tidx, rangelist rl) {
    i64 l = 0, r = rl.len;
    while (l < r) {
        i64 m = (r - l) / 2 + l;
        if (gt_range(rl.data[m], tidx)) {
            l = m + 1;
        } else {
            r = m;
        }
    }

    if (l < 0 || l >= rl.len || !in_range(rl.data[l], tidx)) {
        printf("Failed to find range for idx: %lld\n", tidx);
    }

    return l;
}

u8 get_origin_char(i64 tidx, s8 seed, rangelist from, rangelist to) {
    while (tidx >= seed.len) {
        size r_idx = find_range(tidx, to);
        range to_range = to.data[r_idx];
        range from_range = from.data[r_idx];
        i64 offset = tidx - to_range.start;
        // char idx is reversed in from range
        tidx = from_range.end - 1 - offset;
    }
    assert(tidx > -1);
    return seed.data[tidx];
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 1024L * 512);
    arena scratch = arena_create(1024L * 4);
    s8 input = read_input(argc, argv, &perm);
    s8list lines = get_lines(input, &perm);
    timer t;
    timer_start(&t);

    // parse input
    s8 seed = get_seed(lines.data[0], scratch);
    i64 pw_start = get_start(lines.data[1], scratch);
    i64 pw_len = get_pw_len(lines.data[2], scratch);
    const i64 pw_start_idx = pw_start - 1 + BIG_CONST;

    // figure out how many steps needed for allocation
    // could use math but nah
    i64 steps_needed = 1;
    for (i64 pws_len = seed.len; pws_len < pw_start_idx + pw_len;
         pws_len += steps_needed, ++steps_needed)
        ;

    // gen range lists
    rangelist from = new_rangelist(steps_needed, 0, &perm);
    rangelist to = new_rangelist(steps_needed, 0, &perm);
    for (i64 idx = 0, step = 1, pws_len = seed.len; step <= steps_needed;
         idx++, pws_len += step, step++) {
        range f = {.start = idx, .end = idx + step};
        range t = {.start = pws_len, .end = pws_len + step};
        append_range(&from, f);
        append_range(&to, t);
    }

    // gen pw
    s8 pw = new_s8(pw_len, 0, &perm);
    for (size pw_idx = pw_start_idx; pw_idx < pw_start_idx + pw_len; pw_idx++) {
        u8 c = get_origin_char(pw_idx, seed, from, to);
        append_u8(&pw, c);
    }
    printf("Password is: %.*s\n", (int)pw.len, pw.data);

    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
