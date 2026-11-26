// gkrender.c — drive GABBERKIX's kick engine the way its app and its render page do, so the `gabberkick`
// cart has the device's own sound to be measured against. Built by `run.sh gabberkix` against the engine
// it fetches into build/ref-render/ (GPL-3.0, never vendored; this driver only calls its public kick.h).
//
//   gkrender OUT.wav SEMIS ["PRESET LINE" ...] -- "KICK LINE"
//
// A line is NAME=VALUE words in the device's own parameter names (TYPE1=3 GAIN2.2=20 SOURCE=1 ...), each
// from a new kick's defaults; `~` blanks the chain as choosing a SOURCE does (kick_params_fresh). The
// preset lines fill slots 1.., so SOURCE=1 resamples the first and SRC=2 (the punch's P1) takes its
// midbody. As on the device: the source is a preset's whole kick rendered once (its own source the 909),
// the punch's preset is its midbody (its own source the 909). The master limiter is NOT applied: the cart's
// GK_REFSET renders before its limiter too. Writes 32-bit float mono WAV at 44.1 kHz.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kick.h"

#define MAXP 16
static kick_params_t pre[MAXP];
static int npre;
static int16_t srcbuf[KICK_SRC_MAX];
static float out[KICK_RATE * 6];

static void line(kick_params_t *p, const char *s) {
    char w[64];
    int used;
    kick_params_default(p);
    while (sscanf(s, " %63s%n", w, &used) == 1) {
        s += used;
        if (!strcmp(w, "~")) { kick_params_fresh(p); continue; }
        if (w[0] == '@') continue;                       // the semitones come in as SEMIS
        char *eq = strchr(w, '=');
        int i, hit = 0;
        if (!eq) continue;
        *eq = 0;
        for (i = 0; i < KP_COUNT; i++)
            if (!strcmp(kick_param_info(i)->name, w)) { p->v[i] = (int16_t)atoi(eq + 1); hit = 1; }
        if (!hit) { fprintf(stderr, "gkrender: no parameter %s\n", w); exit(1); }
    }
}

static void put32(FILE *f, unsigned v) { fwrite(&v, 4, 1, f); }
static void put16(FILE *f, unsigned short v) { fwrite(&v, 2, 1, f); }

int main(int argc, char **argv) {
    kick_params_t p, sp;
    kick_coefs_t c, pc;
    int a = 3, semis, src, psrc;
    unsigned n;
    if (argc < 5) { fprintf(stderr, "usage: gkrender OUT.wav SEMIS [PRESET ...] -- KICK\n"); return 2; }
    semis = atoi(argv[2]);
    kick_init();
    while (a < argc && strcmp(argv[a], "--")) if (npre < MAXP) line(&pre[npre++], argv[a++]); else a++;
    if (a + 1 >= argc) { fprintf(stderr, "gkrender: no kick line after --\n"); return 2; }
    line(&p, argv[a + 1]);
    src = p.v[KP_SRC] - 1;                               // SOURCE: a preset's kick, resampled (one level)
    kick_set_source(0, 0);
    if (src >= 0 && src < npre) kick_set_source(srcbuf, kick_resample(&pre[src], srcbuf, KICK_SRC_MAX));
    kick_cook(&p, &c);
    psrc = p.v[KP_P_SRC] - KPS_P1;                       // the punch: a preset's midbody (an empty slot: this kick)
    if (psrc >= 0 && psrc < npre) {
        sp = pre[psrc];
        sp.v[KP_SRC] = 0;
        kick_cook(&sp, &pc);
        c.p_src = &pc;
    }
    n = kick_render_one(&c, semis, out, KICK_RATE * 6);
    FILE *f = fopen(argv[1], "wb");
    if (!f) return 1;
    fwrite("RIFF", 1, 4, f); put32(f, 36 + n * 4); fwrite("WAVEfmt ", 1, 8, f);
    put32(f, 16); put16(f, 3); put16(f, 1); put32(f, KICK_RATE); put32(f, KICK_RATE * 4); put16(f, 4); put16(f, 32);
    fwrite("data", 1, 4, f); put32(f, n * 4); fwrite(out, 4, n, f);
    fclose(f);
    printf("%u samples\n", n);
    return 0;
}
