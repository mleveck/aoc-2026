#include "../util.h"
#include "../timing.h"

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

s8 concat_barcodes(s8list barcodes, arena * perm) {
    size barcode_len = 0;
    for (size i = 0; i < barcodes.len; i++){
        s8 line = barcodes.data[i];
        barcode_len += line.len;
    }
    s8 barcode = new_s8(barcode_len, 0, perm);
    for (size i = 0; i < barcodes.len; i++) {
        s8 line = barcodes.data[i];
        for (size j = 0; j < line.len; j++){
            u8 c = line.data[j];
            append_u8(&barcode, c);
        }
    }
    return barcode;
}

b32 validate_prog_len(s8 barcode, i64 prog_len, arena scratch){
    s8 prog = new_s8(prog_len, prog_len, &scratch);
    for (size i = 0; i < prog.len; i ++ ) {
        if ('?' != barcode.data[i]) {
            prog.data[i] = barcode.data[i];
        }
    }
    for (size i = prog.len; i < barcode.len; i++) {
        u8 bc_char = barcode.data[i];
        if ('?' == bc_char) continue;
        size prg_idx_req = i % prog.len;
        if (prog.data[prg_idx_req] && prog.data[prg_idx_req] != bc_char){
            return 0;
        }
        prog.data[prg_idx_req] = bc_char;
    }
    printf("Found solution prog: %.*s\n", (int)prog.len, prog.data);
    return 1;
}

int main(int argc, char **argv) {
    arena perm = arena_create(1024L *  400);
    arena scratch = arena_create(1024L *  40);
    s8 input = read_input(argc, argv, &perm);
    timer t; 
    timer_start(&t);
    s8list  barcodes = get_lines(input, &perm);
    s8 barcode = concat_barcodes(barcodes, &perm);
    s8 alphabet = get_alphabet(barcode, &perm);
    printf("Barcode: %.*s\n", (int) barcode.len, barcode.data);
    for (size prog_len = alphabet.len; prog_len <= barcode.len; prog_len++) {
        if (validate_prog_len(barcode, prog_len, scratch)) {
            printf("Shortest program len %zu\n", prog_len);
            break;
        }
    }
    timer_end(&t);
    timer_print(&t, "computer_time", "ms");
    return 0;
}
