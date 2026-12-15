/**
 * @file        main.h
 * @brief       Host stub standing in for the CubeMX generated main.h and the HAL.
 *
 * @author      Nima Askari (NimaLTD)
 * @website     https://nimaltd.com
 * @email       nima.askari@gmail.com
 * @github      https://www.github.com/nimaltd
 *
 * @copyright   (c) 2026 Nima Askari (NimaLTD)
 *              SPDX-License-Identifier: Apache-2.0
 *              See LICENSE.md in the project root for the full license text.
 *
 * @note        This file exists only so the library can be compiled and tested
 *              on a PC. It is not part of the shipped library, and it is never
 *              on the include path of a real STM32 build.
 */

#ifndef MAIN_H
#define MAIN_H

/*
 * ****************************************************************************************************
 * Includes
 * ****************************************************************************************************
*/

#include <stdint.h>

/*
 * ****************************************************************************************************
 * Macros
 * ****************************************************************************************************
*/

/* As the HAL defines it with USE_FULL_ASSERT set, so the tests see a NULL
   argument stopped. The tests define assert_failed(). */
#define assert_param(expr)      ((expr) ? (void)0U : assert_failed((uint8_t *)__FILE__, __LINE__))

#define __IO                    volatile

/* A PC needs no barrier between one thread and itself. The tests use each one as
   the moment an interrupt comes. */
#define __DMB()                 test_barrier()

#define GPIO_PIN_3              ((uint16_t)0x0008U)
#define GPIO_PIN_4              ((uint16_t)0x0010U)

/*
 * ****************************************************************************************************
 * Types
 * ****************************************************************************************************
*/

/*****************************************************************************************************/
/**
 * @brief A GPIO port. The tests know it by its address, and its pins are in their model.
 */
typedef struct
{
    uint32_t unused; /**< C wants a member. */

} GPIO_TypeDef;

/*****************************************************************************************************/
/**
 * @brief The level of a pin.
 */
typedef enum
{
    GPIO_PIN_RESET = 0, /**< Low.  */
    GPIO_PIN_SET   = 1, /**< High. */

} GPIO_PinState;

/*
 * ****************************************************************************************************
 * Public function prototypes
 * ****************************************************************************************************
*/

/*****************************************************************************************************/
/**
 * @brief Where a failed assert_param lands. The tests define it.
 */
void assert_failed(uint8_t *file, uint32_t line);

/*****************************************************************************************************/
/**
 * @brief Where a barrier lands, so the tests can play an interrupt there.
 */
void test_barrier(void);

/*****************************************************************************************************/
/**
 * @brief The time in ms, which the tests move by hand.
 */
uint32_t HAL_GetTick(void);

/*****************************************************************************************************/
/**
 * @brief Read a pin, at the level the tests give it.
 */
GPIO_PinState HAL_GPIO_ReadPin(const GPIO_TypeDef *port, uint16_t pin);

#endif /* MAIN_H */
