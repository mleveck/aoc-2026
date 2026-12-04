#include "../util.h"
#include "../timing.h"

// solution that is like Jonathan's
// day03 % ../benchmark.sh ./p2_2 input.txt --warmup 20 --runs 200
// Benchmarking: ./p2_2 input.txt
// Warmup: 20 runs, Benchmark: 200 runs
//
// Results:
// ========
//
// computer_time:  (200 runs)
//   Min:      103.417 us
//   Median:   114.084 us
//   Mean:     116.378 us  +/- 12.359
//   p95:      127.416 us
//   Max:      226.625 us

typedef struct {
    i64 r; 
    i64 c;
} point;

typedef struct {
    point *data;
    size len;
} point_list;

static inline point_list new_point_list(size cap, size len, arena* a){
    point_list l = {0};
    l.len = len;
    l.data = new(a, point, cap);
    return l;
}

static inline void append_point(point_list *l, point p){
    l->data[l->len++] = p;
}

typedef struct {
    point_list *data;
    size len;
} point_ll;

static inline point_ll new_point_ll(size cap, size len, arena* a){
    point_ll l = {0};
    l.len = len;
    l.data = new(a, point_list, cap);
    return l;
}

static inline void append_point_list(point_ll *l, point_list pl){
    l->data[l->len++] = pl;
}

static int lr_cmp(const void *p1_ptr, const void *p2_ptr) {
    point p1 = *((point*)p1_ptr);
    point p2 = *((point*)p2_ptr);
    return (p1.r > p2.r) - (p1.r < p2.r);
}

static inline b32 is_tree(s8list grid, size r, size c) {
    size nrows = grid.len, ncols = grid.data[0].len;
    if (r < 0 || r >= nrows) return 0;
    if (c < 0 || c >= ncols) return 0;
    return '#' == grid.data[r].data[c];
}

i64 check_combos(point_list trees, s8list grid, point_ll col_trees) {
    i64 nsquares = 0;
    qsort(trees.data, trees.len, sizeof(point), lr_cmp);
    for (size i = 0; i < trees.len; i++){
        point tree1 = trees.data[i];
        for (size j = tree1.c + 1; j < col_trees.len; j++) {
            point_list col = col_trees.data[j];
            for (size k = 0; k < col.len; k++) {
                point tree2 = col.data[k];
                i64 dr = tree2.r - tree1.r, dc = tree2.c - tree1.c;
                if (dr < 0) continue; // count each square once: dr >= 0, dc > 0
                i64 r3 = tree1.r + dc;
                i64 c3 = tree1.c - dr;
                i64 r4 = tree2.r + dc;
                i64 c4 = tree2.c - dr;
                if (is_tree(grid, r3, c3) && is_tree(grid, r4, c4)) nsquares++;
            }
        }
    }
    return nsquares;
}

point_list get_trees(s8list grid, arena *perm) {
    size nrows = grid.len, ncols = grid.data[0].len;
    point_list trees = new_point_list(nrows * ncols, 0, perm);
    for (size r = 0; r < nrows; r++) {
        for (size c = 0; c < ncols; c++) {
            if ('#' == grid.data[r].data[c]) {
                append_point(&trees, (point){.r=r, .c=c});
            }
        }
    }
    return trees;
}

point_ll get_col_trees(point_list trees, size nrows, size ncols, arena *perm) {
    point_ll col_list = new_point_ll(ncols, 0, perm);
    for (size i = 0; i < ncols; i++) {
        append_point_list(&col_list, new_point_list(nrows, 0, perm));
    }
    for (size i = 0; i < trees.len; i++){
        point tree = trees.data[i];
        append_point(&col_list.data[tree.c], tree);
    }
    return col_list;
}

int main(int argc, char **argv) {
    timer t; 
    timer_start(&t);
    arena perm = arena_create(1024L * 1024L * 4);
    timer_pause(&t);
    s8 input = read_input(argc, argv, &perm);
    timer_resume(&t);
    s8list  lines = get_lines(input, &perm);

    size nrows = lines.len, ncols = lines.data[0].len;
    point_list trees = get_trees(lines, &perm);
    point_ll col_trees = get_col_trees(trees, nrows, ncols, &perm); 
    i64 nsquares = check_combos(trees, lines, col_trees);

    timer_end(&t);
    timer_print(&t, "computer_time", "us");
    printf("Number of squares: %lld\n", nsquares);
    return 0;
}
