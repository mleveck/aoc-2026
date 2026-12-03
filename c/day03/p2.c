#include "../util.h"
#include "../timing.h"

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

static inline i64 absi64(i64 n){
    if (n < 0) return -1 * n;
    return n;
}

static inline i64 m_dist(point p1, point p2) {
    return absi64(p2.r - p1.r) + absi64(p2.c - p1.c);
}

static int td_lr_cmp(const void *p1_ptr, const void *p2_ptr) {
    point p1 = *((point*)p1_ptr);
    point p2 = *((point*)p2_ptr);
    if (p1.r == p2.r){
        return (p1.c > p2.c) - (p1.c < p2.c);
    }
    return (p1.r > p2.r) - (p1.r < p2.r);
}


b32 is_square(point p1, point p2, point p3, point p4){
    i64 tlr_dist = m_dist(p1, p2);
    i64 blr_dist = m_dist(p3, p4);
    i64 rtd_dist = m_dist(p1, p3);
    i64 ltd_dist = m_dist(p2, p4);
    i64 tl2br_corner_dist = m_dist(p1, p4);
    i64 bl2tr_corner_dist = m_dist(p3, p2);
    if(
        tl2br_corner_dist == bl2tr_corner_dist &&
        tlr_dist == blr_dist &&
        blr_dist == rtd_dist &&
        rtd_dist == ltd_dist
      ) {
            return 1;
        }
    return 0;
}

i64 check_combos(point_list trees) {
    qsort(trees.data, trees.len, sizeof(point), td_lr_cmp);
    i64 nsquares = 0;
    i64 iter_count = 0;
    for (size i = 0; i < trees.len - 3; i++){
        for (size j = i + 1; j < trees.len - 2; j++) {
            for (size k = j + 1; k < trees.len - 1; k++) {
                for (size l = k + 1; l < trees.len; l++) {
                    iter_count++;
                    if (0 == iter_count % 100000000) {
                        printf("Checking combo %lld\n", iter_count);
                    }
                    if(is_square(
                                trees.data[i],
                                trees.data[j],
                                trees.data[k],
                                trees.data[l]
                                )
                      ){
                        nsquares++;
                    }
                }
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

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 1024L * 4);
    s8 input = read_input(argc, argv, &perm);
    s8list  lines = get_lines(input, &perm);

    timer t; 
    timer_start(&t);

    point_list trees = get_trees(lines, &perm);
    printf("num trees: %zu\n", trees.len);
    i64 nsquares = check_combos(trees);

    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    printf("Number of squares: %lld\n", nsquares);
    return 0;
}
