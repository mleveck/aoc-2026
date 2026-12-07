#include "../timing.h"
#include "../util.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <z3.h>

#ifdef DEBUG
#define ID1X 11
#define ID1Y 20
#define ID2X 10
#define ID2Y 22
#define ID3X 12
#define ID3Y 20
#define TARGET_LIGHT_ID 7
#endif

#ifndef DEBUG
#define ID1X 47
#define ID1Y 30
#define ID2X 29
#define ID2Y 59
#define ID3X 56
#define ID3Y 35
#define TARGET_LIGHT_ID 2026

#endif
typedef struct {
    i64 depth;
    i64 id;
} lsearch_pair;

typedef struct {
    size cap;
    size len;
    size head;
    size tail;
    lsearch_pair *data;
} lsqueue;

static inline lsqueue new_lsqueue(size cap, arena *a) {
    lsqueue q;
    q.len = 0;
    q.head = 0;
    q.tail = 0;
    q.cap = cap;
    q.data = new(a, lsearch_pair, cap);
    return q;
}

static inline lsearch_pair lspopleft(lsqueue *q) {
    assert(q->len > 0);
    lsearch_pair ret = q->data[q->head % q->cap];
    q->len--;
    q->head++;
    return ret;
}

static inline void lspushq(lsqueue *q, lsearch_pair el) {
    assert(q->len < q->cap);
    q->len++;
    q->data[q->tail % q->cap] = el;
    q->tail++;
}

void lsqueue_reset(lsqueue *q) {
    q->len = 0;
    q->head = 0;
    q->tail = 0;
}

void seen_reset(s8 *seen) {
    for (size i = 0; i < seen->len; i++) {
        seen->data[i] = 0;
    }
}

i64ll parse_input(s8list lines, arena *perm, arena scratch) {
    i64ll conn_map = new_i64ll(10000, 10000, perm);
    for (size i = 0; i < conn_map.len; i++) {
        i64list nlist = new_i64list(4, 0, perm);
        conn_map.data[i] = nlist;
    }

    for (size i = 0; i < lines.len; i++) {
        s8 line = lines.data[i];
        s8list ltoks = split(line, '-', &scratch);
        assert(2 == ltoks.len);
        s8 key_tok = ltoks.data[0];
        s8list ntoks = split(ltoks.data[1], ',', &scratch);
        assert(0 < ntoks.len && 5 > ntoks.len);
        i64 key = to_long(key_tok, scratch);
        for (size j = 0; j < ntoks.len; j++) {
            s8 ntok = ntoks.data[j];
            i64 neighbor = to_long(ntok, scratch);
            append_i64(&conn_map.data[key], neighbor);
            append_i64(&conn_map.data[neighbor], key);
        }
    }
    return conn_map;
}

i64 find_min_dist(const i64ll conn_map, lsqueue q, i64 target_id, s8 seen) {
    while (q.len) {
        lsearch_pair p = lspopleft(&q);
        if (seen.data[p.id])
            continue;
        if (target_id == p.id)
            return p.depth;
        seen.data[p.id] = 1;
        i64list neighbors = conn_map.data[p.id];
        for (size i = 0; i < neighbors.len; i++) {
            i64 neighbor = neighbors.data[i];
            lspushq(&q, (lsearch_pair){.depth = p.depth + 1, neighbor});
        }
    }
    assert(0 && "UNREACHABLE");
    return -1;
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 800);
    arena scratch = arena_create(1024L * 800);
    s8 input = read_input(argc, argv, &perm);
    s8list lines = get_lines(input, &perm);
    timer t;
    timer_start(&t);

    i64ll conn_map = parse_input(lines, &perm, scratch);
    i64list corner_ids = new_i64list(4, 0, &perm);
    for (int i = 0; i < conn_map.len; i++) {
        if (2 == conn_map.data[i].len) {
            append_i64(&corner_ids, i);
        }
    }
    s8 seen = new_s8(conn_map.len, conn_map.len, &perm);
    lsqueue q = new_lsqueue(1000, &perm);

    Z3_config cfg = Z3_mk_config();
    Z3_context ctx = Z3_mk_context(cfg);
    Z3_del_config(cfg);
    Z3_solver s = Z3_mk_solver(ctx);
    Z3_solver_inc_ref(ctx, s);

    Z3_sort int_sort = Z3_mk_int_sort(ctx);
    Z3_ast *xvars = calloc(8, sizeof(Z3_ast));
    Z3_ast *yvars = calloc(8, sizeof(Z3_ast));

    xvars[0] = Z3_mk_int(ctx, ID1X, int_sort);
    yvars[0] = Z3_mk_int(ctx, ID1Y, int_sort);
    xvars[1] = Z3_mk_int(ctx, ID2X, int_sort);
    yvars[1] = Z3_mk_int(ctx, ID2Y, int_sort);
    xvars[2] = Z3_mk_int(ctx, ID3X, int_sort);
    yvars[2] = Z3_mk_int(ctx, ID3Y, int_sort);

    for (size i = 0; i < corner_ids.len; i++) {
        Z3_symbol corner_id_x_sym = Z3_mk_int_symbol(ctx, (int)i);
        Z3_symbol corner_id_y_sym = Z3_mk_int_symbol(ctx, (int)i+9);
        xvars[i + 3] = Z3_mk_const(ctx, corner_id_x_sym, int_sort);
        yvars[i + 3] = Z3_mk_const(ctx, corner_id_y_sym, int_sort);
    }
    Z3_symbol targ_id_x_sym = Z3_mk_int_symbol(ctx, 1000);
    Z3_symbol targ_id_y_sym = Z3_mk_int_symbol(ctx, 2000);
    xvars[7] = Z3_mk_const(ctx, targ_id_x_sym, int_sort);
    yvars[7] = Z3_mk_const(ctx, targ_id_y_sym, int_sort);

    int light_ids[8] = {1, 2, 3};
    for (int i = 3; i < 7; i++) {
        light_ids[i] = corner_ids.data[i - 3];
    }
    light_ids[7] = TARGET_LIGHT_ID;

    for (size i = 0; i < 7; i++) {
        int src_id = light_ids[i];
        Z3_ast src_x = xvars[i];
        Z3_ast src_y = yvars[i];
        for (size j = i + 1; j < 8; j++) {
            i64 targ_id = light_ids[j];
            seen_reset(&seen);
            lsqueue_reset(&q);
            lsearch_pair init_pair = {.depth = 0, .id = src_id};
            lspushq(&q, init_pair);
            i64 min_dist = find_min_dist(conn_map, q, targ_id, seen);
            Z3_ast dist = Z3_mk_int(ctx, min_dist, int_sort);
            Z3_ast targ_x = xvars[j];
            Z3_ast targ_y = yvars[j];

            Z3_ast xs[2] = {targ_x, src_x};
            Z3_ast ys[2] = {targ_y, src_y};
            Z3_ast dx = Z3_mk_sub(ctx, 2, xs);
            Z3_ast dy = Z3_mk_sub(ctx, 2, ys);
            Z3_ast abs_dx = Z3_mk_abs(ctx, dx);
            Z3_ast abs_dy = Z3_mk_abs(ctx, dy);
            Z3_ast abs_diffs[2] = {abs_dx, abs_dy};
            Z3_ast sum_abs_dx_dy = Z3_mk_add(ctx, 2, abs_diffs);
            Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, sum_abs_dx_dy, dist));
        }
    }

    while (Z3_solver_check(ctx, s) == Z3_L_TRUE) {
        Z3_model m = Z3_solver_get_model(ctx, s);
        Z3_model_inc_ref(ctx, m);

        Z3_ast targ_x_val;
        Z3_ast targ_y_val;
        if (Z3_model_eval(ctx, m, xvars[7], true, &targ_x_val)) {
            int targ_x_result;
            Z3_get_numeral_int(ctx, targ_x_val, &targ_x_result);
            printf("Solution: targ_x = %d\n", targ_x_result);
        }
        if (Z3_model_eval(ctx, m, yvars[7], true, &targ_y_val)) {
            int targ_y_result;
            Z3_get_numeral_int(ctx, targ_y_val, &targ_y_result);
            printf("Solution: targ_y = %d\n", targ_y_result);
        }
        Z3_ast neq[2] = {
            Z3_mk_not(ctx, Z3_mk_eq(ctx, xvars[7], targ_x_val)),
            Z3_mk_not(ctx, Z3_mk_eq(ctx, yvars[7], targ_y_val))};
        Z3_solver_assert(ctx, s, Z3_mk_or(ctx, 2, neq));

        Z3_model_dec_ref(ctx, m);
    }

    Z3_solver_dec_ref(ctx, s);
    Z3_del_context(ctx);

    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
