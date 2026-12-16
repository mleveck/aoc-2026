#include "../timing.h"
#include "../util.h"
#include <assert.h>

typedef struct {
    i64 acc;
    i64list mem;
} mach;

typedef b32(condfunc)(i64 *l, i64 *r);
typedef void(opfunc)(mach *m, i64 *l, i64 *r, i64 *cl, i64 *cr, condfunc *cf);

typedef struct {
    opfunc *op;
    condfunc *cond;
    i64 *operands[2];
    i64 *coperands[2];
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

b32 lt(i64 *l, i64 *r) { return *l < *r; }

b32 gt(i64 *l, i64 *r) { return *l > *r; }

b32 always(i64 *l, i64 *r) { return 1; }

void add(mach *m, i64 *l, i64 *r, i64 *cl, i64 *cr, condfunc *cf){
    if(cf(cl, cr)){
        m->acc = *l + *r;
    }
}

void sub(mach *m, i64 *l, i64 *r, i64 *cl, i64 *cr, condfunc *cf){
    if(cf(cl, cr)) {
        m->acc = *l - *r;
    }
}

void set_op(mach *m, inst *i, s8list toks, arena scratch) {
    assert(3 == toks.len);
    s8 ltok = toks.data[0], rtok = toks.data[2], op_tok = toks.data[1];
    if (s8equals(s8("+"), op_tok)) {
        i->op = add;
    } else if (s8equals(s8("-"), op_tok)) {
        i->op = sub;
    } else {
        fprintf(stderr, "Unkown op %.*s", (int)op_tok.len, op_tok.data);
        exit(1);
    }
    if (s8equals(s8("acc"), ltok)) {
        i->operands[0] = &m->acc;
    } else {
        i64 operandl = to_long(ltok, scratch);
        append_i64(&(m->mem), operandl);
        i->operands[0] = m->mem.data + (m->mem.len - 1);
    }
    if (s8equals(s8("acc"), rtok)) {
        i->operands[1] = &m->acc;
    } else {
        i64 operandr = to_long(rtok, scratch);
        append_i64(&(m->mem), operandr);
        i->operands[1] = m->mem.data + (m->mem.len - 1);
    }
}

void set_cond(mach *m, inst *i, s8list toks, arena scratch) {
    assert(3 == toks.len || 0 == toks.len);
    if (0 == toks.len) {
        i->cond = always;
        return;
    }
    s8 ltok = toks.data[0], rtok = toks.data[2], cond_tok = toks.data[1];
    if (s8equals(s8(">"), cond_tok)) {
        i->cond = gt;
    } else if (s8equals(s8("<"), cond_tok)) {
        i->cond = lt;
    } else {
        fprintf(stderr, "Unknown cond %.*s\n", (int)cond_tok.len, cond_tok.data);
        exit(1);
    }
    if (s8equals(s8("acc"), ltok)) {
        i->coperands[0] = &m->acc;
    } else {
        i64 coperandl = to_long(toks.data[0], scratch);
        append_i64(&(m->mem), coperandl);
        i->coperands[0] = m->mem.data + (m->mem.len - 1);
    }
    if (s8equals(s8("acc"), rtok)) {
        i->coperands[1] = &m->acc;
    } else {
        i64 coperandr = to_long(toks.data[2], scratch);
        append_i64(&(m->mem), coperandr);
        i->coperands[1] = m->mem.data + (m->mem.len - 1);
    }
}

instlist parse_prog(mach *m, s8list lines, arena *perm, arena scratch) {
    instlist prog = new_instlist(lines.len, 0, perm);
    for (size idx = 0; idx < lines.len; idx++) {
        s8 line = lines.data[idx];
        s8list toks = splitws(line, &scratch);
        assert(9 == toks.len || 5 == toks.len);
        inst i = {0};
        set_op(m, &i, slice_s8l(toks, 2, 5), scratch);
        set_cond(m, &i, toks.len > 5 ? slice_s8l(toks, 6, 9) : (s8list){0},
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
    mach m = {0};
    m.acc = 2026;
    m.mem = new_i64list(lines.len * 4, 0, &perm);
    instlist prog = parse_prog(&m, lines, &perm, scratch);
    for(size ip = 0; ip < prog.len; ip++){
        inst i = prog.data[ip];
        i.op(&m, i.operands[0], i.operands[1], i.coperands[0], i.coperands[1], i.cond);
    }
    printf("Answer id = %lld\n", m.acc);

    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
