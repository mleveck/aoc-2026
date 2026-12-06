#include "../timing.h"
#include "../util.h"
#include <stdio.h>

typedef struct{
    i64 depth;
    i64 id;
} lsearch_pair;

typedef struct {
    size cap;
    size len;
    size head;
    size tail;
    lsearch_pair* data;
} lsqueue;

static inline lsqueue new_lsqueue(size cap, arena *a) {
    lsqueue q;
    q.len = 0;
    q.head = 0;
    q.tail = 0;
    q.cap = cap;
    q.data = new(a, lsearch_pair, cap);
    return q;
}

static inline lsearch_pair lspopleft (lsqueue* q) {
    assert(q->len > 0);
    lsearch_pair ret = q->data[q->head % q->cap];
    q->len--;
    q->head++; 
    return ret;
}

static inline void lspushq(lsqueue* q, lsearch_pair el) {
    assert (q->len <= q->cap);
    q->len++;
    q->data[q->tail % q->cap] = el;
    q->tail++;
}

void lsqueue_reset(lsqueue *q){
    q->len = 0;
    q->head = 0;
    q->tail = 0;
}

void seen_reset(s8 *seen){
    for (size i = 0; i < seen->len; i++) {
        seen->data[i] = 0;
    }
}

i64ll parse_input(s8list lines, arena *perm, arena scratch){
    i64ll conn_map = new_i64ll(10000, 10000, perm);
    for (size i = 0; i < conn_map.len; i++){
        i64list nlist = new_i64list(4, 0, perm);
        conn_map.data[i] = nlist;
    }

    for (size i = 0; i < lines.len; i++) {
        s8 line = lines.data[i];
        s8list ltoks = split(line, '-', &scratch);
        assert(2 == ltoks.len);
        s8 key_tok = ltoks.data[0];
        s8list ntoks = split(ltoks.data[1], ',', &scratch);
        assert(0 < ntoks.len && 5 > ntoks.len);
        i64 key = to_long(key_tok, scratch);
        for (size j = 0; j < ntoks.len; j++) {
            s8 ntok = ntoks.data[j];
            i64 neighbor = to_long(ntok, scratch);
            append_i64(&conn_map.data[key], neighbor);
            append_i64(&conn_map.data[neighbor], key);
        }
    }
    return conn_map;
}

i64 find_max_dist(const i64ll conn_map, lsqueue q, s8 seen) {
    i64 max_dist = INT64_MIN;
    while(q.len){
        lsearch_pair p = lspopleft(&q);
        if (seen.data[p.id]) continue;
        seen.data[p.id] = 1;
        max_dist = p.depth > max_dist ? p.depth : max_dist;
        i64list neighbors = conn_map.data[p.id];
        for (size i = 0; i < neighbors.len; i++) {
            i64 neighbor = neighbors.data[i];
            lspushq(&q, (lsearch_pair){.depth = p.depth + 1, neighbor});
        }
    }
    return max_dist;
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L *  800);
    arena scratch = arena_create(1024L * 800);
    s8 input = read_input(argc, argv, &perm);
    s8list lines = get_lines(input, &perm);
    timer t;
    timer_start(&t);

    i64 min_max_dist = INT64_MAX;
    i64 id_with_min_max_dist = -1;
    i64ll conn_map = parse_input(lines, &perm, scratch);
    s8 seen = new_s8(conn_map.len, conn_map.len, &perm);
    lsqueue q = new_lsqueue(1000, &perm);
    for (size id = 0; id < conn_map.len; id++) {
        i64list conns = conn_map.data[id];
        if (conns.len > 0) { // means actual id in the sparse map
            seen_reset(&seen);
            lsqueue_reset(&q);
            lsearch_pair init_pair = {.depth = 0, .id = id};
            lspushq(&q, init_pair);
            i64 max_depth_for_light = find_max_dist(conn_map, q, seen);
            if (max_depth_for_light < min_max_dist) {
                min_max_dist = max_depth_for_light;
                id_with_min_max_dist = id;
            }
        }
    }

    printf("Central light id is: %lld\n", id_with_min_max_dist);

    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
