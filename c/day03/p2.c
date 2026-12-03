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

i64 absi64(i64 n){
    if (n < 0) return -1 * n;
    return n;
}

i64 m_dist(point p1, point p2) {
    return absi64(p2.r - p1.r) + absi64(p2.c - p1.c);
}

int td_lr_cmp(const void *p1_ptr, const void *p2_ptr) {
    point p1 = *((point*)p1_ptr);
    point p2 = *((point*)p2_ptr);
    if (p1.r == p2.r){
        return (p1.c > p2.c) - (p1.c < p2.c);
    }
    return (p1.r > p2.r) - (p1.r < p2.r);
}

u8 get_item(s8list grid, size r, size c) {
    size nrows = grid.len, ncols = grid.data[0].len;
    if (r < 0 || r >= nrows) return '.';
    if (c < 0 || r >= ncols) return '.';
    return grid.data[r].data[c];
}


b32 is_square(point p1, point p2, point p3, point p4){
    point points[4] = {p1, p2, p3, p4};
    qsort(points, 4, sizeof(point), td_lr_cmp);
    if(
        m_dist(points[0], points[1]) ==
        m_dist(points[2], points[3]) ==
        m_dist(points[0], points[2]) ==
        m_dist(points[1], points[3])
      ) {
        return 1;
    }
    return 0;
}

i64 check_combos(point_list trees) {
    i64 nsquares = 0;
    for (size i = 0; i < trees.len - 3; i++){
        for (size j = i + 1; j < trees.len - 2; j++) {
            for (size k = j + 1; k < trees.len - 1; k++) {
                for (size l = k + 1; l < trees.len; l++) {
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
    arena perm = arena_create(1024L * 40);
    s8 input = read_input(argc, argv, &perm);
    s8list  lines = get_lines(input, &perm);

    timer t; 
    timer_start(&t);

    point_list trees = get_trees(lines, &perm);
    i64 nsquares = check_combos(trees);

    timer_print(&t, "computer_time", "ns");
    printf("Number of squares: %lld\n", nsquares);
    return 0;
}
