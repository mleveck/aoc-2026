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
    i32 depth;
    i16 len;
    i16 mmdist;
} ditup;

typedef struct {
    size cap;
    size len;
    ditup *data;
} diqueue;

static inline i32 ditcost(ditup dit) { return dit.depth + dit.mmdist; }

static inline i32 diless(ditup dit1, ditup dit2) {
    i32 dic1 = ditcost(dit1);
    i32 dic2 = ditcost(dit2);
    if (dic1 != dic2) return dic1 < dic2;
    return dit1.mmdist < dit2.mmdist;
}

static inline diqueue new_diqueue(size cap, arena *a) {
    diqueue q;
    q.len = 0;
    q.cap = cap;
    q.data = new (a, ditup, cap);
    return q;
}

static inline void di_swap(diqueue *q, size i, size j) {
    ditup tmp = q->data[i];
    q->data[i] = q->data[j];
    q->data[j] = tmp;
}

static void diq_heapify_down(diqueue *q, size i) {
    size smallest = i;
    size left = 2 * i + 1;
    size right = 2 * i + 2;

    if (left < q->len && diless(q->data[left], q->data[smallest]))
        smallest = left;
    if (right < q->len && diless(q->data[right], q->data[smallest]))
        smallest = right;

    if (smallest != i) {
        di_swap(q, i, smallest);
        diq_heapify_down(q, smallest);
    }
}

static void diq_heapify_up(diqueue *q, size i) {
    while (i > 0) {
        size parent = (i - 1) / 2;
        if (!diless(q->data[i], q->data[parent])) {
            break;
        }
        di_swap(q, i, parent);
        i = parent;
    }
}

static inline void diq_push(diqueue *q, ditup val) {
    assert(q->len < q->cap);
    q->data[q->len] = val;
    diq_heapify_up(q, q->len);
    q->len++;
}

static inline ditup popl(diqueue *q) {
    assert(q->len > 0);
    ditup top = q->data[0];
    q->len--;
    if (q->len > 0) {
        q->data[0] = q->data[q->len];
        diq_heapify_down(q, 0);
    }
    return top;
}

static inline size ggo(const grid g, size idx, int diridx) {
    vec2 dir = DIRS[diridx];
    return idx + (dir.r * g.w) + dir.c;
}

void gprint(const grid g) {
    for (size r = 0; r < g.h; r++) {
        printf("%.*s\n", (int)g.w, g.cells + g.w * r);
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
        for (size glidx = 0; glidx < grid_lines.len; glidx++) {
            s8 line = grid_lines.data[glidx];
            memcpy(g.cells + glidx * g.w, line.data, line.len);
        }
        append_grid(&grids, g);
    }
    return grids;
}

i16list get_robot_starts(grid g, arena *perm) {
    i16list starts = new_i16list(20, 0, perm);
    for (size i = 0; i < glen(g); i++) {
        u8 c = g.cells[i];
        if ('@' == c) {
            append_i16(&starts, i);
        }
    }
    return starts;
}

i16list get_robot_ends(grid g, arena *perm) {
    i16list ends = new_i16list(20, 0, perm);
    for (size i = 0; i < glen(g); i++) {
        u8 c = g.cells[i];
        if ('S' == c) {
            append_i16(&ends, i);
        }
    }
    return ends;
}

static inline i32 gdist(const grid g, i16 idx1, i16 idx2) {
    i32 r1 = idx1 / g.w;
    i32 r2 = idx2 / g.w;
    i32 c1 = idx1 % g.w;
    i32 c2 = idx2 % g.w;
    return abs(r2 - r1) + abs(c2 - c1);
}

static inline i32 get_mmdist(grid g, i16 *idxs, i16list ends) {
    i32 mmdist = 0;
    for (size i = 0; i < ends.len; i++) {
        i16 idx = idxs[i];
        i16 end = ends.data[i];
        i32 mdist = gdist(g, idx, end);
        mmdist = mdist > mmdist ? mdist : mmdist;
    }
    return mmdist;
}

// borrowed and adapted from https://nullprogram.com/blog/2023/09/30/
typedef struct ditupset ditupset;
struct ditupset {
    ditupset *child[4];
    i16 *key;
};

static inline u64 hash(const i16 *idxs, i16 len) {
    u64 h = 0x10000;
    for (size i = 0; i < len; i++) {
        h ^= (u16)idxs[i];
        h *= 1111111111111111111u;
    }
    return h;
}

static inline b32 ditequals(const i16 *l1, const i16 *l2, i16 len) {
    return !memcmp(l1, l2, len * sizeof(i16));
}

b32 is_member(ditupset **m, i16 *key, i16 len) {
    for (u64 h = hash(key, len); *m; h <<= 2) {
        if (ditequals(key, (*m)->key, len)) {
            return 1;
        }
        m = &(*m)->child[h >> 62];
    }
    return 0;
}

b32 insert(ditupset **m, i16 *key, i16 len, arena *perm) {
    for (u64 h = hash(key, len); *m; h <<= 2) {
        if (ditequals(key, (*m)->key, len)) {
            return 0;
        }
        m = &(*m)->child[h >> 62];
    }
    *m = new (perm, ditupset, 1);
    (*m)->key = key;
    return 1;
}

static inline b32 is_target(const grid g, const ditup dit) {
    for (size i = 0; i < dit.len; i++) {
        i16 idx = dit.idxs[i];
        if ('S' != g.cells[idx]) {
            return 0;
        }
    }
    return 1;
}

static inline b32 valid_move(const grid g, const ditup dit, size di) {
    for (size i = 0; i < dit.len; i++) {
        i16 idx = dit.idxs[i];
        if ('#' != g.cells[ggo(g, idx, di)]) {
            return 1;
        }
    }
    return 0;
}

static inline ditup gen_new_pos(const grid g, const ditup pos, size di,
                                const i16list ends, arena *perm) {
    ditup new_pos = {0};
    new_pos.depth = pos.depth + 1;
    new_pos.idxs = new (perm, i16, pos.len);
    new_pos.len = pos.len;
    for (size i = 0; i < pos.len; i++) {
        i16 idx = pos.idxs[i];
        i16 new_idx = ggo(g, idx, di);
        if ('#' == g.cells[new_idx]) {
            new_idx = idx;
        }
        new_pos.idxs[i] = new_idx;
    }
    new_pos.mmdist = get_mmdist(g, new_pos.idxs, ends);
    return new_pos;
}

static inline b32 has_been_seen(ditupset *seen, const grid g, ditup p, size di,
                                const i16list ends, arena scratch) {
    ditup new_pos = gen_new_pos(g, p, di, ends, &scratch);
    return is_member(&seen, new_pos.idxs, new_pos.len);
}

i64 solve(const grid g, const i16list starts, const i16list ends,
          arena scratch) {
    ditupset *seen = 0;
    diqueue q = new_diqueue(8 * 1024 * 1024, &scratch);
    ditup start = {.depth = 0,
                   .idxs = starts.data,
                   .len = starts.len,
                   .mmdist = get_mmdist(g, starts.data, ends)};
    diq_push(&q, start);
    while (q.len) {
        ditup p = popl(&q);
        if(!insert(&seen,p.idxs, p.len, &scratch)) continue;
        if (is_target(g, p)) {
            return p.depth;
        }

        for (size di = 0; di < NDIRS; di++) {
            if (valid_move(g, p, di) &&
                !has_been_seen(seen, g, p, di, ends, scratch)) {
                ditup new_pos = gen_new_pos(g, p, di, ends, &scratch);
                diq_push(&q, new_pos);
            }
        }
    }
    assert(0 && "Failed to find Shelter");
    return -1;
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 80);
    arena scratch = arena_create(1024L * 1024L * 1024L * 1L);
    s8 input = read_input(argc, argv, &perm);
    timer t;
    timer_start(&t);
    s8list lines = get_lines(input, &perm);
    gridlist grids = parse_input(lines, &perm, scratch);
    i64 ans = 1;
    for (size gidx = 0; gidx < grids.len; gidx++) {
        grid g = grids.data[gidx];
        // gprint(g);
        i16list starts = get_robot_starts(g, &perm);
        i16list ends = get_robot_ends(g, &perm);
        printf("Grid len %zu, starts len %zu\n", glen(g), starts.len);
        i64 path_len = solve(g, starts, ends, scratch);
        printf("Grid: %zu  Dist: %lld\n", gidx, path_len);
        ans *= path_len;
    }
    printf("Answer: %lld\n", ans);

    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
