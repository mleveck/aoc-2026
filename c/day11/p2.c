#include "../timing.h"
#include "../util.h"
#include <assert.h>
#include <math.h>

typedef b32(condfunc)(f64 acc, f64 operand);
typedef f64(opfunc)(f64 acc, f64 operand);

typedef struct {
    opfunc *op;
    condfunc *cond;
    f64 operand, coperand;
} inst;

typedef struct instlist {
    inst *data;
    size len;
} instlist;

static inline instlist new_instlist(size cap, size len, arena *a) {
    instlist l = {0};
    l.len = len;
    l.data = new (a, inst, cap);
    return l;
}

static inline void append_inst(instlist *l, inst i) { l->data[l->len++] = i; }

typedef struct {
    f64 start, end, count;
} range;

typedef struct rangelist {
    range *data;
    size len;
} rangelist;

static inline rangelist new_rangelist(size cap, size len, arena *a) {
    rangelist l = {0};
    l.len = len;
    l.data = new (a, range, cap);
    return l;
}

static inline void append_range(rangelist *l, range i) {
    l->data[l->len++] = i;
}

// inclusive ranges
b32 in_range(range r, float n) { return (n >= r.start && n <= r.end); }

b32 satisfies(range r, f64 coperand, condfunc cond) {
    return cond(r.start, coperand) && cond(r.end, coperand);
}

b32 lt(f64 l, f64 r) { return l < r; }

b32 gt(f64 l, f64 r) { return l > r; }

b32 always(f64 l, f64 r) { return 1; }

f64 add(f64 acc, f64 operand) { return acc + operand; }

f64 sub(f64 acc, f64 operand) { return operand - acc; }

void set_op(inst *i, s8list toks, arena scratch) {
    assert(3 == toks.len);
    s8 ltok = toks.data[0], rtok = toks.data[2], op_tok = toks.data[1];
    if (s8equals(s8("+"), op_tok)) {
        i->op = add;
        i->operand = to_long(rtok, scratch);
    } else if (s8equals(s8("-"), op_tok)) {
        i->op = sub;
        i->operand = to_long(ltok, scratch);
    } else {
        fprintf(stderr, "Unkown op %.*s", (int)op_tok.len, op_tok.data);
        exit(1);
    }
}

void set_cond(inst *i, s8list toks, arena scratch) {
    assert(3 == toks.len || 0 == toks.len);
    if (0 == toks.len) {
        i->cond = always;
        return;
    }
    s8 rtok = toks.data[2], cond_tok = toks.data[1];
    if (s8equals(s8(">"), cond_tok)) {
        i->cond = gt;
    } else if (s8equals(s8("<"), cond_tok)) {
        i->cond = lt;
    } else {
        fprintf(stderr, "Unknown cond %.*s\n", (int)cond_tok.len,
                cond_tok.data);
        exit(1);
    }
    i->coperand = to_long(rtok, scratch);
}

instlist parse_prog(s8list lines, arena *perm, arena scratch) {
    instlist prog = new_instlist(lines.len, 0, perm);
    for (size idx = 0; idx < lines.len; idx++) {
        s8 line = lines.data[idx];
        s8list toks = splitws(line, &scratch);
        assert(9 == toks.len || 5 == toks.len);
        inst i = {0};
        set_op(&i, slice_s8l(toks, 2, 5), scratch);
        set_cond(&i, toks.len > 5 ? slice_s8l(toks, 6, 9) : (s8list){0},
                 scratch);
        append_inst(&prog, i);
    }
    return prog;
}

void swap(rangelist *rl1, rangelist *rl2) {
    rangelist temp;
    temp = *rl1;
    *rl1 = *rl2;
    *rl2 = temp;
    rl2->len = 0;
}

int rangecmp(const void *rptr1, const void *rptr2) {
    range r1 = *(range *)(rptr1);
    range r2 = *(range *)(rptr2);
    if (r1.start != r2.start) {
        return (r1.start > r2.start) - (r1.start < r2.start);
    }
    return (r1.end > r2.end) - (r1.end < r2.end);
}

static inline b32 rangeeq(range r1, range r2) {
    return r1.start == r2.start && r1.end == r2.end;
}

void dedupe(rangelist *rl, arena scratch) {
    rangelist deduped = new_rangelist(rl->len, 0, &scratch);
    qsort(rl->data, rl->len, sizeof(range), rangecmp);
    if (rl->len)
        append_range(&deduped, rl->data[0]);
    for (size sidx = 1, didx = 0; sidx < rl->len; sidx++) {
        range cr = rl->data[sidx];
        if (!rangeeq(cr, deduped.data[didx])) {
            append_range(&deduped, cr);
            didx++;
        } else {
            deduped.data[didx].count += cr.count;
        }
    }
    rl->len = deduped.len;
    memcpy(rl->data, deduped.data, deduped.len*sizeof(range));
}

void bifurcate_on_cond(const rangelist input_rl, rangelist *output_rl,
                       f64 coperand, condfunc *cond) {
    for (size idx = 0; idx < input_rl.len; idx++) {
        range r = input_rl.data[idx];
        if (in_range(r, coperand)) {
            range rl = {.start = r.start, .end = coperand, r.count};
            range rr = {.start = coperand + 1, .end = r.end, r.count};
            if (lt == cond) {
                rl = (range){r.start, coperand - 1, r.count};
                rr = (range){coperand, r.end, r.count};
            }
            if (rl.end >= rl.start)
                append_range(output_rl, rl);
            if (rr.end >= rr.start)
                append_range(output_rl, rr);
            continue;
        }
        append_range(output_rl, r);
    }
}

void apply_op(const rangelist input_rl, rangelist *output_rl, inst i) {
    for (size idx = 0; idx < input_rl.len; idx++) {
        range r = input_rl.data[idx];
        if (satisfies(r, i.coperand, i.cond)) {
            f64 new_start = i.op(r.start, i.operand);
            f64 new_end = i.op(r.end, i.operand);
            range new_range =
                (range){new_start < new_end ? new_start : new_end,
                        new_end > new_start ? new_end : new_start};
            new_range.count = r.count;
            append_range(output_rl, new_range);
            continue;
        }
        append_range(output_rl, r);
    }
}

i64 count_valid_inputs(f64 target, instlist prog, arena scratch) {
    i64 nvalid_inputs = 0;
    range initial_range = {-INFINITY, INFINITY, 1};
    rangelist input_ranges = new_rangelist(8 * 1024 , 0, &scratch);
    rangelist output_ranges = new_rangelist(8 * 1024 , 0, &scratch);
    append_range(&input_ranges, initial_range);

    for (size ip = 0; ip < prog.len; ip++) {
        inst i = prog.data[ip];
        if (always != i.cond) {
            bifurcate_on_cond(input_ranges, &output_ranges, i.coperand, i.cond);
            swap(&input_ranges, &output_ranges);
        }
        apply_op(input_ranges, &output_ranges, i);
        swap(&input_ranges, &output_ranges);
        dedupe(&input_ranges, scratch);
    }
    printf("number of range structs: %zu\n", input_ranges.len);
    for (size ridx = 0; ridx < input_ranges.len; ridx++) {
        range r = input_ranges.data[ridx];
        if (in_range(r, target))
            nvalid_inputs += r.count;
    }
    return nvalid_inputs;
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 32);
    arena scratch = arena_create(1024L * 512);
    s8 input = read_input(argc, argv, &perm);
    s8list lines = get_lines(input, &perm);
    timer t;
    timer_start(&t);

    instlist prog = parse_prog(lines, &perm, scratch);
    i64 ans = count_valid_inputs(2026.0, prog, scratch);

    timer_end(&t);
    printf("Answer count = %lld\n", ans);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
