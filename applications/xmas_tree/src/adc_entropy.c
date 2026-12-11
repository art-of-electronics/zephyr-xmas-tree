/**
 * @file adc_entropy.c
 * @brief Mix internal temperature sensor ADC samples into a PRNG seed.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <errno.h>
#include <stdint.h>

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/adc.h>
#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>

#include <stm32_ll_adc.h>

#include "adc_entropy.h"


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
#define ADC_NODE                DT_NODELABEL(adc1)
#define ADC_TEMP_CHANNEL        (16U)
#define ADC_RESOLUTION_BITS     (12U)
#define ADC_ENTROPY_SAMPLES     (32U)

#define ADC_FNV_PRIME           (16777619U)
#define ADC_FALLBACK_SEED       (0xC73E1A5DU)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
static const struct device *const adc_dev = DEVICE_DT_GET(ADC_NODE);


/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/

/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
int adc_entropy_mix(uint32_t *state)
{
    const struct adc_channel_cfg channel_cfg = {
        .gain = ADC_GAIN_1,
        .reference = ADC_REF_INTERNAL,
        .acquisition_time = ADC_ACQ_TIME_MAX,
        .channel_id = ADC_TEMP_CHANNEL,
        .differential = false
    };

    uint16_t sample = 0U;

    const struct adc_sequence sequence = {
        .channels = BIT(ADC_TEMP_CHANNEL),
        .buffer = &sample,
        .buffer_size = sizeof(sample),
        .resolution = ADC_RESOLUTION_BITS
    };

    uint32_t mixed = ADC_FALLBACK_SEED;
    uint32_t previous_path = 0U;
    int ret = 0;

    if (NULL == state) {
        return -EINVAL;
    }

    if (false == device_is_ready(adc_dev)) {
        return -ENODEV;
    }

    ret = adc_channel_setup(adc_dev, &channel_cfg);
    if (0 != ret) {
        return ret;
    }

    previous_path = LL_ADC_GetCommonPathInternalCh(__LL_ADC_COMMON_INSTANCE(ADC1));
    LL_ADC_SetCommonPathInternalCh(__LL_ADC_COMMON_INSTANCE(ADC1),
                                   previous_path | LL_ADC_PATH_INTERNAL_TEMPSENSOR);

    k_busy_wait(LL_ADC_DELAY_TEMPSENSOR_STAB_US);

    mixed = *state;

    for (uint32_t i = 0U; i < ADC_ENTROPY_SAMPLES; i++) {
        ret = adc_read(adc_dev, &sequence);
        if (0 != ret) {
            break;
        }

        mixed ^= (uint32_t)sample;
        mixed *= ADC_FNV_PRIME;
    }

    LL_ADC_SetCommonPathInternalCh(__LL_ADC_COMMON_INSTANCE(ADC1), previous_path);

    if (0 == ret) {
        *state = (0U != mixed) ? (mixed) : (ADC_FALLBACK_SEED);
    }

    return ret;
}
