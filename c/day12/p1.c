#include "../timing.h"
#include "../util.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define NDIRS 4
#define COST_INF 0x7f7f7f7f7f7f7f7fLL

typedef struct {
    i64 tf_cost[NDIRS][NDIRS];
    i16 connects[NDIRS][NDIRS];
} gblock;

typedef gblock **grid;
typedef gblock gblockmap[128];

typedef struct {
    size r, c;
} vec2;

b32 vec2eq(vec2 p1, vec2 p2) { return p1.r == p2.r && p1.c == p2.c; }

typedef struct {
    i64 cost;
    size fdir;
    vec2 p;
} vc;

typedef struct {
    vc *data;
    size len;
    size cap;
} vcqueue;

vcqueue new_vcqueue(size cap, arena *a) {
    vcqueue q;
    q.len = 0;
    q.cap = cap;
    q.data = new (a, vc, cap);
    return q;
}

void vc_swap(vcqueue *q, size i, size j) {
    vc tmp = q->data[i];
    q->data[i] = q->data[j];
    q->data[j] = tmp;
}

static void heapify_down(vcqueue *q, size i) {
    size smallest = i;
    size left = 2 * i + 1;
    size right = 2 * i + 2;
    if (left < q->len && q->data[left].cost < q->data[smallest].cost) {
        smallest = left;
    }
    if (right < q->len && q->data[right].cost < q->data[smallest].cost) {
        smallest = right;
    }
    if (smallest != i) {
        vc_swap(q, i, smallest);
        heapify_down(q, smallest);
    }
}

static void heapify_up(vcqueue *q, size i) {
    while (i > 0) {
        size parent = (i - 1) / 2;
        if (q->data[i].cost >= q->data[parent].cost) {
            break;
        }
        vc_swap(q, i, parent);
        i = parent;
    }
}

static void push(vcqueue *q, vc val) {
    assert(q->len < q->cap);
    q->data[q->len] = val;
    heapify_up(q, q->len);
    q->len++;
}

static vc pop(vcqueue *q) {
    assert(q->len > 0);
    vc top = q->data[0];
    q->len--;
    if (q->len > 0) {
        q->data[0] = q->data[q->len];
        heapify_down(q, 0);
    }
    return top;
}

static const vec2 DIRS[4] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};
static i16 width;
static gblockmap levels[10];

void print_s8list(s8list sl) {
    for (size i = 0; i < sl.len; i++) {
        s8 s = sl.data[i];
        printf("%.*s\n", (int)s.len, s.data);
    }
}

static inline size reverse(size dir_idx) { return (dir_idx + 2) % NDIRS; }

s8ll gen_mundane_map(s8list lines, arena *perm, arena scratch) {
    s8ll mundane_map = {.len = 128, .data = new (perm, s8list, 128)};

    width = lines.data[2].len;
    printf("Width is %d\n", width);
    i32 nroomlines = width * 2 + 5;
    printf("Number of lines per room is %d\n", nroomlines);
    printf("Number of input lines is %zu\n", lines.len);
    assert(0 == (lines.len + 2) % nroomlines);
    for (size lidx = 0; lidx < lines.len; lidx += nroomlines) {
        s8 name_line = lines.data[lidx];
        s8list nltoks = splitws(name_line, &scratch);
        u8 room_key = nltoks.data[1].data[1];
        printf("Getting mundane map: %c\n", room_key);
        size room_start_idx = lidx + 3 + width;
        size room_end_idx = room_start_idx + width;
        s8list mundane_room = slice_s8l(lines, room_start_idx, room_end_idx);
        print_s8list(mundane_room);
        mundane_map.data[room_key] = mundane_room;
        putc('\n', stdout);
    }
    return mundane_map;
}

s8ll gen_recursive_map(s8list lines, arena *perm, arena scratch) {
    s8ll mundane_map = {.len = 128, .data = new (perm, s8list, 128)};

    width = lines.data[2].len;
    printf("Width is %d\n", width);
    i32 nroomlines = width * 2 + 5;
    printf("Number of lines per room is %d\n", nroomlines);
    printf("Number of input lines is %zu\n", lines.len);
    assert(0 == (lines.len + 2) % nroomlines);
    for (size lidx = 0; lidx < lines.len; lidx += nroomlines) {
        s8 name_line = lines.data[lidx];
        s8list nltoks = splitws(name_line, &scratch);
        u8 room_key = nltoks.data[1].data[1];
        printf("Getting recursive map: %c\n", room_key);
        size room_start_idx = lidx + 2;
        size room_end_idx = room_start_idx + width;
        s8list recursive_room = slice_s8l(lines, room_start_idx, room_end_idx);
        print_s8list(recursive_room);
        mundane_map.data[room_key] = recursive_room;
        putc('\n', stdout);
    }
    return mundane_map;
}

s8 gen_keys(s8list lines, arena *perm, arena scratch) {
    width = lines.data[2].len;
    printf("Width is %d\n", width);
    i32 nroomlines = width * 2 + 5;
    s8 keys = new_s8(lines.len / nroomlines + 1, 0, perm);
    printf("Number of lines per room is %d\n", nroomlines);
    printf("Number of input lines is %zu\n", lines.len);
    assert(0 == (lines.len + 2) % nroomlines);
    for (size lidx = 0; lidx < lines.len; lidx += nroomlines) {
        s8 name_line = lines.data[lidx];
        s8list nltoks = splitws(name_line, &scratch);
        u8 room_key = nltoks.data[1].data[1];
        append_u8(&keys, room_key);
    }
    printf("Keys: %.*s, len: %zu lines_len: %zu \n", (int)keys.len, keys.data,
           keys.len, lines.len);
    assert(keys.len == lines.len / nroomlines + 1);
    return keys;
}

static inline b32 valid(vec2 p) {
    return p.r >= 0 && p.r < width && p.c >= 0 && p.c < width;
}

static inline vec2 go(vec2 p, size diridx) {
    vec2 d = DIRS[diridx];
    return (vec2){.r = p.r + d.r, .c = p.c + d.c};
}

i16 gen_initial_path_len(s8list mroom, vec2 start, vec2 target, arena scratch) {
    vcqueue q = new_vcqueue(width * width, &scratch);
    vc startvc = {.p = start, .cost = 0};
    s8 seen = new_s8(width * width, width * width, &scratch);
    push(&q, startvc);
    while (q.len) {
        vc pos = pop(&q);
        if (seen.data[pos.p.r * width + pos.p.c]) {
            continue;
        }
        seen.data[pos.p.r * width + pos.p.c] = 1;
        if (vec2eq(pos.p, target)) {
            return pos.cost;
        }
        for (size di = 0; di < NDIRS; di++) {
            vec2 nextp = go(pos.p, di);
            if (valid(nextp) && mroom.data[nextp.r].data[nextp.c] == '.') {
                vc nextvc = {.p = nextp, .cost = pos.cost + 1};
                push(&q, nextvc);
            }
        }
    }
    return -1;
}

gblock gen_initial_block(s8list mroom, arena scratch) {
    gblock block = {0};
    vec2 doors[4] = {{0, width / 2},
                     {width / 2, width - 1},
                     {width - 1, width / 2},
                     {width / 2, 0}};
    for (size di_start = 0; di_start < NDIRS - 1; di_start++) {
        for (size di_end = di_start + 1; di_end < NDIRS; di_end++) {
            i64 cost = gen_initial_path_len(mroom, doors[di_start],
                                            doors[di_end], scratch);
            if (-1 == cost)
                continue;
            block.connects[di_start][di_end] = 1;
            block.connects[di_end][di_start] = 1;
            block.tf_cost[di_start][di_end] = cost;
            block.tf_cost[di_end][di_start] = cost;
        }
    }
    return block;
}

void fill_intial_block_map(s8ll mundane_map, s8 keys, gblockmap blockmap,
                           arena scratch) {
    for (size i = 0; i < keys.len; i++) {
        u8 key = keys.data[i];
        s8list mroom = mundane_map.data[key];
        blockmap[key] = gen_initial_block(mroom, scratch);
    }
}

void djikstra(const s8list rroom, const gblockmap map, i64list *costmap,
              vc start, arena scratch) {
    vcqueue q = new_vcqueue(costmap->len, &scratch);
    push(&q, start);
    while (q.len) {
        vc pos = pop(&q);
        i64 prior_cost =
            costmap->data[pos.p.r * width * NDIRS + pos.p.c * NDIRS + pos.fdir];
        if (pos.cost > prior_cost)
            continue;
        u8 key = rroom.data[pos.p.r].data[pos.p.c];
        gblock block = map[key];
        for (size di = 0; di < NDIRS; di++) {
            vec2 next_point = go(pos.p, di);
            if (valid(next_point) && block.connects[pos.fdir][di]) {
                i64 new_cost = pos.cost + block.tf_cost[pos.fdir][di] + 1;
                if (new_cost < costmap->data[next_point.r * width * NDIRS +
                                             next_point.c * NDIRS + reverse(di)]) {
                    costmap->data[next_point.r * width * NDIRS +
                                  next_point.c * NDIRS + reverse(di)] =
                        new_cost;
                    vc next_vc = {
                        .p = next_point, .cost = new_cost, .fdir = reverse(di)};
                    push(&q, next_vc);
                }
            }
        }
    }
}

i64 mini64(i64list l) {
    i64 min = COST_INF;
    size min_cost_idx = -1;
    for (size i = 0; i < l.len; i++) {
        i64 cand = l.data[i];
        min = cand < min ? cand : min;
        min_cost_idx = cand < min ? i : min_cost_idx;
    }
    return min_cost_idx;
}

gblock gen_block_level(s8list rroom, i32 level, arena scratch) {
    gblock block = {0};
    i64list costmap =
        new_i64list(width * width * NDIRS, width * width * NDIRS, &scratch);
    vec2 doors[4] = {{0, width / 2},
                     {width / 2, width - 1},
                     {width - 1, width / 2},
                     {width / 2, 0}};
    for (size di_start = 0; di_start < NDIRS - 1; di_start++) {
        memset(costmap.data, 0x7f, costmap.len * sizeof(costmap.data[0]));
        vc start_vc = {.p = doors[di_start], .cost = 0, .fdir = di_start};
        djikstra(rroom, levels[level - 1], &costmap, start_vc, scratch);
        for (size di_end = di_start + 1; di_end < NDIRS; di_end++) {
            size costs_start_idx =
                doors[di_end].r * width * NDIRS + doors[di_end].c * NDIRS;
            size costs_end_idx = costs_start_idx + NDIRS;
            i64list costs = slice_i64l(costmap, costs_start_idx, costs_end_idx);
            i64 mincost = COST_INF;
            for (size ent_di = 0; ent_di < costs.len; ent_di++) {
                size exit_di = di_end;
                i64 ent_cost = costs.data[ent_di];
                if (ent_cost < COST_INF) {
                    u8 key = rroom.data[doors[di_end].r].data[doors[di_end].c];
                    gblock exit_block = levels[level - 1][key];
                    u64 cost = ent_cost + exit_block.tf_cost[ent_di][exit_di];
                    if (cost < mincost &&
                        exit_block.connects[ent_di][exit_di]) {
                        mincost = cost;
                        block.connects[di_start][di_end] = 1;
                        block.connects[di_end][di_start] = 1;
                        block.tf_cost[di_start][di_end] = mincost;
                        block.tf_cost[di_end][di_start] = mincost;
                    }
                }
            }
        }
    }
    return block;
}

void set_level(s8ll recursive_map, s8 keys, i32 level, arena scratch) {
    for (size ki = 0; ki < keys.len; ki++) {
        u8 key = keys.data[ki];
        s8list rroom = recursive_map.data[key];
        levels[level][key] = gen_block_level(rroom, level, scratch);
    }
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 1024L * 4);
    arena scratch = arena_create(1024L * 1024L * 32);
    timer t;
    s8 input = read_input(argc, argv, &perm);
    s8list lines = get_lines(input, &perm);
    timer_start(&t);
    s8ll mundane_map = gen_mundane_map(lines, &perm, scratch);
    s8ll recursive_map = gen_recursive_map(lines, &perm, scratch);
    s8 keys = gen_keys(lines, &perm, scratch);
    fill_intial_block_map(mundane_map, keys, levels[0], scratch);
    for (size li = 1; li < countof(levels); li++) {
        set_level(recursive_map, keys, li, scratch);
        printf("T left to right cost at level %zu is %lld\n", li, levels[li]['T'].tf_cost[3][1]);
        timer_end(&t);
    }
    printf("Answer is: %lld\n", levels[9]['T'].tf_cost[3][1]);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
