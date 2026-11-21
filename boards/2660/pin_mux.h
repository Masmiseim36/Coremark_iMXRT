/*
 * Copyright 2025-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef _PIN_MUX_H_
#define _PIN_MUX_H_

#if defined(__cplusplus)
extern "C" {
#endif

/*!
 * @brief Calls initialization functions.
 */
void BOARD_InitBootPins (void);

/*!
 * @brief Configures the pin routing of the debug UART (HSP__LPUART_0: PIO3_30 = TXD, PIO3_31 = RXD).
 */
void BOARD_InitDEBUG_UARTPins (void);

/*!
 * @brief Configures all pins used by the application (debug UART).
 */
void BOARD_InitPins (void);

#if defined(__cplusplus)
}
#endif

#endif /* _PIN_MUX_H_ */
