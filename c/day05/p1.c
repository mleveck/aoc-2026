#include "../timing.h"
#include "../util.h"
#include <stdio.h>
#include <stdlib.h>

typedef i64(bfunc)(i64, i64list);

typedef struct {
    bfunc *f;
    i64list params;
} button;

typedef struct {
    button *data;
    size len;
} blist;

static inline blist new_blist(size cap, size len, arena *a) {
    blist l = {0};
    l.len = len;
    l.data = new(a, button, cap);
    return l;
}

static inline void append_b(blist *l, button b) { l->data[l->len++] = b; }

i64 bksp(i64 reg_val, i64list params) {
    assert(0 == params.len);
    return reg_val / 10;
}

i64 oct(i64 reg_val, i64list params) {
    assert(0 == params.len);
    char oct_buf[128] = {0};
    snprintf(oct_buf, sizeof(oct_buf), "%llo", reg_val);
    i64 res = atoll(oct_buf);
    return res;
}

i64 app(i64 reg_val, i64list params) {
    assert(1 == params.len);
    return reg_val * 10 + params.data[0];
}

i64 divide(i64 reg_val, i64list params) {
    assert(1 == params.len);
    return reg_val / params.data[0];
}

i64 mult(i64 reg_val, i64list params) {
    assert(1 == params.len);
    return reg_val * params.data[0];
}

i64 replace(i64 reg_val, i64list params) {
    assert(2 == params.len);
    i64 target = params.data[0];
    i64 replacement = params.data[1];
    i64 coeff = 1;
    i64 res = 0;
    while (reg_val) {
        i64 lsd = reg_val % 10;
        if (target == lsd)
            lsd = replacement;
        res += lsd * coeff;
        coeff *= 10;
        reg_val /= 10;
    }
    if (target == reg_val)
        res = replacement;
    return res;
}

i64 eval_prog(blist prog) {
    i64 reg_val = 0;
    for (size i = 0; i < prog.len; i++) {
        button b = prog.data[i];
        reg_val = b.f(reg_val, b.params);
    }
    return reg_val;
}

button compile_btok(s8 btok, arena *perm, arena scratch) {
    button b = {0};
    if (s8equals(s8("bksp"), btok)) {
        b.f = bksp;
        return b;
    }
    if (s8equals(s8("oct"), btok)) {
        b.f = oct;
        return b;
    }
    if (1 == btok.len) {
        b.f = app;
        b.params = new_i64list(1, 1, perm);
        b.params.data[0] = to_long(btok, scratch);
        return b;
    }
    if ('/' == btok.data[0]) {
        b.f = divide;
        b.params = new_i64list(1, 1, perm);
        b.params.data[0] = to_long(slice(btok, 1, btok.len), scratch);
        return b;
    }
    if ('*' == btok.data[0]) {
        b.f = mult;
        b.params = new_i64list(1, 1, perm);
        b.params.data[0] = to_long(slice(btok, 1, btok.len), scratch);
        return b;
    }
    // We assume we're at A->B
    b.f = replace;
    b.params = new_i64list(2, 2, perm);
    b.params.data[0] = to_long(slice(btok, 0, 1), scratch);
    b.params.data[1] = to_long(slice(btok, btok.len - 1, btok.len), scratch);

    return b;
}

blist parse_src(s8 src, arena *perm, arena scratch) {
    blist bl = new_blist(10, 0, perm);
    s8list btoks = splitws(src, &scratch);
    for (size i = 0; i < btoks.len; i++) {
        s8 *btok = &btoks.data[i];
        btok->data++;              // strip [
        btok->len = btok->len - 2; // strip ]
    }
    for (size i = 0; i < btoks.len; i++) {
        s8 btok = btoks.data[i];
        button b = compile_btok(btok, perm, scratch);
        append_b(&bl, b);
    }
    return bl;
}

void test_progs(blist buttons, blist prog, size prog_size, i64list *results) {
    if (prog.len == prog_size) {
        i64 res = eval_prog(prog);
        append_i64(results, res);
        return;
    }

    for (size j = 0; j < buttons.len; j++) {
        button b = buttons.data[j];
        append_b(&prog, b);
        test_progs(buttons, prog, prog_size, results);
        prog.len--;
    }
    return;
}

i64list dedupe(i64list l, arena *perm) {
    i64list deduped = new_i64list(l.len, 0, perm);
    qsort(l.data, l.len, sizeof(i64), i64cmp);
    append_i64(&deduped, l.data[0]);
    for (int i = 1; i < l.len; i++) {
        i64 n = l.data[i];
        if (n != l.data[i - 1]) {
            append_i64(&deduped, n);
        }
    }
    return deduped;
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 40);
    arena scratch = arena_create(1024L * 4);
    s8 input = read_input(argc, argv, &perm);
    s8 src = get_lines(input, &perm).data[0];
    timer t;
    timer_start(&t);

    blist buttons = parse_src(src, &perm, scratch);
    i64list results = new_i64list(1 + buttons.len + buttons.len * buttons.len +
                                      buttons.len * buttons.len * buttons.len,
                                  0, &perm);

    for (size i = 0; i < 4; i++) {
        blist prog = new_blist(3, 0, &perm);
        test_progs(buttons, prog, i, &results);
    }

    i64list deduped = dedupe(results, &perm);

    printf("Answer: %lld\n", sum(deduped));

    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
