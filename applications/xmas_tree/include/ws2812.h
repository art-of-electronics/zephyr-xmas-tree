/**
 * @file ws2812.h
 * @brief WS2812B LED driver interface.
 */

#ifndef WS2812_H
#define WS2812_H

/*****************************************************************************
                                    INCLUDES
*****************************************************************************/
#include <stddef.h>
#include <stdint.h>


/*****************************************************************************
                       PUBLIC DEFINES / MACROS / ENUMS
*****************************************************************************/

/*****************************************************************************
                         PUBLIC INTERFACE DECLARATION
*****************************************************************************/
/**
 * @brief Configure the WS2812B data GPIO.
 * @return 0 on success or a negative error code.
 */
int ws2812_init(void);

/**
 * @brief Transmit a GRB frame and wait for the reset interval.
 * @param [in] buffer Frame data.
 * @param [in] length Frame length in bytes.
 * @note Interrupts are locked during transmission.
 */
void ws2812_write(const uint8_t *buffer, size_t length);

#endif // WS2812_H
