#include "../util.h"
#include "../timing.h"
#include <assert.h>

b32 validate_prog(s8 barcode, s8 prog){
    for(size ptr = 0; ptr < barcode.len; ptr++) {
        u8 el = barcode.data[ptr % barcode.len];
        u8 inst = prog.data[ptr % prog.len];
        if ('?' != el && el != inst) {
            return 0;
        }
    }
    return 1;
}

s8 get_alphabet(s8 barcode, arena *perm){
    s8 alphabet = new_s8(barcode.len, 0, perm);
    u8 alph_map[26] = {0};
    for (size i = 0; i < barcode.len; i++) {
        u8 color = barcode.data[i];
        if ('?' == color) continue;
        alph_map[color - 'a'] = 1;
    }
    for (size i = 0; i < 26; i++) {
        if(alph_map[i]) {
            append_u8(&alphabet, i + 'a');
        }
    }
    return alphabet;
}

b32 test_progs(s8 barcode, s8 alphabet, s8 prog, size prog_size) {
    if (prog.len == prog_size) {
            if(validate_prog(barcode, prog)){
            printf("Found solution prog: %.*s\n", (int)prog.len, prog.data);
            return 1;
        }
        return 0;
    }

    for (size j = 0; j < alphabet.len; j++) {
        u8 color = alphabet.data[j];
        append_u8(&prog, color);
        if (test_progs(barcode, alphabet, prog, prog_size)){
            return 1;
        }
        prog.len--;
    }
    return 0;
}

i64 find_min_prog_size(s8 barcode, s8 alphabet, arena scratch) {
    if (alphabet.len < 2) return 1;
    s8 prog = new_s8(1000, 0, &scratch);
    for(size prog_size = alphabet.len; prog_size <= barcode.len; prog_size++){
        if (test_progs(barcode, alphabet, prog, prog_size)){
            return prog_size;
        }
    }
    assert(0 &&"Couldn't find solution!");
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L * 1024L * 4);
    arena scratch = arena_create(1024L * 1024 * 4);
    s8 input = read_input(argc, argv, &perm);
    timer t; 
    timer_start(&t);
    s8list  barcodes = get_lines(input, &perm);

    i64 prog_size_sum = 0;
    for (size i = 0; i < barcodes.len; i++){
        s8 barcode = barcodes.data[i];
        s8 alphabet = get_alphabet(barcode, &perm);
        printf("Barcode: %.*s , Alphabet: %.*s\n", (int)barcode.len, barcode.data, (int)alphabet.len, alphabet.data);
        i64 min_prog_size = find_min_prog_size(barcode, alphabet, scratch);
        printf("Min prog size: %llu\n", min_prog_size);
        prog_size_sum += min_prog_size;
    }
    printf("Answer: %lld\n", prog_size_sum);



    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
