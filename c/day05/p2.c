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
    char oct_buf[22] = {0};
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
    if (target == reg_val){
        res = replacement;
        return res;
    }
    while (reg_val) {
        i64 lsd = reg_val % 10;
        if (target == lsd)
            lsd = replacement;
        res += lsd * coeff;
        coeff *= 10;
        reg_val /= 10;
    }
    return res;
}

static inline i64 eval_button(button b, i64 reg_val) {
    return b.f(reg_val, b.params);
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

void dfs(i64 reg_val, blist buttons, i64list *results) {
    if (results->data[reg_val])
        return;
    results->data[reg_val] = 1;
    for (size i = 0; i < buttons.len; i++) {
        button b = buttons.data[i];
        i64 res = eval_button(b, reg_val);
        if (res < 10000 && res >=0) // >= 0 check in case I accidentally overflow the i64 in oct
            dfs(res, buttons, results);
    }
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 320);
    arena scratch = arena_create(1024L * 16);
    s8 input = read_input(argc, argv, &perm);
    s8 src = get_lines(input, &perm).data[0];
    timer t;
    timer_start(&t);

    blist buttons = parse_src(src, &perm, scratch);
    i64list results = new_i64list(10000, 10000, &perm);

    dfs(0, buttons, &results);

    i64 res_sum = 0;
    for (size i = 0; i < results.len; i++) {
        if (results.data[i])
            res_sum += i;
    }
    printf("Answer: %lld\n", res_sum);

    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
