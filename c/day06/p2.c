#include "../timing.h"
#include "../util.h"
#include <assert.h>
#include <stdio.h>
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
    s8 seen = new_s8(conn_map.len, conn_map.len, &perm);
    lsqueue q = new_lsqueue(1000, &perm);
    i64 src_id_dist_map[4] = {0};
    for (size source_id = 1; source_id < 4; source_id++) {
        seen_reset(&seen);
        lsqueue_reset(&q);
        lsearch_pair init_pair = {.depth = 0, .id = source_id};
        lspushq(&q, init_pair);
        i64 min_dist = find_min_dist(conn_map, q, TARGET_LIGHT_ID, seen);
        src_id_dist_map[source_id] = min_dist;
    }

    for (i64 source_id = 1; source_id < 4; source_id++) {
        printf("Manhattan distance from %lld to %lld = %lld\n", source_id,
               (i64)TARGET_LIGHT_ID, src_id_dist_map[source_id]);
    }

    i64 corner_ids[4] = {0};
    i64 id1tocorner_dist[4] = {0};
    i64 id2tocorner_dist[4] = {0};
    i64 id3tocorner_dist[4] = {0};
    i64 targtocorner_dist[4] = {0};
    size cid_idx = 0;
    for(size i = 0; i < conn_map.len; i++ ){
        if (2 == conn_map.data[i].len) {
            corner_ids[cid_idx] = i;
            cid_idx++;
        }
    }

    for (size i = 0; i < 4; i++) {
        i64 corner_id = corner_ids[i]; 
        seen_reset(&seen);
        lsqueue_reset(&q);
        lsearch_pair init_pair = {.depth = 0, .id = corner_id};
        lspushq(&q, init_pair);
        i64 min_dist = find_min_dist(conn_map, q, TARGET_LIGHT_ID, seen);
        targtocorner_dist[i] = min_dist;
    }

    for (size i = 0; i < 4; i++) {
        i64 corner_id = corner_ids[i]; 
        seen_reset(&seen);
        lsqueue_reset(&q);
        lsearch_pair init_pair = {.depth = 0, .id = corner_id};
        lspushq(&q, init_pair);
        i64 min_dist = find_min_dist(conn_map, q, 1, seen);
        id1tocorner_dist[i] = min_dist;
    }

    for (size i = 0; i < 4; i++) {
        i64 corner_id = corner_ids[i]; 
        seen_reset(&seen);
        lsqueue_reset(&q);
        lsearch_pair init_pair = {.depth = 0, .id = corner_id};
        lspushq(&q, init_pair);
        i64 min_dist = find_min_dist(conn_map, q, 2, seen);
        id2tocorner_dist[i] = min_dist;
    }

    for (size i = 0; i < 4; i++) {
        i64 corner_id = corner_ids[i]; 
        seen_reset(&seen);
        lsqueue_reset(&q);
        lsearch_pair init_pair = {.depth = 0, .id = corner_id};
        lspushq(&q, init_pair);
        i64 min_dist = find_min_dist(conn_map, q, 3, seen);
        id3tocorner_dist[i] = min_dist;
    }

    for (size i  = 0; i < 4; i++) {
        printf("corner id = %lld\n", corner_ids[i]);
    }

    Z3_config cfg = Z3_mk_config();
    Z3_context ctx = Z3_mk_context(cfg);
    Z3_del_config(cfg);
    Z3_solver s = Z3_mk_solver(ctx);
    Z3_solver_inc_ref(ctx, s);

    Z3_sort int_sort = Z3_mk_int_sort(ctx);
    Z3_symbol targ_x_sym = Z3_mk_string_symbol(ctx, "targ_x");
    Z3_ast targ_x = Z3_mk_const(ctx, targ_x_sym, int_sort);

    Z3_symbol targ_y_sym = Z3_mk_string_symbol(ctx, "targ_y");
    Z3_ast targ_y = Z3_mk_const(ctx, targ_y_sym, int_sort);

    Z3_ast id1x = Z3_mk_int(ctx, ID1X, int_sort);
    Z3_ast id1y = Z3_mk_int(ctx, ID1Y, int_sort);
    Z3_ast id2x = Z3_mk_int(ctx, ID2X, int_sort);
    Z3_ast id2y = Z3_mk_int(ctx, ID2Y, int_sort);
    Z3_ast id3x = Z3_mk_int(ctx, ID3X, int_sort);
    Z3_ast id3y = Z3_mk_int(ctx, ID3Y, int_sort);

    Z3_ast source_x_coords_z3[4] = {0, id1x, id2x, id3x};
    Z3_ast source_y_coords_z3[4] = {0, id1y, id2y, id3y};

    for (size src_id = 1; src_id < 4L; src_id++) {
        Z3_ast src_x = source_x_coords_z3[src_id];
        Z3_ast src_y = source_y_coords_z3[src_id];
        Z3_ast dist = Z3_mk_int(ctx, src_id_dist_map[src_id], int_sort);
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

    for(int i = 0; i < 1; i++) {
        // char xbuf[6] = {0};
        // char ybuf[6] = {0};
        // snprintf(xbuf, sizeof(xbuf), "cx%d", i);
        // snprintf(xbuf, sizeof(ybuf), "cy%d", i);
        // Z3_symbol cx_sym = Z3_mk_string_symbol(ctx, xbuf);
        // Z3_symbol cy_sym = Z3_mk_string_symbol(ctx, ybuf);
        // Z3_ast cx = Z3_mk_const(ctx, cx_sym, int_sort);
        // Z3_ast cy= Z3_mk_const(ctx, cy_sym, int_sort);
        //
        // Z3_ast cid1xs[2] = {cx, id1x};
        // Z3_ast cid1ys[2] = {cy, id1y};
        // Z3_ast cid1_dist = Z3_mk_int(ctx, id1tocorner_dist[i], int_sort);
        // Z3_ast cid1_dx = Z3_mk_sub(ctx, 2, cid1xs);
        // Z3_ast cid1_dy = Z3_mk_sub(ctx, 2, cid1ys);
        // Z3_ast cid1_abs_dx = Z3_mk_abs(ctx, cid1_dx);
        // Z3_ast cid1_abs_dy = Z3_mk_abs(ctx, cid1_dy);
        // Z3_ast cid1_abs_diffs[2] = {cid1_abs_dx, cid1_abs_dy};
        // Z3_ast cid1_sum_abs_dx_dy = Z3_mk_add(ctx, 2, cid1_abs_diffs);
        // Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, cid1_sum_abs_dx_dy, cid1_dist));
        //
        // Z3_ast cid2xs[2] = {cx, id2x};
        // Z3_ast cid2ys[2] = {cy, id2y};
        // Z3_ast cid2_dist = Z3_mk_int(ctx, id2tocorner_dist[i], int_sort);
        // Z3_ast cid2_dx = Z3_mk_sub(ctx, 2, cid2xs);
        // Z3_ast cid2_dy = Z3_mk_sub(ctx, 2, cid2ys);
        // Z3_ast cid2_abs_dx = Z3_mk_abs(ctx, cid2_dx);
        // Z3_ast cid2_abs_dy = Z3_mk_abs(ctx, cid2_dy);
        // Z3_ast cid2_abs_diffs[2] = {cid2_abs_dx, cid2_abs_dy};
        // Z3_ast cid2_sum_abs_dx_dy = Z3_mk_add(ctx, 2, cid2_abs_diffs);
        // Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, cid2_sum_abs_dx_dy, cid2_dist));
        //
        //
        // Z3_ast cid3xs[2] = {cx, id3x};
        // Z3_ast cid3ys[2] = {cy, id3y};
        // Z3_ast cid3_dist = Z3_mk_int(ctx, id3tocorner_dist[i], int_sort);
        // Z3_ast cid3_dx = Z3_mk_sub(ctx, 2, cid3xs);
        // Z3_ast cid3_dy = Z3_mk_sub(ctx, 2, cid3ys);
        // Z3_ast cid3_abs_dx = Z3_mk_abs(ctx, cid3_dx);
        // Z3_ast cid3_abs_dy = Z3_mk_abs(ctx, cid3_dy);
        // Z3_ast cid3_abs_diffs[2] = {cid3_abs_dx, cid3_abs_dy};
        // Z3_ast cid3_sum_abs_dx_dy = Z3_mk_add(ctx, 2, cid3_abs_diffs);
        // Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, cid3_sum_abs_dx_dy, cid3_dist));
        //
        // Z3_ast ctargxs[2] = {cx, targ_x};
        // Z3_ast ctargys[2] = {cy, targ_y};
        // Z3_ast ctarg_dist = Z3_mk_int(ctx, targtocorner_dist[i], int_sort);
        // Z3_ast ctarg_dx = Z3_mk_sub(ctx, 2, ctargxs);
        // Z3_ast ctarg_dy = Z3_mk_sub(ctx, 2, ctargys);
        // Z3_ast ctarg_abs_dx = Z3_mk_abs(ctx, ctarg_dx);
        // Z3_ast ctarg_abs_dy = Z3_mk_abs(ctx, ctarg_dy);
        // Z3_ast ctarg_abs_diffs[2] = {ctarg_abs_dx, ctarg_abs_dy};
        // Z3_ast ctarg_sum_abs_dx_dy = Z3_mk_add(ctx, 2, ctarg_abs_diffs);
        // Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, ctarg_sum_abs_dx_dy, ctarg_dist));
    }

    while (Z3_solver_check(ctx, s) == Z3_L_TRUE) {
        Z3_model m = Z3_solver_get_model(ctx, s);
        Z3_model_inc_ref(ctx, m);

        Z3_ast targ_x_val;
        Z3_ast targ_y_val;
        if (Z3_model_eval(ctx, m, targ_x, true, &targ_x_val)) {
            int targ_x_result;
            Z3_get_numeral_int(ctx, targ_x_val, &targ_x_result);
            printf("Solution: targ_x = %d\n", targ_x_result);
        }
        if (Z3_model_eval(ctx, m, targ_y, true, &targ_y_val)) {
            int targ_y_result;
            Z3_get_numeral_int(ctx, targ_y_val, &targ_y_result);
            printf("Solution: targ_y = %d\n", targ_y_result);
        }
        Z3_ast neq[2] = {Z3_mk_not(ctx, Z3_mk_eq(ctx, targ_x, targ_x_val)),
                         Z3_mk_not(ctx, Z3_mk_eq(ctx, targ_y, targ_y_val))};
        Z3_solver_assert(ctx, s, Z3_mk_or(ctx, 2, neq));

        Z3_model_dec_ref(ctx, m);
    }

    Z3_solver_dec_ref(ctx, s);
    Z3_del_context(ctx);

    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
