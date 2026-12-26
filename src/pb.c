/**
 * @file        pb.c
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
 */

/*
 * ****************************************************************************************************
 * Includes
 * ****************************************************************************************************
*/

#include "pb.h"
#include <stddef.h>

/*
 * ****************************************************************************************************
 * Private function prototypes
 * ****************************************************************************************************
*/

static pb_event_t pb_next(pb_t *handle, bool level, uint32_t now);
static void       pb_put(pb_t *handle, pb_event_t event);

/*
 * ****************************************************************************************************
 * Public function implementations
 * ****************************************************************************************************
*/

/*****************************************************************************************************/
/**
 * @brief Set up a button: its pin, the level it has while pressed, and the times of LONG and REPEAT.
 *
 * The pin is an input from CubeMX, with a pull up when the button goes to ground.
 * A button held already reports PRESS once it has been held PB_DEBOUNCE_MS, and
 * LONG after long_ms, as if it had been pressed now.
 *
 * pb_scan() may run in an interrupt before this is called, and during it: it
 * leaves the button alone until it is set up.
 *
 * @param[out] handle     Handle to set up.
 * @param[in]  port       Port of the pin.
 * @param[in]  pin        The pin.
 * @param[in]  pressed    GPIO_PIN_RESET for a button to ground, GPIO_PIN_SET for one to the supply.
 * @param[in]  long_ms    How long it is held for a LONG, or 0 for none: every press is then a CLICK.
 * @param[in]  repeat_ms  Time between REPEATs after the LONG, or 0 for none.
 */
void pb_init(pb_t *handle, GPIO_TypeDef *port, uint16_t pin, GPIO_PinState pressed, uint32_t long_ms,
             uint32_t repeat_ms)
{
    assert_param(handle != NULL);
    assert_param(port != NULL);
    assert_param((pressed == GPIO_PIN_RESET) || (pressed == GPIO_PIN_SET));

    /* No port makes pb_scan() leave the handle alone while it is filled in. */
    handle->priv.port = NULL;
    __DMB();

    /* The times and held get their values before they are read: with the first
       change of the pin, its press, and its LONG. */
    handle->priv.pin       = pin;
    handle->priv.pressed   = pressed;
    handle->priv.long_ms   = long_ms;
    handle->priv.repeat_ms = repeat_ms;
    handle->priv.level     = false;
    handle->priv.down      = false;
    handle->priv.head      = 0U;
    handle->priv.tail      = 0U;

    __DMB();
    handle->priv.port = port;
}

/*****************************************************************************************************/
/**
 * @brief Read the pin and keep what happened. Call it every 1 to 10 ms, from an interrupt or the loop.
 *
 * Times come from HAL_GetTick(), so the calls need no exact period. A press is
 * seen when it lasts PB_DEBOUNCE_MS and the time from one call to the next: 30 ms
 * with a call every 10 ms. A finger stays longer than that.
 *
 * @param[in,out] handle  The button.
 */
void pb_scan(pb_t *handle)
{
    assert_param(handle != NULL);

    if (handle->priv.port != NULL)
    {
        bool       level = (HAL_GPIO_ReadPin(handle->priv.port, handle->priv.pin) ==
                            handle->priv.pressed);
        pb_event_t event = pb_next(handle, level, HAL_GetTick());

        if (event != PB_EVENT_NONE)
        {
            pb_put(handle, event);
        }
    }
}

/*****************************************************************************************************/
/**
 * @brief Take the oldest event, or PB_EVENT_NONE.
 *
 * Events wait for it in the order they came, PB_EVENTS - 1 of them. One that
 * finds no room is lost, and a REPEAT only comes when every other event is taken,
 * so a value that a held button counts up never runs ahead of what is shown.
 *
 * @param[in,out] handle  The button.
 * @return The event.
 */
pb_event_t pb_read(pb_t *handle)
{
    pb_event_t event = PB_EVENT_NONE;
    uint8_t    tail;

    assert_param(handle != NULL);

    tail = handle->priv.tail;

    if (tail != handle->priv.head)
    {
        /* The event is read only after head said it is there. */
        __DMB();
        event = (pb_event_t)handle->priv.events[tail];
        __DMB();
        handle->priv.tail = (uint8_t)((tail + 1U) % PB_EVENTS);
    }

    return event;
}

/*****************************************************************************************************/
/**
 * @brief Whether the button is pressed now, after the debounce.
 *
 * For two buttons held together, ask both. It changes only in pb_scan(), and
 * with PRESS and CLICK or LONG, though pb_read() may not have taken them yet.
 *
 * @param[in] handle  The button.
 * @return true while it is pressed.
 */
bool pb_is_pressed(const pb_t *handle)
{
    assert_param(handle != NULL);

    return handle->priv.down;
}

/*
 * ****************************************************************************************************
 * Private function implementations
 * ****************************************************************************************************
*/

/*****************************************************************************************************/
/**
 * @brief Work out what a new reading of the pin means.
 *
 * @param[in,out] handle  The button.
 * @param[in]     level   Whether the pin reads pressed.
 * @param[in]     now     HAL_GetTick() of the reading.
 * @return The event, or PB_EVENT_NONE.
 */
static pb_event_t pb_next(pb_t *handle, bool level, uint32_t now)
{
    pb_event_t event = PB_EVENT_NONE;

    if (level != handle->priv.level)
    {
        handle->priv.level      = level;
        handle->priv.changed_at = now;
    }

    if ((level != handle->priv.down) && ((now - handle->priv.changed_at) >= PB_DEBOUNCE_MS))
    {
        handle->priv.down = level;

        if (level)
        {
            /* A press lasts from the change of the pin on, debounce included. */
            handle->priv.down_at = handle->priv.changed_at;
            handle->priv.held    = false;
            event                = PB_EVENT_PRESS;
        }
        else if (!handle->priv.held)
        {
            event = PB_EVENT_CLICK;
        }
        else
        {
            /* Let go after a LONG: that press has had what it means. */
        }
    }
    else if (handle->priv.down && handle->priv.level && (handle->priv.long_ms != 0U))
    {
        if (!handle->priv.held)
        {
            if ((now - handle->priv.down_at) >= handle->priv.long_ms)
            {
                handle->priv.held      = true;
                handle->priv.repeat_at = now;
                event                  = PB_EVENT_LONG;
            }
        }
        else if ((handle->priv.repeat_ms != 0U) &&
                 ((now - handle->priv.repeat_at) >= handle->priv.repeat_ms) &&
                 (handle->priv.head == handle->priv.tail))
        {
            handle->priv.repeat_at = now;
            event                  = PB_EVENT_REPEAT;
        }
        else
        {
            /* Not yet, or the last one is not taken. */
        }
    }
    else
    {
        /* Nothing new. */
    }

    return event;
}

/*****************************************************************************************************/
/**
 * @brief Keep an event for pb_read(), unless every place is taken.
 *
 * Only pb_scan() writes head and only pb_read() writes tail, so the two need no
 * lock between them, even from an interrupt.
 *
 * @param[in,out] handle  The button.
 * @param[in]     event   What happened.
 */
static void pb_put(pb_t *handle, pb_event_t event)
{
    uint8_t head = handle->priv.head;
    uint8_t next = (uint8_t)((head + 1U) % PB_EVENTS);

    if (next != handle->priv.tail)
    {
        handle->priv.events[head] = (uint8_t)event;

        /* The event is written before head says it is there. */
        __DMB();
        handle->priv.head = next;
    }
}
