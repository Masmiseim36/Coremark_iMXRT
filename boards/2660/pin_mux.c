/*
 * Copyright 2025-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_common.h"
#include "fsl_iomuxc.h"
#include "pin_mux.h"

/* Debug UART of the MIMXRT2660-EVK: HSP__LPUART_0 on PIO3_30 (TXD) and PIO3_31 (RXD) */
void BOARD_InitDEBUG_UARTPins (void)
{
	IOMUXC_SetPin_Mux_Config (IOMUXC_PIO3_30_HSP_LPUART0_TXD, 0x80U); // Input Buffer Enable: Enables
	IOMUXC_SetPin_Mux_Config (IOMUXC_PIO3_31_HSP_LPUART0_RXD, 0x80U); // Input Buffer Enable: Enables
}

void BOARD_InitPins (void)
{
	BOARD_InitDEBUG_UARTPins ();
}

void BOARD_InitBootPins (void)
{
	BOARD_InitPins ();
}
