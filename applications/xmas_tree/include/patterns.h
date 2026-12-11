/**
 * @file patterns.h
 * @brief LED animation pattern interface.
 */

#ifndef PATTERNS_H
#define PATTERNS_H

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stddef.h>
#include <stdint.h>

#include "ctree.h"


/*****************************************************************************
                       PUBLIC DEFINES / MACROS / ENUMS
*****************************************************************************/

/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/
/**
 * @brief Initialize the randomized bauble palette.
 * @param [in,out] random_state Nonzero pseudorandom generator state.
 */
void patterns_init(uint32_t *random_state);

/**
 * @brief Render one animation frame in GRB order.
 * @param [out] frame Buffer of CTREE_LED_COUNT * 3 bytes.
 * @param [in] pattern Selected animation pattern.
 * @param [in] step Animation step, starting at zero on pattern changes.
 * @param [in,out] random_state Nonzero pseudorandom generator state.
 */
void patterns_render(uint8_t *frame, enum ctree_pattern pattern, uint32_t step, uint32_t *random_state);

#endif // PATTERNS_H
