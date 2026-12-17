// RAID 5 disk simulator
// splits a regular disk into N raid disks w/ rotating parity

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// convert one hex char to its value, -1 if not hex
static int hexval(int c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

int main(int argc, char **argv)
{
    // need at least B, J, input, K, and one disk
    if (argc < 6) {
        fprintf(stderr, "usage: %s B J input K disk0 ... diskN-1\n", argv[0]);
        return 1;
    }
    long B = atol(argv[1]);   // block size
    long J = atol(argv[2]);   // regular disk size
    const char *in_path = argv[3];
    long K = atol(argv[4]);   // size of each raid disk
    int N = argc - 5;         // whatever's left is the output disks
    if (B <= 0 || J < 0 || K <= 0) return 1;

    // load the whole regular disk into memory (calloc so missing bytes = 0)
    unsigned char *disk = calloc(J ? J : 1, 1);
    if (!disk) return 1;
    FILE *in = fopen(in_path, "r");
    if (!in) { perror(in_path); return 1; }

    // read two hex chars at a time into one byte, skip newlines etc
    long n = 0;
    int c, hi = -1;
    while (n < J && (c = fgetc(in)) != EOF) {
        int v = hexval(c);
        if (v < 0) continue;
        if (hi < 0) hi = v;
        else { disk[n++] = (unsigned char)((hi << 4) | v); hi = -1; }
    }
    fclose(in);

    // open all the output disks up front
    FILE **out = malloc(sizeof(FILE *) * N);
    for (int d = 0; d < N; d++) {
        out[d] = fopen(argv[5 + d], "w");
        if (!out[d]) { perror(argv[5 + d]); return 1; }
    }

    static const char hex[] = "0123456789abcdef";
    unsigned char *blk = malloc(B);   // current data block
    unsigned char *par = malloc(B);   // running xor for parity
    char *line = malloc(2 * B);       // hex text buffer for one block
    long stripes = K / B;             // each disk holds K/B blocks
    long next = 0;                    // next block # from the regular disk

    for (long s = 0; s < stripes; s++) {
        // parity starts on the last disk and moves left each stripe
        int pd = (int)((N - 1) - (s % N));
        memset(par, 0, B);

        // data goes on the disks right after parity, wrapping around
        // (that's why stripe 1 with 4 disks is 4 5 P1 3)
        for (int i = 0; i < N - 1; i++) {
            int d = (pd + 1 + i) % N;
            long off = next * B;
            next++;
            for (long b = 0; b < B; b++) {
                long p = off + b;
                blk[b] = p < J ? disk[p] : 0;   // pad with zeros past the end
                par[b] ^= blk[b];
                line[2 * b] = hex[blk[b] >> 4];
                line[2 * b + 1] = hex[blk[b] & 0xf];
            }
            fwrite(line, 1, 2 * B, out[d]);
        }

        // write parity block = xor of the rest of the stripe
        for (long b = 0; b < B; b++) {
            line[2 * b] = hex[par[b] >> 4];
            line[2 * b + 1] = hex[par[b] & 0xf];
        }
        fwrite(line, 1, 2 * B, out[pd]);
    }

    // cleanup
    for (int d = 0; d < N; d++) fclose(out[d]);
    free(out); free(blk); free(par); free(line); free(disk);
    return 0;
}
