#include "../timing.h"
#include "../util.h"
#include <assert.h>

#define NDIRS 4

typedef struct {
    i64 r, c;
} vec2;

const vec2 DIRS[4] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};

typedef struct {
    u8 *cells;
    size w, h;
} grid;

typedef struct {
    grid *data;
    size len;
} gridlist;

static inline gridlist new_gridlist(size cap, size len, arena *a) {
    gridlist l = {0};
    l.len = len;
    l.data = new (a, grid, cap);
    return l;
}

static inline void append_grid(gridlist *l, grid g) { l->data[l->len++] = g; }

static inline size glen(grid g) { return g.w * g.h; }


typedef struct {
    i16 *idxs;
    i16 len;
    i32 depth;
} ditup;

typedef struct {
    size cap;
    size len;
    size head;
    size tail;
    ditup* data;
} diqueue;

static inline diqueue new_iqueue(size cap, arena *a) {
    diqueue q;
    q.len = 0;
    q.head = 0;
    q.tail = 0;
    q.cap = cap;
    q.data = new(a, ditup, cap);
    return q;
}

static inline ditup popl (diqueue* q) {
    assert(q->len > 0);
    ditup ret = q->data[q->head % q->cap];
    q->len--;
    q->head++; 
    return ret;
}

static inline void push(diqueue* q, ditup pair) {
    assert (q->len <= q->cap);
    q->len++;
    q->data[q->tail % q->cap] = pair;
    q->tail++;
}

static inline size ggo(const grid g, size idx, int diridx) {
    vec2 dir = DIRS[diridx];
    return idx + (dir.r * g.w) + dir.c;
}

void gprint(const grid g) {
    for(size r = 0; r < g.h; r++){
        printf("%.*s\n", (int)g.w, g.cells + g.w*r);
    }
    printf("\n");
}

gridlist parse_input(s8list lines, arena *perm, arena scratch) {
    i64list grid_starts = new_i64list(10, 0, &scratch);
    append_i64(&grid_starts, 0);
    for (size i = 0; i < lines.len; i++) {
        s8 line = lines.data[i];
        if (0 == line.len) {
            append_i64(&grid_starts, i + 1);
        }
    }
    append_i64(&grid_starts, lines.len + 1);

    gridlist grids = new_gridlist(grid_starts.len - 1, 0, perm);

    for (size i = 0; i < grid_starts.len - 1; i++) {
        size start = grid_starts.data[i];
        size end = grid_starts.data[i + 1] - 1;
        s8list grid_lines = slice_s8l(lines, start, end);
        size height = grid_lines.len;
        size width = grid_lines.data[0].len;
        grid g = {
            .w = width, .h = height, .cells = new (perm, u8, width * height)};
        for(size glidx = 0; glidx < grid_lines.len; glidx++){
            s8 line = grid_lines.data[glidx];
            memcpy(g.cells + glidx * g.w, line.data, line.len);
        }
        append_grid(&grids, g);
    }
    return grids;
}

i16list get_robot_starts(grid g, arena *perm) {
    i16list starts = new_i16list(20, 0, perm);
    for(size i = 0; i < glen(g); i++){
        u8 c = g.cells[i];
        if('@' == c) {
            append_i16(&starts, i);
        }
    }
    return starts;
}

// borrowed and adapted from https://nullprogram.com/blog/2023/09/30/
typedef struct ditupset ditupset;
struct ditupset {
    ditupset *child[4];
    ditup     key;
};

static inline u64 hash(const ditup dit){
    u64 h = 0x10000;
    for(size i = 0; i < dit.len; i++){
        h ^= (u16)dit.idxs[i];
        h *= 1111111111111111111u;
    }
    return h;
}

static inline b32 ditequals(const ditup l1, const ditup l2){
    return l1.len == l2.len && !memcmp(l1.idxs, l2.idxs, l1.len * sizeof(i16));
}

b32 is_member(ditupset **m, ditup key){
    for(u64 h = hash(key); *m; h<<=2){
        if(ditequals(key, (*m)->key)){
            return 1;
        }
        m = &(*m)->child[h>>62];
    }
    return 0;
}

void insert(ditupset **m, ditup key, arena *perm){
    for(u64 h = hash(key); *m; h<<=2){
        if(ditequals(key, (*m)->key)){
            return;
        }
        m = &(*m)->child[h>>62];
    }
    *m = new(perm, ditupset, 1);
    (*m)->key = key;
}

static inline b32 is_target(const grid g, const ditup dit){
    for(size i = 0; i < dit.len; i++){
        i16 idx = dit.idxs[i];
        if('S' != g.cells[idx]){
            return 0;
        }
    }
    return 1;
}

static inline b32 valid_move(const grid g, const i16list idxs, size di){
    for(size i = 0; i < idxs.len; i++){
        i16 idx = idxs.data[i];
        if('#' != g.cells[ggo(g, idx, di)]){
            return 1;
        }
    }
    return 0;
}

static inline ditup gen_new_pos(const grid g, const ditup pos, size di, arena *perm) {
    ditup new_pos = {0};
    new_pos.depth = pos.depth + 1; 
    new_pos.idxs = new_i16list(pos.idxs.len, 0, perm);
    for(size i = 0; i < pos.idxs.len; i++){
        i16 idx = pos.idxs.data[i];
        i16 new_idx = ggo(g, idx, di);
        if('#' == g.cells[new_idx]){
            new_idx = idx;
        }
        append_i16(&new_pos.idxs, new_idx);
    }
    return new_pos;
}

static inline b32 has_been_seen(ditupset *seen, const grid g, ditup p, size di, arena scratch){
    ditup new_pos = gen_new_pos(g, p, di, &scratch);
    return is_member(&seen, new_pos.idxs);
}

i64 solve(const grid g, const i16list starts, arena scratch){
    ditupset *seen = 0;
    diqueue q = new_iqueue(128 * 1024 * 1024,&scratch);
    push(&q, (ditup){.depth=0, .idxs=starts.data, .len=starts.len});
    while (q.len) {
        ditup p = popl(&q);
        if(is_target(g, p.idxs)) {
            return p.depth;
        }

        for(size di = 0; di < NDIRS; di++){
            if(valid_move(g, p.idxs, di) && !has_been_seen(seen, g, p,di, scratch)){
                ditup new_pos = gen_new_pos(g, p, di, &scratch);
                insert(&seen, new_pos.idxs, &scratch);
                push(&q, new_pos);
            }
        }
    }
    assert(0 && "Failed to find Shelter");
    return -1;
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 80);
    arena scratch = arena_create(1024L * 1024L * 1024L * 20L);
    s8 input = read_input(argc, argv, &perm);
    timer t;
    timer_start(&t);
    s8list lines = get_lines(input, &perm);
    gridlist grids = parse_input(lines, &perm, scratch);
    i64 ans = 1;
    for (size gidx = 0; gidx < grids.len; gidx++){
        grid g = grids.data[gidx];
        //gprint(g);
        i16list starts = get_robot_starts(g, &perm);
        printf("Grid len %zu, starts len %zu\n", glen(g), starts.len);
        i64 path_len = solve(g, starts, scratch);
        printf("Grid: %zu  Dist: %lld\n", gidx, path_len);
        ans *= path_len;
    }
    printf("Answer: %lld\n", ans);

    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
