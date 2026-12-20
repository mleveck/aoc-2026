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

//static inline size rc2idx(grid g, size r, size c) { return r * g.w + c; }

typedef struct {
    i64 depth, idx;
} dipair;

typedef struct {
    size cap;
    size len;
    size head;
    size tail;
    dipair* data;
} diqueue;

static inline diqueue new_iqueue(size cap, arena *a) {
    diqueue q;
    q.len = 0;
    q.head = 0;
    q.tail = 0;
    q.cap = cap;
    q.data = new(a, dipair, cap);
    return q;
}

static inline dipair popl (diqueue* q) {
    assert(q->len > 0);
    dipair ret = q->data[q->head % q->cap];
    q->len--;
    q->head++; 
    return ret;
}

static inline void push(diqueue* q, dipair pair) {
    assert (q->len <= q->cap);
    q->len++;
    q->data[q->tail % q->cap] = pair;
    q->tail++;
}
static inline size ggo(grid g, size idx, int diridx) {
    vec2 dir = DIRS[diridx];
    return idx + (dir.r * g.w) + dir.c;
}

void gprint(grid g) {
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

i64list get_robot_starts(grid g, arena *perm) {
    i64list starts = new_i64list(20, 0, perm);
    for(size i = 0; i < glen(g); i++){
        u8 c = g.cells[i];
        if('@' == c) {
            append_i64(&starts, i);
        }
    }
    return starts;
}

i64 solve(grid g, size sidx, arena scratch){
    s8 seen = new_s8(glen(g), 0, &scratch);
    diqueue q = new_iqueue(glen(g),&scratch);
    push(&q, (dipair){.depth=0, .idx=sidx});
    while (q.len) {
        dipair p = popl(&q);
        if(seen.data[p.idx]) {
            continue;
        }
        seen.data[p.idx] = 1;
        if('S' == g.cells[p.idx]) {
            return p.depth;
        }
        for(size di = 0; di < NDIRS; di++){
            size nidx = ggo(g, p.idx, di);
            u8 nval = g.cells[nidx];
            if ('#' != nval) {
                push(&q, (dipair){.depth=p.depth + 1, .idx=nidx});
            }
        }
    }
    assert(0 && "Failed to find Shelter");
    return -1;
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 80);
    arena scratch = arena_create(1024L * 80);
    s8 input = read_input(argc, argv, &perm);
    timer t;
    timer_start(&t);
    s8list lines = get_lines(input, &perm);
    gridlist grids = parse_input(lines, &perm, scratch);
    i64 ans = 1;
    for (size gidx = 0; gidx < grids.len; gidx++){
        grid g = grids.data[gidx];
        //gprint(g);
        i64list starts = get_robot_starts(g, &perm);
        printf("Grid len %lld, starts len %zu\n", glen(g), starts.len);
        i64 gans = 0;
        for(size sidx = 0; sidx < starts.len; sidx++){
            i64 start = starts.data[sidx];
            i64 path_len = solve(g, start, scratch);
            // printf("Grid: %zu Start: %lld Dist: %lld\n", gidx, start, path_len);
            gans += path_len;
        }
        ans *= gans;
    }
    printf("Answer: %lld\n", ans);

    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
