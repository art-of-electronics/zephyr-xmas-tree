/**
 * @file patterns.c
 * @brief Christmas tree LED animation rendering.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stdint.h>
#include <string.h>

#include <zephyr/sys/util.h>

#include "patterns.h"


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
#define TWINKLE_MIN_MS      (100U)
#define TWINKLE_MAX_MS      (600U)
#define CHASE_PERIOD_MS     (150U)
#define BREATHE_PERIOD_MS   (1600U)
#define CLASSIC_MIN_MS      (1000U)
#define CLASSIC_MAX_MS      (2500U)

#define MS_TO_STEPS(ms)     ((ms) / CTREE_LED_REFRESH_MS)

#define GRB_CHANNELS        (3U)
#define STAR_INDEX          (0U)
#define FIRST_BAUBLE        (1U)
#define STAR_GREEN          (4U)
#define STAR_RED            (8U)
#define BREATHE_STEPS       (32U)
#define BREATHE_HALF_STEPS  (16U)
#define BREATHE_SCALE       (16U)
#define CLASSIC_MIN         (1U)
#define CLASSIC_MAX         (12U)

#define AURORA_COLOR_STEPS      (32U)
#define AURORA_COLOR_CYCLE      (3U * AURORA_COLOR_STEPS)
#define AURORA_COLOR_OFFSET     (9U)
#define AURORA_SPEED_DIVIDER    (2U)
#define AURORA_MAX_BRIGHTNESS   (8U)

#define SNOWFALL_SPEED_DIVIDER  (4U)
#define SNOWFALL_GREEN_LEVEL    (2U)
#define SNOWFALL_WHITE_LEVEL    (8U)
#define SNOWFALL_TRAIL_RED      (2U)
#define SNOWFALL_TRAIL_GREEN    (3U)
#define SNOWFALL_TRAIL_BLUE     (4U)

#define SPARKLE_MIN_LEVEL   (8U)
#define SPARKLE_GAIN        (2U)

#define BAUBLE_COUNT (CTREE_LED_COUNT - FIRST_BAUBLE)

#define CLASSIC_LEVEL_RANGE (((CLASSIC_MAX - CLASSIC_MIN) * BREATHE_SCALE) + 1U)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
struct rgb {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
};

static const struct rgb palette[] = {
    {8U, 0U, 0U},   /* red */
    {0U, 5U, 0U},   /* green */
    {0U, 0U, 8U},   /* blue */
    {5U, 0U, 4U},   /* pink */
    {8U, 2U, 0U},   /* orange */
    {3U, 0U, 6U},   /* violet */
};

static uint8_t palette_indices[BAUBLE_COUNT];


/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/
/**
 * @brief Advance the Xorshift32 generator.
 * @param [in,out] state Nonzero generator state.
 * @return Next pseudorandom value.
 */
static uint32_t random_next(uint32_t *state)
{
    uint32_t value = *state;

    value ^= (value << 13U);
    value ^= (value >> 17U);
    value ^= (value << 5U);

    *state = value;
    return value;
}

/**
 * @brief Select a random duration in animation steps.
 * @param [in,out] state Generator state.
 * @param [in] min_ms Minimum duration in milliseconds.
 * @param [in] max_ms Maximum duration in milliseconds.
 * @return Duration in refresh steps.
 */
static uint8_t random_duration(uint32_t *state, uint32_t min_ms, uint32_t max_ms)
{
    const uint32_t min_steps = MS_TO_STEPS(min_ms);
    const uint32_t max_steps = MS_TO_STEPS(max_ms);

    return (uint8_t)(min_steps + (random_next(state) % (max_steps - min_steps + 1U)));
}

/**
 * @brief Write a brightness-scaled LED color in GRB order.
 * @param [out] frame LED frame.
 * @param [in] led_index LED index.
 * @param [in] color RGB color.
 * @param [in] brightness Brightness scale factor.
 */
static void set_grb(uint8_t *frame, size_t led_index, const struct rgb *color, uint8_t brightness)
{
    const size_t offset = led_index * GRB_CHANNELS;

    frame[offset] = (uint8_t)(((uint32_t)color->green * brightness) / BREATHE_SCALE);
    frame[offset + 1U] = (uint8_t)(((uint32_t)color->red * brightness) / BREATHE_SCALE);
    frame[offset + 2U] = (uint8_t)(((uint32_t)color->blue * brightness) / BREATHE_SCALE);
}

/**
 * @brief Calculate the phase-shifted aurora color.
 * @param [in] led_index LED index.
 * @param [in] step Animation step.
 * @return Calculated RGB color.
 */
static struct rgb aurora_color(size_t led_index, uint32_t step)
{
    struct rgb color = {0U, 0U, 0U};

    const uint32_t phase = ((step / AURORA_SPEED_DIVIDER) +
                            ((uint32_t)led_index * AURORA_COLOR_OFFSET)) % AURORA_COLOR_CYCLE;
    const uint32_t segment = phase / AURORA_COLOR_STEPS;

    const uint8_t value = (uint8_t)(((phase % AURORA_COLOR_STEPS) * AURORA_MAX_BRIGHTNESS) /
                                    AURORA_COLOR_STEPS);

    switch (segment) {
    case 0U:
        color.red = AURORA_MAX_BRIGHTNESS - value;
        color.green = value;
        break;
    case 1U:
        color.green = AURORA_MAX_BRIGHTNESS - value;
        color.blue = value;
        break;
    case 2U:
        color.blue = AURORA_MAX_BRIGHTNESS - value;
        color.red = value;
        break;
    default:
        break;
    }

    return color;
}


/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
void patterns_init(uint32_t *random_state)
{
    for (size_t i = 0U; i < BAUBLE_COUNT; i++) {
        palette_indices[i] = (uint8_t)(i % ARRAY_SIZE(palette));
    }

    for (size_t i = BAUBLE_COUNT - 1U; i > 0U; i--) {
        const size_t j = random_next(random_state) % (i + 1U);
        const uint8_t tmp = palette_indices[i];

        palette_indices[i] = palette_indices[j];
        palette_indices[j] = tmp;
    }
}

void patterns_render(uint8_t *frame, enum ctree_pattern pattern,
                     uint32_t step, uint32_t *random_state)
{
    uint8_t level = BREATHE_SCALE;

    memset(frame, 0, CTREE_LED_COUNT * GRB_CHANNELS);

    if (CTREE_PATTERN_BREATHE == pattern) {
        const uint32_t cycle_steps = MS_TO_STEPS(BREATHE_PERIOD_MS);
        const uint32_t phase = ((step % cycle_steps) * BREATHE_STEPS) / cycle_steps;

        level = (uint8_t)((phase < BREATHE_HALF_STEPS) ? (phase) : (BREATHE_STEPS - phase));
    }

    for (size_t i = FIRST_BAUBLE; i < CTREE_LED_COUNT; i++) {
        const size_t palette_index = palette_indices[i - FIRST_BAUBLE];
        const struct rgb *color = &palette[palette_index];
        struct rgb effect_color = {0U, 0U, 0U};
        uint8_t brightness = level;

        switch (pattern) {
        case CTREE_PATTERN_STATIC:
            break;

        case CTREE_PATTERN_CHASE:
            if (i != (FIRST_BAUBLE +((step / MS_TO_STEPS(CHASE_PERIOD_MS)) % BAUBLE_COUNT))) {
                brightness = 0U;
            }
            break;

        case CTREE_PATTERN_TWINKLE: {
            static uint8_t remaining[CTREE_LED_COUNT] = {0};
            static uint8_t levels[CTREE_LED_COUNT] = {0};

            if ((0U == step) || (0U == remaining[i])) {
                remaining[i] = random_duration(random_state, TWINKLE_MIN_MS, TWINKLE_MAX_MS);
                levels[i] = (0U == (random_next(random_state) & 0x3U)) ? (0U) : (BREATHE_SCALE);
            }

            brightness = levels[i];
            remaining[i]--;

            break;
        }

        case CTREE_PATTERN_SPARKLE:
        case CTREE_PATTERN_CLASSIC_RED:
        case CTREE_PATTERN_CLASSIC_GREEN:
        case CTREE_PATTERN_CLASSIC_BLUE:
        case CTREE_PATTERN_CLASSIC_WHITE: {
            static uint16_t levels[CTREE_LED_COUNT] = {0};
            static uint16_t starts[CTREE_LED_COUNT] = {0};
            static uint16_t targets[CTREE_LED_COUNT] = {0};
            static uint8_t durations[CTREE_LED_COUNT] = {0};
            static uint8_t elapsed[CTREE_LED_COUNT] = {0};

            static const struct rgb green = {
                .red = 0U,
                .green = BREATHE_SCALE,
                .blue = 0U
            };
            static const struct rgb red = {
                .red = BREATHE_SCALE,
                .green = 0U,
                .blue = 0U
            };
            static const struct rgb blue = {
                .red = 0U,
                .green = 0U,
                .blue = BREATHE_SCALE
            };
            static const struct rgb white = {
                .red = SNOWFALL_WHITE_LEVEL,
                .green = SNOWFALL_WHITE_LEVEL,
                .blue = SNOWFALL_WHITE_LEVEL
            };


            if ((0U == step) || (0U == durations[i])) {
                levels[i] = (uint16_t)((CLASSIC_MIN * BREATHE_SCALE) +
                                       (random_next(random_state) % CLASSIC_LEVEL_RANGE));
                starts[i] = levels[i];
                targets[i] = (uint16_t)((CLASSIC_MIN * BREATHE_SCALE) +
                                        (random_next(random_state) % CLASSIC_LEVEL_RANGE));
                durations[i] = random_duration(random_state, CLASSIC_MIN_MS, CLASSIC_MAX_MS);
                elapsed[i] = 0U;
            }

            const int32_t delta = (int32_t)targets[i] - (int32_t)starts[i];
            levels[i] = (uint16_t)((int32_t)starts[i] + ((delta * elapsed[i]) / durations[i]));

            if (elapsed[i] >= durations[i]) {
                starts[i] = levels[i];
                targets[i] = (uint16_t)((CLASSIC_MIN * BREATHE_SCALE) +
                                        (random_next(random_state) % CLASSIC_LEVEL_RANGE));
                durations[i] = random_duration(random_state, CLASSIC_MIN_MS, CLASSIC_MAX_MS);
                elapsed[i] = 0U;
            }

            elapsed[i]++;

            brightness = (uint8_t)(levels[i] / BREATHE_SCALE);

            if (CTREE_PATTERN_CLASSIC_RED == pattern) {
                color = &red;
            }
            else if (CTREE_PATTERN_CLASSIC_GREEN == pattern) {
                color = &green;
            }
            else if (CTREE_PATTERN_CLASSIC_BLUE == pattern) {
                color = &blue;
            }
            else if (CTREE_PATTERN_CLASSIC_WHITE == pattern) {
                color = &white;
            }
            else {
                brightness = (brightness * SPARKLE_GAIN) + SPARKLE_MIN_LEVEL;
            }

            break;
        }

        case CTREE_PATTERN_AURORA:
            effect_color = aurora_color(i, step);
            color = &effect_color;
            break;

        case CTREE_PATTERN_SNOWFALL: {
            const size_t snow_position = FIRST_BAUBLE +
            ((step / SNOWFALL_SPEED_DIVIDER) %
            (CTREE_LED_COUNT - FIRST_BAUBLE));

            effect_color.red = 0U;
            effect_color.green = SNOWFALL_GREEN_LEVEL;
            effect_color.blue = 0U;

            if (i == snow_position) {
                effect_color.red = SNOWFALL_WHITE_LEVEL;
                effect_color.green = SNOWFALL_WHITE_LEVEL;
                effect_color.blue = SNOWFALL_WHITE_LEVEL;
            } else if (i + 1U == snow_position) {
                effect_color.red = SNOWFALL_TRAIL_RED;
                effect_color.green = SNOWFALL_TRAIL_GREEN;
                effect_color.blue = SNOWFALL_TRAIL_BLUE;
            }

            color = &effect_color;
            break;
        }

        case CTREE_PATTERN_BREATHE:
            break;

        default:
            brightness = 0U;
            break;
        }

        set_grb(frame, i, color, brightness);
    }

    /* The star is deliberately independent of the pattern. */
    frame[STAR_INDEX * GRB_CHANNELS] = STAR_GREEN;
    frame[(STAR_INDEX * GRB_CHANNELS) + 1U] = STAR_RED;
    frame[(STAR_INDEX * GRB_CHANNELS) + 2U] = 0U;
}
