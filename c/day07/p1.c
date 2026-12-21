#include "../timing.h"
#include "../util.h"
#include <stdio.h>
#include <stdlib.h>

static size maxid = 0;
typedef enum {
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

static inline rellist new_rellist(size cap, size len, arena *a) {
    rellist l = {0};
    l.len = len;
    l.data = new (a, rel, cap);
    return l;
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
    (*m)->id = ++maxid; // No id 0;
    return 0;
}

s8idmap *intern_identifiers(s8list lines, arena *perm, arena scratch) {
    s8idmap *map = 0;
    for (size i = 0; i < lines.len; i++) {
        s8 line = lines.data[i];
        s8list toks = splitws(line, &scratch);
        s8 identifier = toks.data[0];
        get_id(&map, identifier, perm);
    }
    return map;
}

rellist parse_input(s8list lines, s8idmap *idmap, arena *perm, arena scratch) {
    rellist relmap = new_rellist(maxid + 1, maxid + 1, perm);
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
            assert(0 && "Hit a line with more tokens than any we expect\n");
        }
        }
        relmap.data[id] = newrel;
    }
    return relmap;
}

vec2 resolve_rel(rellist *relmap, size id) {
    assert(id && "You got sent to a non-existant id\n");
    rel r = relmap->data[id];
    if (r.set)
        return r.val;
    switch (r.r) {
    case at: {
        assert(0 && "We already return set vals, so this shouldn't happen");
    };
    case from: {
        assert(!r.set);
        vec2 val = resolve_rel(relmap, r.dep1idx);
        relmap->data[id].val = (vec2){.x=r.val.x + val.x, .y= r.val.y + val.y};
        relmap->data[id].set = 1;
        return relmap->data[id].val;
    };
    case btw: {
        assert(!r.set);
        vec2 val1 = resolve_rel(relmap, r.dep1idx);
        vec2 val2 = resolve_rel(relmap, r.dep2idx);
        vec2 new_val = (vec2){.x=(val1.x + val2.x)/2, .y=(val1.y +val2.y)/2};
        relmap->data[id].val = new_val;
        relmap->data[id].set = 1;
        return relmap->data[id].val;
    }
    }
    assert(0 && "All relation cases apparently weren't handled somehow\n");
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 256);
    arena scratch = arena_create(1024L * 128);
    s8 input = read_input(argc, argv, &perm);
    s8list lines = get_lines(input, &perm);
    timer t;
    timer_start(&t);
    s8idmap *idmap = intern_identifiers(lines, &perm, scratch);
    rellist relmap = parse_input(lines, idmap, &perm, scratch);
    size shovel_id = get_id(&idmap, s8("SHOVEL"), &perm);
    vec2 coords = resolve_rel(&relmap,shovel_id);
    timer_end(&t);
    printf("Answer: %zu,%zu\n", coords.x, coords.y);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
