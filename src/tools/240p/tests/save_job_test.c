/* Runs on a computer: cc -fsanitize=address,undefined -Dfwrite=test_fwrite -I src/flashcart -c src/flashcart/save_job.c -o job.o
   cc -fsanitize=address,undefined -I src/flashcart save_job_test.c job.o */
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "save_job.h"

/* --- a pretend cart --- */
static uint8_t mem[128 * 1024]; static int sel, flaky, rd_fail, wr_bad, mirror;
static bool h_select(int t) { sel = t; return t != 99; }
static bool h_read(int t, uint32_t o, void *d, size_t n) { if (rd_fail) return false; if (mirror) o %= mirror; memcpy(d, mem + o, n); if (flaky && rand() % 3 == 0) ((uint8_t *)d)[n / 2] ^= 0x10; return true; }
static bool h_write(int t, uint32_t o, const void *d, size_t n) { if (mirror) o %= mirror; memcpy(mem + o, d, n); if (wr_bad) mem[o + 7] ^= 1; return true; }
static const save_job_hw_t hw = { h_select, h_read, h_write };

/* --- a card that stops writing after a number of bytes (-1: never) --- */
static long budget = -1;
size_t __real_fwrite(const void *p, size_t s, size_t n, FILE *f);
size_t test_fwrite(const void *p, size_t s, size_t n, FILE *f) {
    if (budget < 0) return fwrite(p, s, n, f);
    size_t want = s * n, can = want < (size_t)budget ? want : (size_t)budget; budget -= can;
    if (can) fwrite(p, 1, can, f);
    return can == want ? n : can / s;
}

#define REC "t/rec.txt"
#define SAV "t/Zelda (USA) v1.0.sav"
#define BAK "t/Zelda (USA) v1.0.bak"
#define ASIDE "t/leftover.sav"
#define COLD save_job_finish(&hw, REC, true, ASIDE)
#define WARM save_job_finish(&hw, REC, false, ASIDE)
static void put(const char *p, const uint8_t *d, size_t n) { FILE *f = fopen(p, "wb"); fwrite(d, 1, n, f); fclose(f); }
static bool is(const char *p, const uint8_t *d, size_t n) { static uint8_t b[256 * 1024]; FILE *f = fopen(p, "rb"); if (!f) return false; size_t g = fread(b, 1, sizeof b, f); fclose(f); return g == n && !memcmp(b, d, n); }
static uint8_t A[128 * 1024], B[128 * 1024], FFs[128 * 1024];
static void fresh(size_t n) { unlink(REC); unlink(ASIDE); unlink(SAV); unlink(BAK); budget = -1; flaky = rd_fail = wr_bad = mirror = 0; for (size_t i = 0; i < n; i++) { A[i] = rand(); B[i] = rand(); } memset(FFs, 0xFF, sizeof FFs); memset(mem, 0x5A, sizeof mem); }
static int checks = 0;
#define OK(x) do { checks++; if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

int main(void) {
    static const size_t S[] = { 512, 2048, 32768, 96 * 1024, 128 * 1024 };
    system("mkdir -p t"); srand(64);
    for (int k = 0; k < 5; k++) { size_t n = S[k];
        /* normal life: load, play, store, load again */
        fresh(n); put(SAV, A, n);
        OK(save_job_finish(&hw, REC, false, ASIDE) == SAVE_JOB_NOTHING);
        OK(save_job_start(&hw, REC, SAV, 3, n)); OK(!memcmp(mem, A, n)); OK(save_job_is_waiting(REC));
        OK(save_job_finish(&hw, REC, false, ASIDE) == SAVE_JOB_UNCHANGED); OK(is(SAV, A, n)); OK(!is(BAK, A, n)); OK(!save_job_is_waiting(REC));
        OK(save_job_start(&hw, REC, SAV, 3, n)); memcpy(mem, B, n); sel = 0;
        OK(save_job_finish(&hw, REC, false, ASIDE) == SAVE_JOB_STORED); OK(sel == 3); OK(is(SAV, B, n)); OK(is(BAK, A, n));
        OK(save_job_finish(&hw, REC, false, ASIDE) == SAVE_JOB_NOTHING);
        OK(save_job_start(&hw, REC, SAV, 3, n)); OK(!memcmp(mem, B, n));
        /* one changed byte at the very end counts */
        mem[n - 1] ^= 1; OK(save_job_finish(&hw, REC, false, ASIDE) == SAVE_JOB_STORED); B[n - 1] ^= 1; OK(is(SAV, B, n));
        /* a first save: the file was blank */
        fresh(n); put(SAV, FFs, n); OK(save_job_start(&hw, REC, SAV, 1, n)); memcpy(mem, A, n);
        OK(save_job_finish(&hw, REC, false, ASIDE) == SAVE_JOB_STORED); OK(is(SAV, A, n)); OK(access(BAK, F_OK));
        /* the cart lost its memory (flat battery): the file stays */
        for (int v = 0; v < 2; v++) { fresh(n); put(SAV, A, n); OK(save_job_start(&hw, REC, SAV, 1, n)); memset(mem, v ? 0xFF : 0, n);
            OK(save_job_finish(&hw, REC, false, ASIDE) == SAVE_JOB_BLANK); OK(is(SAV, A, n)); OK(!save_job_is_waiting(REC)); }
        /* SWITCHED OFF WITHOUT RESET: the cart's battery kept the newest save. It is stored, and the old one also goes to the spare file */
        for (int spare = 0; spare < 3; spare++) {   /* 0: none, 1: 128 KB, 2: too short */
            static uint8_t x[128 * 1024]; memcpy(x, FFs, sizeof x);
            fresh(n); put(SAV, A, n); if (spare) put(ASIDE, FFs, spare == 1 ? sizeof FFs : n - 1);
            OK(save_job_start(&hw, REC, SAV, 1, n)); memcpy(mem, B, n); OK(WARM == SAVE_JOB_STORED);
            if (spare) OK(is(ASIDE, FFs, spare == 1 ? sizeof FFs : n - 1)); else OK(access(ASIDE, F_OK));        /* RESET leaves the spare file alone */
            fresh(n); put(SAV, A, n); if (spare) put(ASIDE, FFs, spare == 1 ? sizeof FFs : n - 1);
            OK(save_job_start(&hw, REC, SAV, 1, n)); memcpy(mem, B, n);
            OK(COLD == SAVE_JOB_STORED_POWER_OFF); OK(is(SAV, B, n)); OK(is(BAK, A, n)); OK(!save_job_is_waiting(REC));
            if (spare == 1) { memcpy(x, A, n); OK(is(ASIDE, x, sizeof x)); } else if (spare) OK(is(ASIDE, FFs, n - 1)); else OK(access(ASIDE, F_OK));
            /* the next normal save replaces the .bak, the spare file still has the old one */
            OK(save_job_start(&hw, REC, SAV, 1, n)); mem[0] ^= 1; OK(WARM == SAVE_JOB_STORED); OK(is(BAK, B, n)); if (spare == 1) OK(is(ASIDE, x, sizeof x));
        }
        /* nothing changed: no message, spare file untouched */
        fresh(n); put(SAV, A, n); put(ASIDE, FFs, sizeof FFs); OK(save_job_start(&hw, REC, SAV, 1, n)); OK(COLD == SAVE_JOB_UNCHANGED); OK(is(SAV, A, n)); OK(is(ASIDE, FFs, sizeof FFs));
        /* flat battery, blank memory: the file stays */
        fresh(n); put(SAV, A, n); put(ASIDE, FFs, sizeof FFs); OK(save_job_start(&hw, REC, SAV, 1, n)); memset(mem, 0xFF, n); OK(COLD == SAVE_JOB_BLANK); OK(is(SAV, A, n)); OK(is(ASIDE, FFs, sizeof FFs));
        /* a first save has no old one to keep */
        fresh(n); put(SAV, FFs, n); put(ASIDE, FFs, sizeof FFs); OK(save_job_start(&hw, REC, SAV, 1, n)); memcpy(mem, B, n); OK(COLD == SAVE_JOB_STORED_POWER_OFF); OK(is(SAV, B, n)); OK(is(ASIDE, FFs, sizeof FFs));
        /* the card stops writing anywhere, with the power going off each time: the next start still ends with the newest save, and the old one is in the .bak */
        for (long cut = 0; cut < (long)(3 * n + 1600); cut += (n > 4096 ? 1777 : 101)) {
            fresh(n); put(SAV, A, n); put(ASIDE, FFs, sizeof FFs); OK(save_job_start(&hw, REC, SAV, 1, n)); memcpy(mem, B, n);
            budget = cut; save_job_result_t r = COLD; budget = -1; OK(r == SAVE_JOB_ERR_CARD || r == SAVE_JOB_STORED_POWER_OFF);
            OK(is(SAV, A, n) || is(SAV, B, n) || is(BAK, A, n));
            if (r == SAVE_JOB_ERR_CARD) { r = COLD; OK(r == SAVE_JOB_STORED_POWER_OFF || r == SAVE_JOB_UNCHANGED || r == SAVE_JOB_NOTHING); }
            OK(is(SAV, B, n)); OK(is(BAK, A, n)); OK(!save_job_is_waiting(REC));
        }
        /* unreliable or silent cart: nothing is written, and it is tried again */
        fresh(n); put(SAV, A, n); OK(save_job_start(&hw, REC, SAV, 1, n)); memcpy(mem, B, n); rd_fail = 1;
        OK(save_job_finish(&hw, REC, false, ASIDE) == SAVE_JOB_ERR_CART); OK(is(SAV, A, n)); OK(save_job_is_waiting(REC));
        rd_fail = 0; OK(save_job_finish(&hw, REC, false, ASIDE) == SAVE_JOB_STORED); OK(is(SAV, B, n));
        /* another game may not start while a save waits */
        fresh(n); put(SAV, A, n); OK(save_job_start(&hw, REC, SAV, 1, n)); memcpy(mem, B, n);
        OK(!save_job_start(&hw, REC, SAV, 1, n)); OK(!memcmp(mem, B, n));
        /* the cart does not keep what was written, or repeats itself: no promise of saving */
        fresh(n); put(SAV, A, n); wr_bad = 1; OK(!save_job_start(&hw, REC, SAV, 1, n)); OK(!save_job_is_waiting(REC)); OK(is(SAV, A, n));
        if (n > 4096) { fresh(n); put(SAV, A, n); mirror = 4096; OK(!save_job_start(&hw, REC, SAV, 1, n)); OK(!save_job_is_waiting(REC)); }
        /* wrong size, missing file, unknown type */
        fresh(n); put(SAV, A, n - 1); OK(!save_job_start(&hw, REC, SAV, 1, n)); unlink(SAV); OK(!save_job_start(&hw, REC, SAV, 1, n));
        put(SAV, A, n); OK(!save_job_start(&hw, REC, SAV, 99, n));
        /* the .sav was deleted meanwhile: it comes back */
        fresh(n); put(SAV, A, n); OK(save_job_start(&hw, REC, SAV, 1, n)); memcpy(mem, B, n); unlink(SAV);
        OK(save_job_finish(&hw, REC, false, ASIDE) == SAVE_JOB_STORED); OK(is(SAV, B, n));
        /* THE CARD STOPS WRITING at every possible place: afterwards a second try stores the new save, or giving up brings
           back the old one. At no point are both the old and the new save gone. */
        for (long cut = 0; cut < (long)(2 * n + 1600); cut += (n > 4096 ? 1777 : 101)) for (int give_up = 0; give_up < 2; give_up++) {
            fresh(n); put(SAV, A, n); OK(save_job_start(&hw, REC, SAV, 1, n)); memcpy(mem, B, n);
            budget = cut; save_job_result_t r = save_job_finish(&hw, REC, false, ASIDE); budget = -1;
            OK(r == SAVE_JOB_ERR_CARD || r == SAVE_JOB_STORED);
            OK(is(SAV, A, n) || is(SAV, B, n) || is(BAK, A, n));
            if (r == SAVE_JOB_STORED) { OK(is(SAV, B, n)); OK(is(BAK, A, n)); continue; }
            bool rec = save_job_is_waiting(REC); if (!rec) { OK(is(SAV, B, n)); continue; }   /* only the last step was cut */
            if (give_up) { OK(save_job_drop(REC)); OK(is(SAV, A, n) || is(SAV, B, n)); OK(!save_job_is_waiting(REC)); }
            else { r = save_job_finish(&hw, REC, false, ASIDE); OK(r == SAVE_JOB_STORED || r == SAVE_JOB_UNCHANGED); OK(is(SAV, B, n)); OK(is(BAK, A, n)); }
        }
    }
    /* the same for a FIRST save into a blank file, with an older .bak lying around: that one is never touched or brought back */
    for (int k = 0; k < 2; k++) { size_t n = k ? 32768 : 512;
        for (long cut = 0; cut < (long)(n + 1600); cut += (k ? 1777 : 53)) for (int give_up = 0; give_up < 2; give_up++) {
            fresh(n); put(SAV, FFs, n); put(BAK, A, n); OK(save_job_start(&hw, REC, SAV, 1, n)); memcpy(mem, B, n);
            budget = cut; save_job_result_t r = save_job_finish(&hw, REC, false, ASIDE); budget = -1;
            OK(r == SAVE_JOB_ERR_CARD || r == SAVE_JOB_STORED); OK(is(BAK, A, n));
            if (r == SAVE_JOB_STORED) { OK(is(SAV, B, n)); continue; }
            if (!save_job_is_waiting(REC)) { OK(is(SAV, B, n)); continue; }
            if (give_up) { OK(save_job_drop(REC)); OK(is(SAV, FFs, n) || is(SAV, B, n)); OK(!save_job_is_waiting(REC)); }
            else { r = save_job_finish(&hw, REC, false, ASIDE); OK(r == SAVE_JOB_STORED || r == SAVE_JOB_UNCHANGED); OK(is(SAV, B, n)); }
            OK(is(BAK, A, n)); } }
    /* flaky reads: whatever happens, a wrong save is never reported as stored */
    for (int i = 0; i < 300; i++) { size_t n = 32768; fresh(n); put(SAV, A, n); OK(save_job_start(&hw, REC, SAV, 1, n)); memcpy(mem, B, n); flaky = 1;
        save_job_result_t r = save_job_finish(&hw, REC, false, ASIDE); flaky = 0; if (r == SAVE_JOB_STORED) OK(is(SAV, B, n)); else OK(is(SAV, A, n) || is(BAK, A, n)); }
    /* a damaged record is ignored */
    fresh(512); put(REC, A, 512); OK(save_job_finish(&hw, REC, false, ASIDE) == SAVE_JOB_NOTHING); put(REC, (void *)"N64SAVE1\nwaiting\n1\n999999999\nx\n", 32); OK(save_job_finish(&hw, REC, false, ASIDE) == SAVE_JOB_NOTHING);
    printf("all %d checks passed\n", checks); return 0;
}
