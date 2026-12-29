#include <fatfs/ff.h>
#include <fatfs/diskio.h>

#include "fat_hint.h"

#define PROBES              (16)
#define ENTRIES             (FF_MAX_SS / 4)

/* First free cluster in the FAT sector that holds this cluster, or 0. */
static DWORD free_near (FATFS *fs, DWORD cluster) {
    static BYTE sector[FF_MAX_SS] __attribute__((aligned(16)));
    DWORD first = cluster - (cluster % ENTRIES);
    if (disk_read(fs->pdrv, sector, fs->fatbase + (first / ENTRIES), 1) != RES_OK) {
        return 0;
    }
    for (DWORD i = 0; i < ENTRIES; i++) {
        const BYTE *e = &sector[i * 4];
        if (first + i > 2 && first + i < fs->n_fatent && !e[0] && !e[1] && !e[2] && !(e[3] & 0x0F)) {
            return first + i;
        }
    }
    return 0;
}

void fat_hint_free_space (void) {
    DIR dir;
    if (f_opendir(&dir, "/") != FR_OK) {
        return;
    }
    FATFS *fs = dir.obj.fs;
    f_closedir(&dir);
    if (fs->fs_type != FS_FAT32 || fs->n_fatent < ENTRIES * PROBES * 4) {
        return;
    }
    /* The computer's own hint first, then evenly over the card, front to back. */
    DWORD hint = fs->last_clst, found = 0;
    if (hint >= 2 && hint < fs->n_fatent - 1) {
        found = free_near(fs, hint + 1);
    }
    for (DWORD i = 1; !found && i < PROBES; i++) {
        found = free_near(fs, (fs->n_fatent / PROBES) * i);
    }
    if (found) {
        fs->last_clst = found - 1;      /* FatFs starts one after this */
    }
}
