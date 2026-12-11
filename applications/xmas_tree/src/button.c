/**
 * @file button.c
 * @brief Debounced button polling and animation selection.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdbool.h>
#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>

#include "ctree.h"


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
#define BUTTON_THREAD_STACK_SIZE (384U)
#define BUTTON_THREAD_PRIORITY   (6)
#define BUTTON_POLL_MS           (10U)
#define BUTTON_DEBOUNCE_SAMPLES  (3U)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
static const struct gpio_dt_spec button = GPIO_DT_SPEC_GET(CTREE_USER_NODE, button_gpios);


/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
/**
 * @brief Poll and debounce the button and select the next pattern.
 * @param [in] p1 Unused.
 * @param [in] p2 Unused.
 * @param [in] p3 Unused.
 */
static void button_worker(void *p1, void *p2, void *p3)
{
    bool previous_sample = false;
    bool stable_pressed = false;
    uint8_t stable_samples = 0U;
    int ret = 0;

    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    if (false == gpio_is_ready_dt(&button)) {
        return;
    }

    ret = gpio_pin_configure_dt(&button, GPIO_INPUT | GPIO_PULL_UP);
    if (0 != ret) {
        return;
    }

    while (true) {
        ret = gpio_pin_get_dt(&button);
        if (0 <= ret) {
            const bool sample_pressed = (0 != ret);

            if (sample_pressed == previous_sample) {
                if (stable_samples < BUTTON_DEBOUNCE_SAMPLES) {
                    stable_samples++;
                }
            } else {
                previous_sample = sample_pressed;
                stable_samples = 1U;
            }

            if ((stable_samples >= BUTTON_DEBOUNCE_SAMPLES) && (sample_pressed != stable_pressed)) {
                stable_pressed = sample_pressed;

                if (true == stable_pressed) {
                    atomic_val_t next = atomic_get(&ctree_active_pattern);
                    next = (next + 1) % CTREE_PATTERN_COUNT;
                    atomic_set(&ctree_active_pattern, next);
                }
            }
        }

        k_msleep(BUTTON_POLL_MS);
    }
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
K_THREAD_DEFINE(button_thread_id, BUTTON_THREAD_STACK_SIZE, button_worker,
                NULL, NULL, NULL, BUTTON_THREAD_PRIORITY, 0, 0);
