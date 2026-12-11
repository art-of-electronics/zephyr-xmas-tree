/**
 * @file adc_entropy.h
 * @brief ADC-based seed mixing interface.
 */

#ifndef ADC_ENTROPY_H
#define ADC_ENTROPY_H

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdint.h>


/*****************************************************************************
                       PUBLIC DEFINES / MACROS / ENUMS
*****************************************************************************/

/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/
/**
 * @brief Mix 32 internal temperature ADC samples into a PRNG seed.
 * @param [in,out] state Seed to update on success.
 * @return 0 on success or a negative error code.
 * @note This source is not characterized for cryptographic use.
 */
int adc_entropy_mix(uint32_t *state);

#endif // ADC_ENTROPY_H
