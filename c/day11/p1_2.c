#include "../timing.h"
#include "../util.h"
#include <assert.h>

typedef b32(condfunc)(i64 acc, i64 operand);
typedef i64(opfunc)(i64 acc, i64 operand, i64 coperand, condfunc *cf);

typedef struct {
    opfunc *op;
    condfunc *cond;
    i64 operand, coperand;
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

b32 lt(i64 l, i64 r) { return l < r; }

b32 gt(i64 l, i64 r) { return l > r; }

b32 always(i64 l, i64 r) { return 1; }

i64 add(i64 acc, i64 operand, i64 coperand, condfunc *cf){
    if(cf(acc, coperand)){
        return acc + operand;
    }
    return acc;
}

i64 sub(i64 acc, i64 operand, i64 coperand, condfunc *cf){
    if(cf(acc, coperand)){
        return operand - acc;
    }
    return acc;
}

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
        fprintf(stderr, "Unknown cond %.*s\n", (int)cond_tok.len, cond_tok.data);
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

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 1024L * 4);
    arena scratch = arena_create(1024L * 1024 * 4);
    s8 input = read_input(argc, argv, &perm);
    s8list lines = get_lines(input, &perm);
    timer t;
    timer_start(&t);
    i64 acc = 2026;
    instlist prog = parse_prog(lines, &perm, scratch);
    for(size ip = 0; ip < prog.len; ip++){
        // printf("acc = %lld\n", acc);
        inst i = prog.data[ip];
        acc = i.op(acc, i.operand, i.coperand, i.cond);
    }
    timer_end(&t);
    printf("Answer id = %lld\n", acc);

    timer_print(&t, "computer_time", "ms");
    return 0;
}
