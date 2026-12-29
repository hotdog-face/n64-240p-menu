/**
 * @file fat_hint.h
 * @brief Makes the first new file on a big, well filled FAT32 card fast
 * @ingroup utils
 */

#ifndef UTILS_FAT_HINT_H__
#define UTILS_FAT_HINT_H__

/**
 * @brief Tell FatFs where to look for free space.
 *
 * FatFs looks for a free cluster one FAT sector at a time, and without a usable hint it starts at the front of the card.
 * On a 3 GB test image with 1 GB in use that took 2,007 single reads for one new file, and 4 with this. It reads at most
 * 16 sectors and moves the hint next to a free cluster. It only reads; FatFs still checks the cluster before using it.
 */
void fat_hint_free_space (void);

#endif
