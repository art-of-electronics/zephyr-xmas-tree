/**
 * @file led_engine.c
 * @brief LED animation rendering and refresh worker.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdint.h>

#include <zephyr/kernel.h>

#include "ctree.h"
#include "patterns.h"
#include "ws2812.h"
#include "adc_entropy.h"


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
#define LED_THREAD_STACK_SIZE   (512U)
#define LED_THREAD_PRIORITY     (5)
#define RGB_CHANNELS            (3U)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/

/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
/**
 * @brief Initialize and continuously render LED frames.
 * @param [in] p1 Unused.
 * @param [in] p2 Unused.
 * @param [in] p3 Unused.
 */
static void led_worker(void *p1, void *p2, void *p3)
{
    uint8_t frame[CTREE_LED_COUNT * RGB_CHANNELS] = {0};
    uint32_t random_state = 0xC73E1A5DU;
    uint32_t step = 0U;
    enum ctree_pattern current = CTREE_PATTERN_STATIC;
    int ret = 0;

    (void)adc_entropy_mix(&random_state);
    patterns_init(&random_state);

    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    ret = ws2812_init();
    if (0 != ret) {
        return;
    }

    while (true) {
        enum ctree_pattern selected = (enum ctree_pattern)atomic_get(&ctree_active_pattern);
        if (selected != current) {
            current = selected;
            step = 0U;
        }

        patterns_render(frame, current, step, &random_state);
        ws2812_write(frame, sizeof(frame));
        step++;

        k_msleep(CTREE_LED_REFRESH_MS);
    }
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
K_THREAD_DEFINE(led_thread_id, LED_THREAD_STACK_SIZE, led_worker,
                NULL, NULL, NULL, LED_THREAD_PRIORITY, 0, 0);
