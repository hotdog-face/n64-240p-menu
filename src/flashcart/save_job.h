/**
 * @file save_job.h
 * @brief Saves for flashcarts that cannot write a save back to the SD card by themselves
 * @ingroup flashcart
 *
 * The cart keeps the running game's save in its own memory. When the menu runs again (RESET or
 * power on) it copies that memory to the .sav file. A small record on the card says which game that is.
 */

#ifndef FLASHCART_SAVE_JOB_H__
#define FLASHCART_SAVE_JOB_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SAVE_JOB_CHUNK  (4096)

/** @brief Access to the cart's save memory. Offsets and lengths are multiples of 512. */
typedef struct {
    bool (*select) (int type);                                          /**< Turn on the save hardware for this type */
    bool (*read) (int type, uint32_t offset, void *data, size_t length);
    bool (*write) (int type, uint32_t offset, const void *data, size_t length);
} save_job_hw_t;

typedef enum {
    SAVE_JOB_NOTHING,       /**< No game was waiting */
    SAVE_JOB_UNCHANGED,     /**< The game did not change its save */
    SAVE_JOB_STORED,        /**< The new save is on the card (the old one is in the .bak file) */
    SAVE_JOB_STORED_POWER_OFF, /**< The same, but the console was switched off since the game ran */
    SAVE_JOB_BLANK,         /**< The cart's memory was blank but the file is not: file kept */
    SAVE_JOB_ERR_CART,      /**< The cart's memory could not be read reliably: nothing written, still waiting */
    SAVE_JOB_ERR_CARD,      /**< The SD card could not be written: still waiting */
} save_job_result_t;

/**
 * @brief Copy the last game's save from the cart to the card.
 *
 * @param power_off True if the console was switched off since the game ran. The EverDrive V3 has a battery for its save
 *                  memory, so this is still the newest save. Should the battery be flat, the .bak file is not enough (the next
 *                  save replaces it), so the old save also goes to the spare file.
 * @param aside_path The spare file: at least the save's size. It is never created or made longer.
 */
save_job_result_t save_job_finish (const save_job_hw_t *hw, const char *record_path, bool power_off, const char *aside_path);

/** @brief Tells whether a save is still waiting in the cart. */
bool save_job_is_waiting (const char *record_path);

/** @brief Forget a waiting save. */
bool save_job_drop (const char *record_path);

/** @brief Copy a save file into the cart, check it, and note the game in the record. False: do not count on saving. */
bool save_job_start (const save_job_hw_t *hw, const char *record_path, const char *save_path, int type, size_t size);

#endif
