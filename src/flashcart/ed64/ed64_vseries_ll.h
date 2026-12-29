/**
 * @file ed64_vseries_ll.h
 * @brief ed64v flashcart low level access
 * @ingroup flashcart
 */

#ifndef FLASHCART_ED64_VSERIES_LL_H__
#define FLASHCART_ED64_VSERIES_LL_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "../flashcart.h"

/**
 * @addtogroup ed64_vseries_ll
 * @{
 */

/** @brief Choose which save hardware the cart shows to the game. The setting stays after RESET. */
void ed64_vseries_ll_set_save_type (flashcart_save_type_t type);

/** @brief True if a save type is set. It survives RESET and is gone after a power-off. */
bool ed64_vseries_ll_has_save_type (void);

/** @brief Read the cart's save memory. Offset and length are multiples of 8, data is 16 byte aligned. */
bool ed64_vseries_ll_save_read (flashcart_save_type_t type, uint32_t offset, void *data, size_t length);

/** @brief Write the cart's save memory. Offset and length are multiples of 8, data is 16 byte aligned. */
bool ed64_vseries_ll_save_write (flashcart_save_type_t type, uint32_t offset, const void *data, size_t length);

/** @brief Version register: 0x03xx on a V3. */
uint16_t ed64_vseries_ll_get_version (void);

/** @brief Close the cart's registers, so that a game cannot change them by accident. */
void ed64_vseries_ll_lock (void);

/** @} */ /* ed64_vseries_ll */

#endif
