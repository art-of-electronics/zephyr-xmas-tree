/**
 * @file ctree.h
 * @brief Christmas tree configuration and shared animation state.
 */

#ifndef CTREE_H
#define CTREE_H

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <zephyr/devicetree.h>
#include <zephyr/sys/atomic.h>


/*****************************************************************************
                       PUBLIC DEFINES / MACROS / ENUMS
*****************************************************************************/
#define CTREE_USER_NODE  DT_PATH(zephyr_user)
#define CTREE_LED_COUNT  DT_PROP(CTREE_USER_NODE, led_count)

#define CTREE_LED_REFRESH_MS (50U)

/**
 * @brief Available LED animation patterns.
 */
enum ctree_pattern {
    CTREE_PATTERN_STATIC = 0,     /**< Steady multicolor illumination. */
    CTREE_PATTERN_TWINKLE,        /**< Random on/off twinkling. */
    CTREE_PATTERN_CHASE,          /**< Sequential LED chase. */
    CTREE_PATTERN_BREATHE,        /**< Periodic brightness ramp. */
    CTREE_PATTERN_CLASSIC_RED,    /**< Red LEDs with randomized brightness transitions. */
    CTREE_PATTERN_CLASSIC_GREEN,  /**< Green LEDs with randomized brightness transitions. */
    CTREE_PATTERN_CLASSIC_BLUE,   /**< Blue LEDs with randomized brightness transitions. */
    CTREE_PATTERN_CLASSIC_WHITE,  /**< White LEDs with randomized brightness transitions. */
    CTREE_PATTERN_AURORA,         /**< Phase-shifted RGB color transitions. */
    CTREE_PATTERN_SNOWFALL,       /**< Moving white light with a colored trail on green. */
    CTREE_PATTERN_SPARKLE,        /**< Multicolor randomized brightness transitions. */
    CTREE_PATTERN_COUNT           /**< Number of animation patterns. */
};

/**
 * @brief Currently selected animation pattern.
 */
extern atomic_t ctree_active_pattern;


/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/

#endif // CTREE_H
