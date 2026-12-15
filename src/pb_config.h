/**
 * @file        pb_config.h
 * @brief       Build time configuration for the pb library.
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
 * @note        Your settings go between the USER CODE markers. The installer
 *              replaces the rest of this file on every update and keeps what
 *              is between them, so a setting you changed is never lost.
 */

#ifndef PB_CONFIG_H
#define PB_CONFIG_H

/*
 * ****************************************************************************************************
 * Configuration
 * ****************************************************************************************************
*/

/* USER CODE BEGIN PB_CONFIGURATION */

/* How long a pin has to keep a new level before it counts, in ms, so bounce and
   noise are left out. Raise it for a switch that bounces longer. */
#define PB_DEBOUNCE_MS          20U

/* Places in each button's event queue. One is always kept free, so PB_EVENTS - 1
   events wait for pb_read(). Each place is one byte of RAM in every pb_t.
   2 to 256. */
#define PB_EVENTS               8U

/* USER CODE END PB_CONFIGURATION */

#endif /* PB_CONFIG_H */
