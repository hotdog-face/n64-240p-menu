#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "save_job.h"

#define RECORD_SIZE     (512)
#define RECORD_MAGIC    "N64SAVE1"
#define MAX_SAVE_SIZE   (128 * 1024)

typedef struct {
    int type;
    size_t size;
    bool storing;           /* the .bak file is complete and the .sav file may be half written */
    bool first;             /* the .sav file was blank, has no .bak, and may be half written */
    char path[400];
} record_t;

static uint8_t chunk_a[SAVE_JOB_CHUNK] __attribute__((aligned(16)));
static uint8_t chunk_b[SAVE_JOB_CHUNK] __attribute__((aligned(16)));

static uint32_t checksum (uint32_t h, const uint8_t *p, size_t n) {
    while (n--) {
        h = (h ^ *p++) * 16777619u;
    }
    return h;
}

static size_t part (size_t size, size_t at) {
    return (size - at) < SAVE_JOB_CHUNK ? (size - at) : SAVE_JOB_CHUNK;
}

static FILE *open_raw (const char *path, const char *mode) {
    FILE *f = fopen(path, mode);
    if (f) {
        setbuf(f, NULL);
    }
    return f;
}

static long file_size (const char *path) {
    FILE *f = open_raw(path, "rb");
    if (!f) {
        return -1;
    }
    long n = fseek(f, 0, SEEK_END) ? -1 : ftell(f);
    fclose(f);
    return n;
}

/* The record is one sector and is rewritten in place, so a power cut leaves the old or the new one. */
static bool record_write (const char *record_path, const record_t *r) {
    char *s = (char *) chunk_a;
    memset(s, '\n', RECORD_SIZE);
    int n = r ? snprintf(s, RECORD_SIZE, RECORD_MAGIC "\n%s\n%d\n%u\n%s", r->storing ? "storing" : r->first ? "first" : "waiting", r->type, (unsigned) r->size, r->path)
              : snprintf(s, RECORD_SIZE, RECORD_MAGIC "\nnone");
    if (n < 0 || n >= RECORD_SIZE) {
        return false;
    }
    s[n] = '\n';

    FILE *f = open_raw(record_path, "rb+");
    if (!f) {
        f = open_raw(record_path, "wb");
    }
    if (!f) {
        return false;
    }
    bool ok = fwrite(s, 1, RECORD_SIZE, f) == RECORD_SIZE;
    if (fclose(f)) {
        ok = false;
    }
    if (ok && (f = open_raw(record_path, "rb"))) {
        ok = fread(chunk_b, 1, RECORD_SIZE, f) == RECORD_SIZE && memcmp(chunk_a, chunk_b, RECORD_SIZE) == 0;
        fclose(f);
        return ok;
    }
    return false;
}

static bool record_read (const char *record_path, record_t *r) {
    char *s = (char *) chunk_a;
    FILE *f = open_raw(record_path, "rb");
    if (!f) {
        return false;
    }
    size_t n = fread(s, 1, RECORD_SIZE, f);
    fclose(f);
    if (n != RECORD_SIZE) {
        return false;
    }
    s[RECORD_SIZE - 1] = '\0';

    char *line[5];
    for (int i = 0; i < 5; i++) {
        line[i] = s;
        char *e = strchr(s, '\n');
        if (!e) {
            return false;
        }
        *e = '\0';
        s = e + 1;
    }
    r->storing = !strcmp(line[1], "storing");
    r->first = !strcmp(line[1], "first");
    if (strcmp(line[0], RECORD_MAGIC) || (!r->storing && !r->first && strcmp(line[1], "waiting"))) {
        return false;
    }
    r->type = atoi(line[2]);
    r->size = strtoul(line[3], NULL, 10);
    if (r->size == 0 || r->size > MAX_SAVE_SIZE || (r->size % RECORD_SIZE) || !line[4][0] || strlen(line[4]) >= sizeof(r->path)) {
        return false;
    }
    strcpy(r->path, line[4]);
    return true;
}

/* Same content in both files? */
static bool files_equal (const char *a, const char *b, size_t size) {
    FILE *fa = open_raw(a, "rb"), *fb = open_raw(b, "rb");
    bool ok = fa && fb;
    for (size_t at = 0; ok && at < size; at += SAVE_JOB_CHUNK) {
        size_t n = part(size, at);
        ok = fread(chunk_a, 1, n, fa) == n && fread(chunk_b, 1, n, fb) == n && memcmp(chunk_a, chunk_b, n) == 0;
    }
    if (fa) { fclose(fa); }
    if (fb) { fclose(fb); }
    return ok;
}

static bool file_copy (const char *from, const char *to, size_t size) {
    FILE *in = open_raw(from, "rb");
    if (!in) {
        return false;
    }
    FILE *out = open_raw(to, (file_size(to) == (long) size) ? "rb+" : "wb");
    bool ok = out != NULL;
    for (size_t at = 0; ok && at < size; at += SAVE_JOB_CHUNK) {
        size_t n = part(size, at);
        ok = fread(chunk_a, 1, n, in) == n && fwrite(chunk_a, 1, n, out) == n;
    }
    fclose(in);
    if (out && fclose(out)) {
        ok = false;
    }
    return ok && files_equal(from, to, size);
}

/* A first save that was cut off: make the file blank again, as the menu created it. */
static bool file_make_blank (const char *path, size_t size) {
    FILE *f = open_raw(path, "rb+");
    bool ok = f != NULL;
    memset(chunk_a, 0xFF, sizeof(chunk_a));
    for (size_t at = 0; ok && at < size; at += SAVE_JOB_CHUNK) {
        size_t n = part(size, at);
        ok = fwrite(chunk_a, 1, n, f) == n;
    }
    if (f && fclose(f)) {
        ok = false;
    }
    return ok;
}

bool save_job_is_waiting (const char *record_path) {
    static record_t r;
    return record_read(record_path, &r);
}

static void backup_path (char *out, size_t n, const char *save_path) {
    snprintf(out, n - 4, "%s", save_path);
    char *dot = strrchr(out, '.');
    if (!dot || strchr(dot, '/')) {
        dot = out + strlen(out);
    }
    strcpy(dot, ".bak");
}

bool save_job_drop (const char *record_path) {
    static record_t r;
    static char backup[sizeof(r.path) + 8];
    if (!record_read(record_path, &r)) {
        return true;
    }
    if (r.storing) {        /* the save file may be half written: go back to the last good one */
        backup_path(backup, sizeof(backup), r.path);
        if (file_size(backup) == (long) r.size && !file_copy(backup, r.path, r.size)) {
            return false;
        }
    }
    if (r.first && file_size(r.path) == (long) r.size && !file_make_blank(r.path, r.size)) {
        return false;
    }
    return record_write(record_path, NULL);
}

/* Best effort. The spare file is only written in place, never created or made longer. */
static void set_aside (const char *path, const char *aside_path, size_t size) {
    if (!aside_path || file_size(aside_path) < (long) size) {
        return;
    }
    FILE *in = open_raw(path, "rb"), *out = open_raw(aside_path, "rb+");
    for (size_t at = 0; in && out && at < size; at += SAVE_JOB_CHUNK) {
        size_t n = part(size, at);
        if (fread(chunk_a, 1, n, in) != n || fwrite(chunk_a, 1, n, out) != n) {
            break;
        }
    }
    if (in) { fclose(in); }
    if (out) { fclose(out); }
}

save_job_result_t save_job_finish (const save_job_hw_t *hw, const char *record_path, bool power_off, const char *aside_path) {
    static record_t r;
    static char backup[sizeof(r.path) + 8];

    if (!record_read(record_path, &r)) {
        return SAVE_JOB_NOTHING;
    }
    if (!hw->select(r.type)) {
        return SAVE_JOB_ERR_CART;
    }

    /* Read the cart twice: the same both times, or it is not trusted. Compare with the file on the way. */
    uint32_t sum[2] = { 2166136261u, 2166136261u };
    bool have_file = file_size(r.path) == (long) r.size;
    bool same = have_file, cart_blank = true, file_blank = true;
    FILE *f = have_file ? open_raw(r.path, "rb") : NULL;
    if (have_file && !f) {
        return SAVE_JOB_ERR_CARD;
    }
    uint8_t first = 0;
    for (int pass = 0; pass < 2; pass++) {
        for (size_t at = 0; at < r.size; at += SAVE_JOB_CHUNK) {
            size_t n = part(r.size, at);
            if (!hw->read(r.type, at, chunk_a, n)) {
                if (f) { fclose(f); }
                return SAVE_JOB_ERR_CART;
            }
            sum[pass] = checksum(sum[pass], chunk_a, n);
            if (pass) {
                continue;
            }
            if (at == 0) {
                first = chunk_a[0];
            }
            for (size_t i = 0; i < n; i++) {
                if (chunk_a[i] != first || (first != 0x00 && first != 0xFF)) {
                    cart_blank = false;
                    break;
                }
            }
            if (f) {
                if (fread(chunk_b, 1, n, f) != n) {
                    fclose(f);
                    return SAVE_JOB_ERR_CARD;
                }
                if (memcmp(chunk_a, chunk_b, n)) {
                    same = false;
                }
                for (size_t i = 0; i < n; i++) {
                    if (chunk_b[i] != 0x00 && chunk_b[i] != 0xFF) {
                        file_blank = false;
                        break;
                    }
                }
            }
        }
        if (f) {
            fclose(f);
            f = NULL;
        }
    }
    if (sum[0] != sum[1]) {
        return SAVE_JOB_ERR_CART;
    }

    if (r.first) {          /* what is in the file is only a part of this same save */
        file_blank = true;
    }

    save_job_result_t result = SAVE_JOB_UNCHANGED;
    if (!same && have_file && cart_blank && !file_blank) {
        result = SAVE_JOB_BLANK;
    } else if (!same) {
        result = power_off ? SAVE_JOB_STORED_POWER_OFF : SAVE_JOB_STORED;
        if (have_file && !file_blank && !r.storing) {
            if (power_off) {
                set_aside(r.path, aside_path, r.size);
            }
            backup_path(backup, sizeof(backup), r.path);
            if (!file_copy(r.path, backup, r.size)) {
                return SAVE_JOB_ERR_CARD;
            }
            r.storing = true;
            if (!record_write(record_path, &r)) {
                return SAVE_JOB_ERR_CARD;
            }
        }
        if (have_file && file_blank && !r.storing && !r.first) {
            r.first = true;
            if (!record_write(record_path, &r)) {
                return SAVE_JOB_ERR_CARD;
            }
        }
        uint32_t written = 2166136261u;
        f = open_raw(r.path, have_file ? "rb+" : "wb");
        bool ok = f != NULL;
        for (size_t at = 0; ok && at < r.size; at += SAVE_JOB_CHUNK) {
            size_t n = part(r.size, at);
            ok = hw->read(r.type, at, chunk_a, n) && fwrite(chunk_a, 1, n, f) == n;
            written = checksum(written, chunk_a, n);
        }
        if (f && fclose(f)) {
            ok = false;
        }
        uint32_t stored = 2166136261u;
        if (ok && (f = open_raw(r.path, "rb"))) {
            for (size_t at = 0; at < r.size; at += SAVE_JOB_CHUNK) {
                size_t n = part(r.size, at);
                if (fread(chunk_a, 1, n, f) != n) {
                    break;
                }
                stored = checksum(stored, chunk_a, n);
            }
            fclose(f);
        }
        if (!ok || written != sum[0] || stored != sum[0]) {
            return SAVE_JOB_ERR_CARD;
        }
    }
    return record_write(record_path, NULL) ? result : SAVE_JOB_ERR_CARD;
}

bool save_job_start (const save_job_hw_t *hw, const char *record_path, const char *save_path, int type, size_t size) {
    static record_t r;

    if (size == 0 || size > MAX_SAVE_SIZE || (size % RECORD_SIZE) || strlen(save_path) >= sizeof(r.path) || strchr(save_path, '\n')) {
        return false;
    }
    if (save_job_is_waiting(record_path) || file_size(save_path) != (long) size || !hw->select(type)) {
        return false;
    }
    FILE *f = open_raw(save_path, "rb");
    bool ok = f != NULL;
    for (size_t at = 0; ok && at < size; at += SAVE_JOB_CHUNK) {
        size_t n = part(size, at);
        ok = fread(chunk_a, 1, n, f) == n && hw->write(type, at, chunk_a, n);
    }
    /* Read everything back only after all of it is written: this also finds memory that repeats itself. */
    ok = ok && !fseek(f, 0, SEEK_SET);
    for (size_t at = 0; ok && at < size; at += SAVE_JOB_CHUNK) {
        size_t n = part(size, at);
        ok = fread(chunk_a, 1, n, f) == n && hw->read(type, at, chunk_b, n) && memcmp(chunk_a, chunk_b, n) == 0;
    }
    if (f) {
        fclose(f);
    }
    if (!ok) {
        return false;
    }
    /* Only now: from here on the cart's memory belongs to this game. */
    r.type = type;
    r.size = size;
    r.storing = false;
    r.first = false;
    strcpy(r.path, save_path);
    return record_write(record_path, &r);
}
