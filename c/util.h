#ifndef AOC_UTILS_H
#define AOC_UTILS_H

#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Stealing from https://nullprogram.com/blog/2023/10/08/
typedef uint8_t u8;
typedef int8_t  i8;
typedef int16_t i16;
typedef int32_t b32;
typedef int32_t i32;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef long long i64;
typedef float f32;
typedef double f64;
typedef uintptr_t uptr;
typedef char byte;
typedef ptrdiff_t size;
typedef size_t usize;

// Helper Macros
#define countof(a) (size)(sizeof(a) / sizeof(*(a)))
#define lengthof(s) (countof(s) - 1)

// Strings
#define s8(s)                                                                  \
    (s8) { (u8 *)s, lengthof(s) }

typedef struct {
    u8 *data;
    size len;
} s8;

// Arena
// Stolen from https://nullprogram.com/blog/2023/09/27/
typedef struct arena {
    u8 *beg;
    u8 *end;
} arena;

static inline arena arena_create(size cap) {
    arena a = {0};
    a.beg = (u8 *)malloc(cap);
    a.end = a.beg ? a.beg + cap : 0;
    return a;
}

static inline void *alloc(arena *a, ptrdiff_t size, ptrdiff_t align,
                          ptrdiff_t count) {
    ptrdiff_t padding = -(uintptr_t)a->beg & (align - 1);
    ptrdiff_t available = a->end - a->beg - padding;
    if (available < 0 || count > available / size) {
        perror("ran out of memory\n");
        abort(); // one possible out-of-memory policy
    }
    void *p = a->beg + padding;
    a->beg += padding + count * size;
    return memset(p, 0, count * size);
}

#define new(a, t, n) (t *)alloc(a, sizeof(t), _Alignof(t), n)

static inline u8 *tocstr(s8 str, arena *a) {
    u8 *cstr = new (a, u8, str.len + 1);
    memcpy(cstr, str.data, str.len);
    cstr[str.len] = '\0';
    return cstr;
}

static inline s8 tos8(char *cstr, arena *a) {
    size len = strlen(cstr);
    u8 *strdata = new (a, u8, len);
    memcpy(strdata, cstr, len);
    return (s8){.data = strdata, .len = len};
}

// File stuff
static inline size fsize(FILE *f) {
    if (0 != fseek(f, 0, SEEK_END)) {
        return -1;
    }
    size len = ftell(f);
    fseek(f, 0, 0);
    return len > 0 ? len : -1;
}

// Todo change fname to s8 and make conversion to cstr helper
static inline s8 slurp(const char *fname, arena *perm) {
    s8 fstr = (s8){.data = NULL, .len = -1};
    FILE *f = fopen(fname, "r");
    size flen = -1;
    u8 *fbuf = NULL;
    // TODO get better error differentiation
    if (!f) {
        puts("couldn't open file");
        goto RET;
    }

    flen = fsize(f);
    if (flen < 0) {
        puts("File size less than 0");
        goto CLEANUP;
    }

    fbuf = new (perm, u8, flen);
    size rsize;
    if ((rsize = fread(fbuf, 1, flen, f)) != flen) {
        // printf("fread was %td\n", rsize);
        fstr = (s8){.data = NULL, .len = -1};
        goto CLEANUP;
    }
    fstr = (s8){.data = fbuf, .len = flen};
CLEANUP:
    fclose(f);
RET:
    return fstr;
}

typedef struct i16list {
    i16 *data;
    size len;
} i16list;

typedef struct i32list {
    i32 *data;
    size len;
} i32list;

typedef struct i64list {
    i64 *data;
    size len;
} i64list;

static inline i64list new_i64list(size cap, size len, arena* a){
    i64list l = {0};
    l.len = len;
    l.data = new(a, i64, cap);
    return l;
}

static inline void append_i64(i64list *l, i64 num){
    l->data[l->len++] = num;
}

static inline i16list new_i16list(size cap, size len, arena* a){
    i16list l = {0};
    l.len = len;
    l.data = new(a, i16, cap);
    return l;
}

static inline void append_i16(i16list *l, i16 num){
    l->data[l->len++] = num;
}

static inline i64 sum(i64list list) {
    i64 res = 0;
    for (usize i = 0; i < list.len; i++) {
        res += list.data[i];
    }
    return res;
}

static inline i64 product(i64list list) {
    i64 res = 1;
    for (usize i = 0; i < list.len; i++) {
        res *= list.data[i];
    }
    return res;
}

static inline i32 prodi32(i32list list) {
    i32 res = 1;
    for (usize i = 0; i < list.len; i++) {
        res *= list.data[i];
    }
    return res;
}

typedef struct i64ll {
    i64list *data;
    size len;
} i64ll;

typedef struct s8list {
    s8 *data;
    size len;
} s8list;

typedef struct s8ll {
    s8list *data;
    size len;
} s8ll;

static inline i64ll new_i64ll(size cap, size len, arena *a){
    i64ll l = {0};
    l.len = len;
    l.data = new(a, i64list, cap);
    return l;
}

static inline void append_i64l(i64ll* ll, i64list l) {
    ll->data[ll->len++] = l;
}

static inline s8 new_s8(size cap, size len, arena *a) {
    s8 str = {0};
    str.len = len;
    str.data = new(a, u8, cap);
    return str;
}

static inline void append_u8(s8 *s, u8 c) {
    s->data[s->len++] = c;
}

static inline s8 dup_s8(s8 src, arena *a) {
    s8 dst = new_s8(src.len, src.len, a);
    if (src.len > 0) memcpy(dst.data, src.data, dst.len*sizeof(u8));
    return dst;
}

static inline s8list new_s8list(size cap, size len, arena *a){
    s8list sl;
    sl.len = len;
    sl.data = new(a, s8, cap);
    return sl;
}

static inline void append_s8(s8list* sl, s8 s){
    sl->data[sl->len++] = s;
}

static inline i32 s8cmp(const void *s1ptr, const void *s2ptr) {
    s8 s1 = *(s8 *)s1ptr;
    s8 s2 = *(s8 *)s2ptr;
    size minlen = s1.len < s2.len ? s1.len : s2.len;
    int cmp;
    if ((cmp = memcmp(s1.data, s2.data, minlen)))
        return cmp;
    return s1.len - s2.len;
    return 0;
}

int i64cmp (const void *n1_ptr, const void *n2_ptr) {
    i64 n1 = *(i64*)n1_ptr;
    i64 n2 = *(i64*)n2_ptr;
    return (n1 > n2) - (n1 < n2);
}

static inline b32 s8equals(s8 s1, s8 s2) { return (s1.len == s2.len && !memcmp(s1.data, s2.data, s1.len)); }

static inline b32 in_s8l(s8list sl, s8 key) {
    for (size i = 0; i < sl.len; i++) {
        s8 el = sl.data[i];
        if (s8equals(el, key))
            return 1;
    }
    return 0;
}
static inline b32 in_i64list(i64list l, i64 key) {
    for (size i = 0; i < l.len; i++) {
        i64 el = l.data[i];
        if (el == key) return 1;
    }
    return 0;
}

static inline size idx_of_s8l(s8list sl, s8 key) {
    for (size i = 0; i < sl.len; i++) {
        s8 el = sl.data[i];
        if (s8equals(el, key))
            return i;
    }
    return -1;
}

static inline size idx_of_s8l_sorted(s8list sl, s8 key) {
    i64 start = 0;
    i64 end = sl.len - 1;
    while (start <= end) {
        i64 mid = start + (end - start) / 2;
        s8 el = sl.data[mid];
        i32 cmp = s8cmp(&key, &(el));
        if (cmp == 0) {
            return mid;
        }
        if (cmp < 0) {
            end = mid - 1;
        } else {
            start = mid + 1;
        }
    }
    return -1;
}

static inline s8list split(s8 text, u8 delim, arena *perm) {
    u8 *start = text.data;
    size num_lines = 0;
    s8list lines = (s8list){.data = NULL, .len = num_lines};
    for (int i = 0; i <= text.len; i++) {
        if (i == text.len || text.data[i] == delim) {
            s8 *str = new (perm, s8, 1);
            str->data = start;
            str->len = &text.data[i] - start;
            start = &text.data[i] + 1;
            if (num_lines == 0) {
                lines.data = str;
            }
            num_lines++;
        }
    }
    lines.len = num_lines;
    // printf("Lines length = %td\n", lines.len);
    return lines;
}

static inline s8list splitws(s8 str, arena *perm) {
    usize start;
    size token_count = 0;
    usize i = 0;
    s8list tokens = (s8list){.data = NULL, .len = token_count};
    while (i < str.len) {
        while (i < str.len && isspace(str.data[i])) {
            i++;
        }
        start = i;
        while (i < str.len && !isspace(str.data[i])) {
            i++;
        }
        usize end = i;
        if (start < end) {
            s8 *token = new (perm, s8, 1);
            token->data = &str.data[start];
            token->len = end - start;
            if (token_count == 0) {
                tokens.data = token;
            }
            token_count++;
        }
    }
    tokens.len = token_count;
    return tokens;
}

static inline s8 stripws(s8 str) {
    size i = 0;
    while (i < str.len && isspace(str.data[i])) {
        i++;
    }

    usize start = i;

    while (i < str.len && !isspace(str.data[i])) {
        i++;
    }
    usize end = i;
    return (s8){.data = &str.data[start], .len = end - start};
}

static inline void reverse_s8(s8 str) {
    size start = 0;
    size end = str.len - 1;
    while (end > start) {
        u8 tmp = str.data[start];
        str.data[start] = str.data[end];
        str.data[end] = tmp;
        start++;
        end--;
    }
}

static inline s8 reversed_s8(s8 str, arena *a) {
    s8 revs8 = {.data = new (a, u8, str.len), .len = str.len};
    size start = 0;
    size end = str.len - 1;
    while (end >= start) {
        revs8.data[start] = str.data[end];
        revs8.data[end] = str.data[start];
        start++;
        end--;
    }
    return revs8;
}

static inline s8list get_lines(s8 text, arena *perm) {
    s8list lines = split(text, '\n', perm);
    // if ends in newline don't have an empty last element
    // matches python splitlines()
    if (lines.data[lines.len - 1].len == 0) {
        lines.len -= 1;
    }
    return lines;
}

static inline s8 slice(s8 str, usize start, usize end) {
    return (s8){
        .data = &str.data[start],
        .len = (size)(str.len <= end ? str.len - start : (size)end - start)};
}

static inline s8list slice_s8l(s8list strl, size start, size end) {
    return (s8list){
        .data = &strl.data[start],
        .len = (size)(strl.len < end ? strl.len - start : end - start)};
}

static inline i64 to_long(s8 str, arena scratch) {
    u8 *cstr = tocstr(str, &scratch);
    char *endptr;
    errno = 0;
    i64 num = strtoll((char *)cstr, &endptr, 10);
    if ((char *)cstr == endptr || errno == ERANGE || *endptr != '\0') {
        fprintf(stderr, "Error parsing integer or out of bounds parsing %s.\n",
                cstr);
        exit(1);
    }
    if (*endptr != '\0') {
        fprintf(stderr,
                "Parsed error for %s.  Terminated parsing on unexpected "
                "character %d\n",
                cstr, *endptr);
    }
    return num;
}

static inline f64 to_f64(s8 str, arena scratch) {
    u8 *cstr = tocstr(str, &scratch);
    char *endptr;
    errno = 0;
    f64 num = strtod((char *)cstr, &endptr);
    if ((char *)cstr == endptr || errno == ERANGE || *endptr != '\0') {
        fprintf(stderr, "Error parsing integer or out of bounds parsing %s.\n",
                cstr);
        exit(1);
    }
    if (*endptr != '\0') {
        fprintf(stderr,
                "Parsed error for %s.  Terminated parsing on unexpected "
                "character %d\n",
                cstr, *endptr);
    }
    return num;
}

typedef struct {
    u32 *data;
    size len;
} u32list;

u32list new_u32list(size cap, size len, arena *a) {
    u32list l;
    l.len = len;
    l.data = new (a, u32, cap);
    return l;
}

void append_u32(u32list *l, u32 num) { l->data[l->len++] = num; }

static inline u32list slice_u32l(u32list l, size start, size end) {
    return (u32list){
        .data = &l.data[start],
        .len = (size)(l.len < end ? l.len - start : end - start)};
}

static inline i64list slice_i64l(i64list l, size start, size end) {
    return (i64list){
        .data = &l.data[start],
        .len = (size)(l.len < end ? l.len - start : end - start)};
}

static inline u32 to_u32(s8 str, arena scratch) {
    u8 *cstr = tocstr(str, &scratch);
    char *endptr;
    errno = 0;
    u32 num = strtoul((char *)cstr, &endptr, 10);
    if ((char *)cstr == endptr || errno == ERANGE || *endptr != '\0') {
        fprintf(stderr, "Error parsing integer or out of bounds parsing %s.\n",
                cstr);
        exit(1);
    }
    if (*endptr != '\0') {
        fprintf(stderr,
                "Parsed error for %s.  Terminated parsing on unexpected "
                "character %d\n",
                cstr, *endptr);
    }
    return num;
}

static inline i32 to_i32(s8 str, arena scratch) {
    u8 *cstr = tocstr(str, &scratch);
    char *endptr;
    errno = 0;
    i32 num = strtol((char *)cstr, &endptr, 10);
    if ((char *)cstr == endptr || errno == ERANGE || *endptr != '\0') {
        fprintf(stderr, "Error parsing integer or out of bounds parsing %s.\n",
                cstr);
        exit(1);
    }
    if (*endptr != '\0') {
        fprintf(stderr,
                "Parsed error for %s.  Terminated parsing on unexpected "
                "character %d\n",
                cstr, *endptr);
    }
    return num;
}


typedef struct {
    f64 *data;
    size len;
} f64list;

typedef struct {
    i32list *data;
    size len;
} i32ll;

static inline i32list new_i32list(size cap, size len, arena *a) {
    i32list l = {0};
    l.len = len;
    l.data = new (a, i32, cap);
    return l;
}

static inline f64list new_f64list(size cap, size len, arena *a) {
    f64list l = {0};
    l.len = len;
    l.data = new (a, f64, cap);
    return l;
}

static inline void append_f64(f64list *l, f64 num) { l->data[l->len++] = num; }

static inline void append_i32(i32list *l, i32 num) { l->data[l->len++] = num; }

static inline i32ll new_i32ll(size cap, size len, arena *a) {
    i32ll ll = {0};
    ll.len = len;
    ll.data = new (a, i32list, cap);
    return ll;
}

static inline void append_i32list(i32ll *ll, i32list l) { ll->data[ll->len++] = l; }

typedef struct c64 {
    size r;
    size c;
} c64;

static inline c64 cadd(c64 c1, c64 c2) {
    return (c64){c1.r + c2.r, c1.c + c1.c};
}

typedef struct g64 {
    i64list *data;
    size len;
} g64;

s8 read_input(int argc, char **argv, arena *perm) {
    char *input_fname = argc > 1 ? argv[1] : "sample_input.txt";
    s8 ftext = slurp(input_fname, perm);
    if (ftext.len < 0) {
        fprintf(stderr, "Couldn't open file %s\n", input_fname);
        exit(1);
    }
    return ftext;
}

i64 combinations(i64 n, i64 r) { // from Gemini
    if (r < 0 || r > n) {
        return 0; // Invalid input for combinations
    }
    if (r == 0 || r == n) {
        return 1; // Base case: nC0 or nCn is always 1
    }
    if (r > n / 2) { // Optimization: C(n,r) = C(n, n-r)
        r = n - r;
    }

    i64 res = 1;
    for (int i = 1; i <= r; ++i) {
        res = res * (n - i + 1) / i;
    }
    return res;
}

void print_binary(u32 num) { // From Gemini
    int num_bits = 8;

    for (int i = num_bits - 1; i >= 0; i--) {
        printf("%d", (num >> i) & 1);

        if (i % 4 == 0 && i != 0) {
            printf(" ");
        }
    }
}

typedef struct {
    size cap;
    size len;
    size head;
    size tail;
    s8* data;
} queue;

static inline queue new_queue(size cap, arena *a) {
    queue q;
    q.len = 0;
    q.head = 0;
    q.tail = 0;
    q.cap = cap;
    q.data = new(a, s8, cap);
    return q;
}

static inline s8 popleft (queue* q) {
    assert(q->len > 0);
    s8 ret = q->data[q->head % q->cap];
    q->len--;
    q->head++; 
    return ret;
}

static inline void pushq(queue* q, s8 el) {
    assert (q->len <= q->cap);
    q->len++;
    q->data[q->tail % q->cap] = el;
    q->tail++;
}
#endif
