/**
 * @file ws2812.c
 * @brief Timing-controlled WS2812B GPIO driver.
 */

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <errno.h>
#include <stddef.h>
#include <stdint.h>

#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/util.h>
#include <soc.h>

#include "ctree.h"
#include "ws2812.h"


/*****************************************************************************
                          PRIVATE DEFINES / MACROS
*****************************************************************************/
#define WS2812_RESET_US     (80U)
#define WS2812_CLOCK_HZ     (48000000U)
#define WS2812_BSRR_SHIFT   (16U)


/*****************************************************************************
                     PRIVATE STRUCTS / ENUMS / VARIABLES
*****************************************************************************/
BUILD_ASSERT(CONFIG_SYS_CLOCK_HW_CYCLES_PER_SEC == WS2812_CLOCK_HZ, "WS2812 bitbang timings assume 48 MHz CPU clock");
BUILD_ASSERT(CTREE_LED_COUNT > 1U, "At least a star and one bauble are required");

static const struct gpio_dt_spec data_pin = GPIO_DT_SPEC_GET(CTREE_USER_NODE, ws2812_gpios);
static GPIO_TypeDef *const gpio_regs = (GPIO_TypeDef *) DT_REG_ADDR(DT_GPIO_CTLR(CTREE_USER_NODE, ws2812_gpios));


/*****************************************************************************
                       PRIVATE FUNCTION IMPLEMENTATIONS
*****************************************************************************/

/*****************************************************************************
                           INTERFACE IMPLEMENTATION
*****************************************************************************/
/**
 * @brief Transmit bytes using cycle-timed GPIO writes.
 * @param [in] bsrr GPIO bit set/reset register address.
 * @param [in] pin_set GPIO set mask.
 * @param [in] pin_reset GPIO reset mask.
 * @param [in] buffer Data to transmit.
 * @param [in] size Number of bytes.
 */
extern void ws2812_send_asm(volatile uint32_t *bsrr, uint32_t pin_set,
                            uint32_t pin_reset, const uint8_t *buffer, uint32_t size);

int ws2812_init(void)
{
    if (true != gpio_is_ready_dt(&data_pin)) {
        return -ENODEV;
    }

    return gpio_pin_configure_dt(&data_pin, GPIO_OUTPUT_INACTIVE);
}

void ws2812_write(const uint8_t *buffer, size_t length)
{
    unsigned int key = 0U;
    const uint32_t pin_set = BIT(data_pin.pin);
    const uint32_t pin_reset = (pin_set << WS2812_BSRR_SHIFT);

    if ((NULL == buffer) || (0U == length)) {
        return;
    }

    key = irq_lock();
    ws2812_send_asm(&gpio_regs->BSRR, pin_set, pin_reset, buffer, (uint32_t)length);
    irq_unlock(key);

    k_busy_wait(WS2812_RESET_US);
}
