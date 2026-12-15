/**
 * @file        pb.h
 * @brief       Push buttons on any GPIO pin, on the STM32 HAL: debounced, with long press and repeat.
 *
 * @author      Nima Askari (NimaLTD)
 * @website     https://nimaltd.com
 * @email       nima.askari@gmail.com
 * @github      https://www.github.com/nimaltd
 * @linkedin    https://www.linkedin.com/in/nimaltd
 * @youtube     https://www.youtube.com/@nimaltd
 * @instagram   https://instagram.com/github.nimaltd
 *
 * @copyright   (c) 2026 Nima Askari (NimaLTD)
 *              SPDX-License-Identifier: Apache-2.0
 *              See LICENSE.md in the project root for the full license text.
 *
 * @note        pb_scan() and pb_read() may run in two places at once: pb_scan()
 *              in an interrupt, such as SysTick or a timer, and pb_read() in the
 *              main loop or one thread. Each of them has one caller for a button.
 */

#ifndef PB_H
#define PB_H

/*
 * ****************************************************************************************************
 * Includes
 * ****************************************************************************************************
*/

#include <stdbool.h>
#include <stdint.h>

#include "main.h"
#include "pb_version.h"

#ifdef __cplusplus
extern "C"
{
#endif

/*
 * ****************************************************************************************************
 * Macros
 * ****************************************************************************************************
*/

/** How long a pin has to keep a new level before it counts, so bounce and noise are left out. */
#define PB_DEBOUNCE_MS          20U

/** The events a button keeps until pb_read() takes them. One place stays free. */
#define PB_EVENTS               8U

/*
 * ****************************************************************************************************
 * Types
 * ****************************************************************************************************
*/

/*****************************************************************************************************/
/**
 * @brief What pb_read() reports.
 */
typedef enum
{
    PB_EVENT_NONE   = 0, /**< Nothing new.                                               */
    PB_EVENT_PRESS  = 1, /**< Pressed.                                                   */
    PB_EVENT_CLICK  = 2, /**< Let go before long_ms.                                     */
    PB_EVENT_LONG   = 3, /**< Held for long_ms, and still held.                          */
    PB_EVENT_REPEAT = 4, /**< Still held, repeat_ms after the last LONG or REPEAT.       */

} pb_event_t;

/*****************************************************************************************************/
/**
 * @brief One button. Declare one for each and hand it to pb_init().
 */
typedef struct
{
    GPIO_TypeDef  *port;              /**< Its port. NULL until pb_init() is done.          */
    uint16_t      pin;                /**< Its pin.                                         */
    GPIO_PinState pressed;            /**< The level the pin has while it is pressed.       */
    uint32_t      long_ms;            /**< When it is a LONG, 0 for never.                  */
    uint32_t      repeat_ms;          /**< Time between REPEATs, 0 for none.                */
    uint32_t      changed_at;         /**< When the pin last changed its level.             */
    uint32_t      down_at;            /**< When this press began.                           */
    uint32_t      repeat_at;          /**< When the last LONG or REPEAT came.               */
    bool          level;              /**< Pressed, as the pin read last time.              */
    __IO bool     down;               /**< Pressed, once the pin has kept it long enough.   */
    bool          held;               /**< This press has had its LONG.                     */
    __IO uint8_t  head;               /**< Where pb_scan() puts the next event.             */
    __IO uint8_t  tail;               /**< Where pb_read() takes the next one from.         */
    uint8_t       events[PB_EVENTS];  /**< The events pb_read() has not taken yet.          */

} pb_t;

/*
 * ****************************************************************************************************
 * Public function prototypes
 * ****************************************************************************************************
*/

/*****************************************************************************************************/
/**
 * @brief Set up a button: its pin, the level it has while pressed, and the times of LONG and REPEAT.
 */
void pb_init(pb_t *handle, GPIO_TypeDef *port, uint16_t pin, GPIO_PinState pressed, uint32_t long_ms,
             uint32_t repeat_ms);

/*****************************************************************************************************/
/**
 * @brief Read the pin and keep what happened. Call it every 1 to 10 ms, from an interrupt or the loop.
 */
void pb_scan(pb_t *handle);

/*****************************************************************************************************/
/**
 * @brief Take the oldest event, or PB_EVENT_NONE.
 */
pb_event_t pb_read(pb_t *handle);

/*****************************************************************************************************/
/**
 * @brief Whether the button is pressed now, after the debounce.
 */
bool pb_is_pressed(const pb_t *handle);

#ifdef __cplusplus
}
#endif

#endif /* PB_H */
