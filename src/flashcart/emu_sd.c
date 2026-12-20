/* EMU_SD test builds only: makes "sd:/" an alias of "rom:/emu-sd/" so the menu can be
   run in an emulator (ares) with a copy of the card's menu files baked into the ROM's DFS.
   Never built for the real cart. */
#ifdef EMU_SD
#include <libdragon.h>
#include <system.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#define BASE "rom:/emu-sd/"

static void full(char *out, size_t n, const char *name) {
    while (*name == '/') name++;
    snprintf(out, n, BASE "%s", name);
}

static void *e_open(char *name, int flags) {
    if ((flags & O_ACCMODE) != O_RDONLY) return NULL;   /* read-only card */
    char p[512]; full(p, sizeof p, name);
    int fd = open(p, O_RDONLY);
    return fd < 0 ? NULL : (void *)(intptr_t)(fd + 1);
}
static int e_fd(void *f) { return (int)(intptr_t)f - 1; }
static int e_read(void *f, uint8_t *ptr, int len) { return read(e_fd(f), ptr, len); }
static int e_write(void *f, uint8_t *ptr, int len) { return -1; }
static int e_lseek(void *f, int ptr, int dir) { return lseek(e_fd(f), ptr, dir); }
static int e_close(void *f) { return close(e_fd(f)); }
static int e_fstat(void *f, struct stat *st) { return fstat(e_fd(f), st); }
static int e_stat(char *name, struct stat *st) { char p[512]; full(p, sizeof p, name); return stat(p, st); }

static char last_dir[512];
static int e_findfirst(char *path, dir_t *dir) {
    full(last_dir, sizeof last_dir, path);
    return dir_findfirst(last_dir, dir);
}
static int e_findnext(dir_t *dir) { return dir_findnext(last_dir, dir); }

static filesystem_t emu_sd_fs = {
    .open = e_open, .fstat = e_fstat, .stat = e_stat, .lseek = e_lseek, .read = e_read,
    .write = e_write, .close = e_close, .findfirst = e_findfirst, .findnext = e_findnext,
};

void emu_sd_attach(void) { attach_filesystem("sd:/", &emu_sd_fs); }
#endif
