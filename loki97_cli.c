#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "loki97.h"

static void print_usage(const char *prog) {
    fprintf(stderr,
        "Usage: %s -mode ecb|cbc|cfb1 -enc|-dec -key HEX [-iv HEX] [-in FILE] [-out FILE] [--nopad]\n"
        "Notes:\n"
        "  -key HEX: 32/48/64 hex chars => 128/192/256-bit key.\n"
        "  -iv  HEX: 32 hex chars (128-bit) required for CBC/CFB1.\n"
        "  ECB/CBC padding: PKCS#7 by default on encrypt; strip on decrypt. Use --nopad to disable.\n"
        , prog);
}

static int is_hex_string(const char *s) {
    if (s == NULL || *s == '\0') return 0;
    for (const char *p = s; *p; ++p) {
        char c = *p;
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'))) return 0;
    }
    return 1;
}

static int hex_nibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return 10 + (c - 'a');
    if (c >= 'A' && c <= 'F') return 10 + (c - 'A');
    return 0;
}

static void hex_to_bytes(const char *hex, unsigned char *out, size_t out_len) {
    size_t i;
    for (i = 0; i < out_len; ++i) {
        out[i] = (unsigned char)((hex_nibble(hex[2*i]) << 4) | hex_nibble(hex[2*i+1]));
    }
}

static unsigned char *read_file_all(const char *path, size_t *len_out) {
    FILE *f = path ? fopen(path, "rb") : stdin;
    if (!f) {
        fprintf(stderr, "Cannot open input '%s': %s\n", path ? path : "<stdin>", strerror(errno));
        return NULL;
    }
    unsigned char *buf = NULL;
    size_t cap = 0, len = 0;
    unsigned char tmp[4096];
    for (;;) {
        size_t n = fread(tmp, 1, sizeof(tmp), f);
        if (n > 0) {
            if (len + n > cap) {
                size_t new_cap = cap ? cap * 2 : 8192;
                while (len + n > new_cap) new_cap *= 2;
                unsigned char *nb = (unsigned char*)realloc(buf, new_cap);
                if (!nb) { free(buf); if (path) fclose(f); fprintf(stderr, "Out of memory\n"); return NULL; }
                buf = nb; cap = new_cap;
            }
            memcpy(buf + len, tmp, n);
            len += n;
        }
        if (n < sizeof(tmp)) {
            if (ferror(f)) { fprintf(stderr, "Read error: %s\n", strerror(errno)); free(buf); if (path) fclose(f); return NULL; }
            break;
        }
    }
    if (path) fclose(f); else fflush(f);
    *len_out = len;
    return buf;
}

static int write_file_all(const char *path, const unsigned char *buf, size_t len) {
    FILE *f = path ? fopen(path, "wb") : stdout;
    if (!f) {
        fprintf(stderr, "Cannot open output '%s': %s\n", path ? path : "<stdout>", strerror(errno));
        return 0;
    }
    size_t written = 0;
    while (written < len) {
        size_t n = fwrite(buf + written, 1, len - written, f);
        if (n == 0) { fprintf(stderr, "Write error: %s\n", strerror(errno)); if (path) fclose(f); return 0; }
        written += n;
    }
    if (path) fclose(f); else fflush(f);
    return 1;
}

static int pkcs7_pad(const unsigned char *in, size_t in_len, unsigned char **out, size_t *out_len) {
    size_t block = BLOCK_SIZE;
    size_t pad = block - (in_len % block);
    if (pad == 0) pad = block;
    size_t nlen = in_len + pad;
    unsigned char *buf = (unsigned char*)malloc(nlen);
    if (!buf) return 0;
    memcpy(buf, in, in_len);
    memset(buf + in_len, (int)pad, pad);
    *out = buf;
    *out_len = nlen;
    return 1;
}

static int pkcs7_unpad_inplace(unsigned char *buf, size_t *len_io) {
    if (*len_io == 0 || (*len_io % BLOCK_SIZE) != 0) return 0;
    unsigned char pad = buf[*len_io - 1];
    if (pad == 0 || pad > BLOCK_SIZE) return 0;
    size_t i;
    for (i = 0; i < pad; ++i) {
        if (buf[*len_io - 1 - i] != pad) return 0;
    }
    *len_io -= pad;
    return 1;
}

int main(int argc, char **argv) {
    const char *mode_str = NULL;
    const char *key_hex = NULL;
    const char *iv_hex = NULL;
    const char *in_path = NULL;
    const char *out_path = NULL;
    int do_encrypt = -1; /* 1 enc, 0 dec */
    int use_padding = 1;

    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-mode") == 0 && i + 1 < argc) { mode_str = argv[++i]; }
        else if (strcmp(argv[i], "-key") == 0 && i + 1 < argc) { key_hex = argv[++i]; }
        else if (strcmp(argv[i], "-iv") == 0 && i + 1 < argc) { iv_hex = argv[++i]; }
        else if (strcmp(argv[i], "-in") == 0 && i + 1 < argc) { in_path = argv[++i]; }
        else if (strcmp(argv[i], "-out") == 0 && i + 1 < argc) { out_path = argv[++i]; }
        else if (strcmp(argv[i], "-enc") == 0) { do_encrypt = 1; }
        else if (strcmp(argv[i], "-dec") == 0) { do_encrypt = 0; }
        else if (strcmp(argv[i], "--nopad") == 0) { use_padding = 0; }
        else if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) { print_usage(argv[0]); return 1; }
        else { fprintf(stderr, "Unknown arg: %s\n", argv[i]); print_usage(argv[0]); return 1; }
    }

    if (!mode_str || do_encrypt == -1 || !key_hex || !is_hex_string(key_hex)) {
        print_usage(argv[0]);
        return 1;
    }

    int mode = 0;
    if (strcmp(mode_str, "ecb") == 0 || strcmp(mode_str, "ECB") == 0) mode = MODE_ECB;
    else if (strcmp(mode_str, "cbc") == 0 || strcmp(mode_str, "CBC") == 0) mode = MODE_CBC;
    else if (strcmp(mode_str, "cfb1") == 0 || strcmp(mode_str, "CFB1") == 0) mode = MODE_CFB1;
    else { fprintf(stderr, "Invalid mode: %s\n", mode_str); return 1; }

    size_t key_hex_len = strlen(key_hex);
    int key_bits = 0;
    if (key_hex_len == 32) key_bits = 128;
    else if (key_hex_len == 48) key_bits = 192;
    else if (key_hex_len == 64) key_bits = 256;
    else { fprintf(stderr, "Key must be 32/48/64 hex chars.\n"); return 1; }

    if ((mode == MODE_CBC || mode == MODE_CFB1)) {
        if (!iv_hex) { fprintf(stderr, "-iv is required for CBC/CFB1 (32 hex chars).\n"); return 1; }
        if (!is_hex_string(iv_hex) || strlen(iv_hex) != 32) { fprintf(stderr, "IV must be 32 hex chars.\n"); return 1; }
    }
    if (mode == MODE_ECB && iv_hex && strlen(iv_hex) != 32) {
        fprintf(stderr, "If provided, IV must be 32 hex chars.\n");
        return 1;
    }

    size_t in_len = 0;
    unsigned char *in_buf = read_file_all(in_path, &in_len);
    if (!in_buf && in_len == 0) return 1;

    unsigned char *proc_buf = NULL;
    size_t proc_len = in_len;

    if ((mode == MODE_ECB || mode == MODE_CBC) && do_encrypt && use_padding) {
        if (!pkcs7_pad(in_buf, in_len, &proc_buf, &proc_len)) {
            free(in_buf);
            fprintf(stderr, "Padding failed\n");
            return 1;
        }
    } else {
        proc_buf = (unsigned char*)malloc(proc_len);
        if (!proc_buf) { free(in_buf); fprintf(stderr, "Out of memory\n"); return 1; }
        memcpy(proc_buf, in_buf, proc_len);
    }

    if ((mode == MODE_ECB || mode == MODE_CBC) && (!do_encrypt || !use_padding)) {
        if ((proc_len % BLOCK_SIZE) != 0) {
            free(in_buf); free(proc_buf);
            fprintf(stderr, "Input length must be multiple of %d bytes for %s without padding.\n", BLOCK_SIZE, mode==MODE_ECB?"ECB":"CBC");
            return 1;
        }
    }

    cipherInstance cipher;
    const char *iv_for_api = NULL;
    char zero_iv[33];
    if (mode == MODE_ECB) {
        if (iv_hex) iv_for_api = iv_hex; else { memset(zero_iv, '0', 32); zero_iv[32]='\0'; iv_for_api = zero_iv; }
    } else {
        iv_for_api = iv_hex;
    }
    int st = cipherInit(&cipher, (BYTE)mode, (char*)iv_for_api);
    if (st != TRUE) { free(in_buf); free(proc_buf); fprintf(stderr, "cipherInit failed: %d\n", st); return 1; }

    keyInstance keyinst;
    st = makeKey(&keyinst, do_encrypt ? DIR_ENCRYPT : DIR_DECRYPT, key_bits, (char*)key_hex);
    if (st != TRUE) { free(in_buf); free(proc_buf); fprintf(stderr, "makeKey failed: %d\n", st); return 1; }

    size_t out_len_bytes;
    if (mode == MODE_CFB1) {
        out_len_bytes = proc_len; /* bit length equals bytes*8 given to API */
    } else {
        out_len_bytes = proc_len;
    }
    unsigned char *out_buf = (unsigned char*)malloc(out_len_bytes + BLOCK_SIZE);
    if (!out_buf) { free(in_buf); free(proc_buf); fprintf(stderr, "Out of memory\n"); return 1; }

    if (do_encrypt) {
        if (mode == MODE_CFB1) st = blockEncrypt(&cipher, &keyinst, proc_buf, (int)(proc_len * 8), out_buf);
        else st = blockEncrypt(&cipher, &keyinst, proc_buf, (int)(proc_len * 8), out_buf);
    } else {
        if (mode == MODE_CFB1) st = blockDecrypt(&cipher, &keyinst, proc_buf, (int)(proc_len * 8), out_buf);
        else st = blockDecrypt(&cipher, &keyinst, proc_buf, (int)(proc_len * 8), out_buf);
    }

    if (st != TRUE) {
        fprintf(stderr, "Cipher operation failed: %d\n", st);
        free(in_buf); free(proc_buf); free(out_buf);
        return 1;
    }

    size_t final_len = out_len_bytes;
    if ((mode == MODE_ECB || mode == MODE_CBC) && !do_encrypt && use_padding) {
        if (!pkcs7_unpad_inplace(out_buf, &final_len)) {
            fprintf(stderr, "Invalid padding\n");
            free(in_buf); free(proc_buf); free(out_buf);
            return 1;
        }
    }

    if (!write_file_all(out_path, out_buf, final_len)) {
        free(in_buf); free(proc_buf); free(out_buf);
        return 1;
    }

    free(in_buf);
    free(proc_buf);
    free(out_buf);
    return 0;
}


