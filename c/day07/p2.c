#include "../timing.h"
#include "../util.h"
#include <stdio.h>
#include <stdlib.h>
#include <z3.h>

static size maxid = 0;
typedef enum {
    ntype,
    btw,
    from,
    at,
} rtype;

typedef struct {
    size x, y;
} vec2;

typedef struct {
    size dep1idx;
    size dep2idx;
    vec2 val;
    b32 set;
    rtype r;
} rel;

typedef struct rellist {
    rel *data;
    size len;
} rellist;

typedef struct {
    rellist *data;
    size len;
} relll;

static inline rellist new_rellist(size cap, size len, arena *a) {
    rellist l = {0};
    l.len = len;
    l.data = new (a, rel, cap);
    return l;
}

static inline relll new_relll(size cap, size len, size elcap, arena *a) {
    relll ll = {0};
    ll.len = len;
    ll.data = new (a, rellist, cap);
    for (size i = 0; i < cap; i++) {
        ll.data[i] = new_rellist(elcap, 0, a);
    }
    return ll;
}
typedef struct {
    Z3_ast *data;
    size len;
} Z3_astlist;

static inline Z3_astlist new_Z3_astlist(size cap, size len, arena *a) {
    Z3_astlist l = {0};
    l.len = len;
    l.data = new (a, Z3_ast, cap);
    return l;
}
static inline void append_rel(rellist *l, rel rel) { l->data[l->len++] = rel; }
static inline void append_Z3_ast(Z3_astlist *l, Z3_ast a) {
    l->data[l->len++] = a;
}

static inline u64 hash(const s8 s) {
    u64 h = 0x100;
    for (size i = 0; i < s.len; i++) {
        h ^= s.data[i];
        h *= 1111111111111111111u;
    }
    return h;
}

typedef struct s8idmap s8idmap;
struct s8idmap {
    s8idmap *child[4];
    s8 key;
    size id;
};

size get_id(s8idmap **m, s8 key, arena *perm) {
    for (u64 h = hash(key); *m; h <<= 2) {
        if (s8equals(key, (*m)->key)) {
            return (*m)->id;
        }
        m = &(*m)->child[h >> 62];
    }
    *m = new (perm, s8idmap, 1);
    (*m)->key = key;
    (*m)->id = maxid++;
    return (*m)->id;
}

s8idmap *intern_identifiers(s8list lines, arena *perm, arena scratch) {
    s8idmap *map = 0;
    for (size i = 0; i < lines.len; i++) {
        s8 line = lines.data[i];
        s8list toks = splitws(line, &scratch);
        s8 identifier = toks.data[0];
        size id = get_id(&map, identifier, perm);
        if (626 == id)
            printf("%.*s\n", (int)identifier.len, identifier.data);
        if (s8equals(s8("X"), identifier))
            printf("X id = %zu on line %zu\n", id, i);
        if (5 == toks.len) {
            size id2 = get_id(&map, toks.data[4], perm);
            if (626 == id2)
                printf("%.*s\n", (int)toks.data[4].len, toks.data[4].data);
        }
        if (6 == toks.len) {
            get_id(&map, toks.data[3], perm);
            get_id(&map, toks.data[5], perm);
        }
    }
    return map;
}

relll parse_input(s8list lines, s8idmap *idmap, arena *perm, arena scratch) {
    relll relmap = new_relll(maxid, maxid, 100, perm);
    // for (size i = 0; i < relmap.len; i++){
    //     relmap.data[i].r = ntype;
    // }
    for (size i = 0; i < lines.len; i++) {
        s8 line = lines.data[i];
        s8list toks = splitws(line, &scratch);
        size id = get_id(&idmap, toks.data[0], perm);
        rel newrel = {0};
        switch (toks.len) {
        case 4: {
            assert(s8equals(s8("at"), toks.data[2]));
            newrel.r = at;
            s8list xytoks = split(toks.data[3], ',', &scratch);
            assert(2 == xytoks.len);
            size x = to_long(xytoks.data[0], scratch);
            size y = to_long(xytoks.data[1], scratch);
            newrel.val = (vec2){.x = x, .y = y};
            newrel.set = 1;
            break;
        };
        case 5: {
            assert(s8equals(s8("from"), toks.data[3]));
            newrel.r = from;
            s8list xytoks = split(toks.data[2], ',', &scratch);
            assert(2 == xytoks.len);
            size x = to_long(xytoks.data[0], scratch);
            size y = to_long(xytoks.data[1], scratch);
            newrel.val = (vec2){.x = x, .y = y};
            newrel.set = 0;
            size depid = get_id(&idmap, toks.data[4], perm);
            newrel.dep1idx = depid;
            break;
        };
        case 6: {
            assert(s8equals(s8("between"), toks.data[2]));
            newrel.r = btw;
            size depid1 = get_id(&idmap, toks.data[3], perm);
            newrel.dep1idx = depid1;
            size depid2 = get_id(&idmap, toks.data[5], perm);
            newrel.dep2idx = depid2;
            newrel.set = 0;
            break;
        };
        default: {
            perror("Hit a line with more tokens than any we expect\n");
        }
        }
        if (relmap.data[id].len == 99) {
            assert(
                0 &&
                "Whoops we underestimated how many relations an id can have\n");
        }
        append_rel(&relmap.data[id], newrel);
    }
    return relmap;
}

void set_related_ids(s8 *related_ids, relll relmap, size id) {
    rellist rl = relmap.data[id];
    related_ids->data[id] = 1;
    for (size i = 0; i < rl.len; i++) {
        rel r = rl.data[i];
        switch (r.r) {
        case ntype: {
            break;
        };
        case at: {
            break;
        };
        case from: {
            set_related_ids(related_ids, relmap, r.dep1idx);
            break;
        };
        case btw: {
            set_related_ids(related_ids, relmap, r.dep1idx);
            set_related_ids(related_ids, relmap, r.dep2idx);
            break;
        }
        }
    }
}

void set_related_ids_helper(s8 *related_ids, relll relmap, size id) {
    for (size id = 0; id < relmap.len; id++) {
        rellist rl = relmap.data[id];
        for (size i = 0; i < rl.len; i++) {
            rel r = rl.data[i];
            switch (r.r) {
            case ntype: {
                break;
            };
            case at: {
                break;
            };
            case from: {
                if (related_ids->data[r.dep1idx] || related_ids->data[i]) {
                    related_ids->data[i] = 1;
                    set_related_ids(related_ids, relmap, r.dep1idx);
                }
                break;
            };
            case btw: {
                if (related_ids->data[r.dep1idx] ||
                    related_ids->data[r.dep2idx] || related_ids->data[i]) {
                    related_ids->data[i] = 1;
                    set_related_ids(related_ids, relmap, r.dep1idx);
                    set_related_ids(related_ids, relmap, r.dep2idx);
                }
                break;
            }
            }
        }
    }
}
static inline size xid(size id) { return id; };
static inline size yid(size id) { return id + maxid; };

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 1024L * 4);
    arena scratch = arena_create(1024L * 1024L * 4);
    s8 input = read_input(argc, argv, &perm);
    s8list lines = get_lines(input, &perm);
    timer t;
    timer_start(&t);
    s8idmap *idmap = intern_identifiers(lines, &perm, scratch);
    relll relmap = parse_input(lines, idmap, &perm, scratch);
    size shovel_id = get_id(&idmap, s8("SHOVEL"), &perm);
    size X_id = get_id(&idmap, s8("X"), &perm);
    size id_to_find = X_id;
    s8 related_ids = new_s8(relmap.len, relmap.len, &perm);
    set_related_ids(&related_ids, relmap, id_to_find);
    b32 to_set = 1;
    while (to_set) {
        to_set = 0;
        s8 new_related_ids = dup_s8(related_ids, &perm);
        for (size idx = 0; idx < related_ids.len; idx++) {
            if (related_ids.data[idx]) {
                set_related_ids(&new_related_ids, relmap, idx);
            }
        }
        set_related_ids_helper(&new_related_ids, relmap, id_to_find);
        for (size idx = 0; idx < related_ids.len; idx++) {
            if (new_related_ids.data[idx]) {
                set_related_ids(&new_related_ids, relmap, idx);
            }
        }
        set_related_ids_helper(&new_related_ids, relmap, id_to_find);
        if (!s8equals(related_ids, new_related_ids)) {
            to_set = 1;
        }
        related_ids = new_related_ids;
    }

    printf("X id is %zu\n", X_id);

    Z3_config cfg = Z3_mk_config();
    Z3_context ctx = Z3_mk_context(cfg);
    Z3_del_config(cfg);
    Z3_solver s = Z3_mk_solver(ctx);
    Z3_solver_inc_ref(ctx, s);
    Z3_sort real_sort = Z3_mk_real_sort(ctx);
    Z3_astlist xs = new_Z3_astlist(relmap.len, 0, &perm);
    Z3_astlist ys = new_Z3_astlist(relmap.len, 0, &perm);
    Z3_ast two = Z3_mk_int(ctx, 2, real_sort);
    Z3_ast zero = Z3_mk_int(ctx, 0, real_sort);
    Z3_ast thirtyk = Z3_mk_int(ctx, 30000, real_sort);
    for (size i = 0; i < relmap.len; i++) {
        // if (!related_ids.data[i])
        //     continue;
        rellist rl = relmap.data[i];
        b32 is_at = 0;
        for (size j = 0; j < rl.len; j++) {
            rel r = rl.data[j];
            if (r.r == at) {
                is_at = 1;
                Z3_ast x = Z3_mk_int(ctx, r.val.x, real_sort);
                Z3_ast y = Z3_mk_int(ctx, r.val.y, real_sort);
                xs.data[i] = x;
                ys.data[i] = y;
                break;
            }
        }
        if (is_at)
            continue;
        Z3_symbol x_sym = Z3_mk_int_symbol(ctx, i);
        Z3_symbol y_sym = Z3_mk_int_symbol(ctx, i + relmap.len);
        Z3_ast xvar = Z3_mk_const(ctx, x_sym, real_sort);
        Z3_ast yvar = Z3_mk_const(ctx, y_sym, real_sort);
        Z3_ast ge_zerox = Z3_mk_ge(ctx, xvar, zero);
        Z3_ast ge_zeroy = Z3_mk_ge(ctx, yvar, zero);
        Z3_ast lt_tkx = Z3_mk_lt(ctx, xvar, thirtyk);
        Z3_ast lt_tky = Z3_mk_lt(ctx, yvar, thirtyk);
        Z3_solver_assert(ctx, s, lt_tkx);
        Z3_solver_assert(ctx, s, lt_tky);
        Z3_solver_assert(ctx, s, ge_zerox);
        Z3_solver_assert(ctx, s, ge_zeroy);
        xs.data[i] = xvar;
        ys.data[i] = yvar;
    }
    for (size i = 0; i < relmap.len; i++) {
        // if (!related_ids.data[i])
        //     continue;
        rellist rl = relmap.data[i];
        Z3_ast x = xs.data[i];
        Z3_ast y = ys.data[i];
        for (size j = 0; j < rl.len; j++) {
            rel r = rl.data[j];
            if (from == r.r) {
                Z3_ast xval = Z3_mk_int(ctx, r.val.x, real_sort);
                Z3_ast yval = Z3_mk_int(ctx, r.val.y, real_sort);
                Z3_ast addx =
                    Z3_mk_add(ctx, 2, (Z3_ast[2]){xs.data[r.dep1idx], xval});
                Z3_ast addy =
                    Z3_mk_add(ctx, 2, (Z3_ast[2]){ys.data[r.dep1idx], yval});
                Z3_ast subx = Z3_mk_sub(ctx, 2, (Z3_ast[2]){x, xval});
                Z3_ast suby = Z3_mk_sub(ctx, 2, (Z3_ast[2]){y, yval});
                Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, x, addx));
                Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, y, addy));
                Z3_solver_assert(ctx, s,
                                 Z3_mk_eq(ctx, xs.data[r.dep1idx], subx));
                Z3_solver_assert(ctx, s,
                                 Z3_mk_eq(ctx, ys.data[r.dep1idx], suby));
            }
            if (btw == r.r) {
                Z3_ast addx = Z3_mk_add(
                    ctx, 2,
                    (Z3_ast[2]){xs.data[r.dep1idx], xs.data[r.dep2idx]});
                Z3_ast addy = Z3_mk_add(
                    ctx, 2,
                    (Z3_ast[2]){ys.data[r.dep1idx], ys.data[r.dep2idx]});
                Z3_ast twox = Z3_mk_mul(ctx, 2, (Z3_ast[2]){x, two});
                Z3_ast twoy = Z3_mk_mul(ctx, 2, (Z3_ast[2]){y, two});
                Z3_ast dxfront =
                    Z3_mk_sub(ctx, 2, (Z3_ast[2]){xs.data[r.dep2idx], x});
                Z3_ast dxback =
                    Z3_mk_sub(ctx, 2, (Z3_ast[2]){x, xs.data[r.dep1idx]});
                Z3_ast dyfront =
                    Z3_mk_sub(ctx, 2, (Z3_ast[2]){ys.data[r.dep2idx], y});
                Z3_ast dyback =
                    Z3_mk_sub(ctx, 2, (Z3_ast[2]){y, ys.data[r.dep1idx]});
                Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, addx, twox));
                Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, addy, twoy));
                // Z3_solver_assert(ctx, s,
                //                  Z3_mk_eq(ctx, Z3_mk_div(ctx, dyfront, dxfront),
                //                           Z3_mk_div(ctx, dyback, dxback)));
                Z3_ast dynezero = Z3_mk_not(ctx, Z3_mk_gt(ctx, dyfront, zero));
                Z3_ast dxnezero = Z3_mk_not(ctx, Z3_mk_eq(ctx, dxfront, zero));
                Z3_ast ornezero = Z3_mk_or(ctx, 2, (Z3_ast[2]){dynezero, dxnezero});
                Z3_solver_assert(ctx, s, ornezero);
                Z3_solver_assert(
                    ctx, s,
                    Z3_mk_eq(ctx, xs.data[r.dep2idx],
                             Z3_mk_add(ctx, 2, (Z3_ast[2]){x, dxfront})));
                Z3_solver_assert(
                    ctx, s,
                    Z3_mk_eq(ctx, ys.data[r.dep2idx],
                             Z3_mk_add(ctx, 2, (Z3_ast[2]){y, dyfront})));
                Z3_solver_assert(
                    ctx, s,
                    Z3_mk_eq(ctx, xs.data[r.dep1idx],
                             Z3_mk_sub(ctx, 2, (Z3_ast[2]){x, dxback})));
                Z3_solver_assert(
                    ctx, s,
                    Z3_mk_eq(ctx, ys.data[r.dep1idx],
                             Z3_mk_sub(ctx, 2, (Z3_ast[2]){y, dyback})));
                // Z3_solver_assert(
                //     ctx, s,
                //     Z3_mk_not(ctx, Z3_mk_eq(ctx, xs.data[r.dep2idx],
                //                             xs.data[r.dep1idx])));
                // Z3_solver_assert(
                //     ctx, s,
                //     Z3_mk_not(ctx, Z3_mk_eq(ctx, ys.data[r.dep2idx],
                //                             ys.data[r.dep1idx])));
                // Z3_solver_assert(
                //     ctx, s,
                //     Z3_mk_not(ctx, Z3_mk_eq(ctx, xs.data[r.dep2idx], x)));
                // Z3_solver_assert(
                //     ctx, s,
                //     Z3_mk_not(ctx, Z3_mk_eq(ctx, ys.data[r.dep2idx], y)));
                // Z3_solver_assert(
                //     ctx, s,
                //     Z3_mk_not(ctx, Z3_mk_eq(ctx, xs.data[r.dep1idx], x)));
                // Z3_solver_assert(
                //     ctx, s,
                //     Z3_mk_not(ctx, Z3_mk_eq(ctx, ys.data[r.dep1idx], y)));
            }
        }
    }

    for (size i = 0; i < relmap.len - 1; i++) {
        // if (!related_ids.data[i])
        //     continue;
        rellist rl1 = relmap.data[i];
        for (size j = i + 1; j < relmap.len; j++) {
            // if (!related_ids.data[j])
            //     continue;
            rellist rl2 = relmap.data[j];
            Z3_ast x1 = xs.data[i];
            Z3_ast x2 = xs.data[j];
            Z3_ast y1 = ys.data[i];
            Z3_ast y2 = ys.data[j];
            for (size k = 0; k < rl1.len; k++) {
                rel r1 = rl1.data[k];
                for (size g = 0; g < rl2.len; g++) {
                    rel r2 = rl2.data[g];
                    if (r1.r == from && r2.r == from) {
                        if (r1.dep1idx == r2.dep1idx && r1.val.x == r2.val.x &&
                            r1.val.y == r2.val.y) {
                            Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, x1, x2));
                            Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, y1, y2));
                        }
                    }
                    if (r1.r == btw && r2.r == btw) {
                        if (r1.dep1idx == r2.dep1idx &&
                            r1.dep2idx == r2.dep2idx) {
                            Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, x1, x2));
                            Z3_solver_assert(ctx, s, Z3_mk_eq(ctx, y1, y2));
                        }
                    }
                }
            }
        }
    }

    size num_relevant_vars = 0;
    for (size i = 0; i < related_ids.len; i++){
        if (related_ids.data[i]) num_relevant_vars++;
    }
    printf("Working %zu vars out of %zu\n", num_relevant_vars, related_ids.len);
    for (size i = 0; i < relmap.len; i++) {
        if (!related_ids.data[i])
            continue;
        rellist rl = relmap.data[i];
        for (size k = 0; k < rl.len - 1; k++) {
            for (size g = k + 1; g < rl.len; g++) {
                rel r1 = rl.data[k];
                rel r2 = rl.data[g];
                if (r1.r == from && r2.r == from) {
                    if (r1.val.x == r2.val.x && r1.val.y == r2.val.y) {
                        Z3_solver_assert(ctx, s,
                                         Z3_mk_eq(ctx, xs.data[r1.dep1idx],
                                                  xs.data[r2.dep1idx]));
                        Z3_solver_assert(ctx, s,
                                         Z3_mk_eq(ctx, ys.data[r1.dep1idx],
                                                  ys.data[r2.dep1idx]));
                    }
                }
                // if (r1.r == btw && r2.r == btw){
                //     Z3_solver_assert(ctx, s, Z3_mk_not(ctx,Z3_mk_eq(ctx,
                //     xs.data[r1.dep1idx], xs.data[r2.dep1idx])));
                //     Z3_solver_assert(ctx, s, Z3_mk_not(ctx,Z3_mk_eq(ctx,
                //     ys.data[r1.dep1idx], ys.data[r2.dep1idx])));
                //     Z3_solver_assert(ctx, s, Z3_mk_not(ctx,Z3_mk_eq(ctx,
                //     xs.data[r1.dep2idx], xs.data[r2.dep2idx])));
                //     Z3_solver_assert(ctx, s, Z3_mk_not(ctx,Z3_mk_eq(ctx,
                //     ys.data[r1.dep2idx], ys.data[r2.dep2idx])));
                // }
            }
        }
    }

    while (Z3_solver_check(ctx, s) == Z3_L_TRUE) {
        Z3_model m = Z3_solver_get_model(ctx, s);
        Z3_model_inc_ref(ctx, m);
        printf("%s\n", Z3_model_to_string(ctx, m));
        Z3_ast targ_x_val;
        Z3_ast targ_y_val;
        if (Z3_model_eval(ctx, m, xs.data[id_to_find], true, &targ_x_val)) {
            int targ_x_result;
            Z3_get_numeral_int(ctx, targ_x_val, &targ_x_result);
            printf("Solution: targ_x = %d\n", targ_x_result);
        }
        if (Z3_model_eval(ctx, m, ys.data[id_to_find], true, &targ_y_val)) {
            int targ_y_result;
            Z3_get_numeral_int(ctx, targ_y_val, &targ_y_result);
            printf("Solution: targ_y = %d\n", targ_y_result);
        }
        Z3_ast neq[2] = {
            Z3_mk_not(ctx, Z3_mk_eq(ctx, xs.data[id_to_find], targ_x_val)),
            Z3_mk_not(ctx, Z3_mk_eq(ctx, ys.data[id_to_find], targ_y_val))};
        Z3_solver_assert(ctx, s, Z3_mk_or(ctx, 2, neq));
        Z3_model_dec_ref(ctx, m);
    }

    Z3_solver_dec_ref(ctx, s);
    Z3_del_context(ctx);

    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
