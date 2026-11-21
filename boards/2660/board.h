/*
 * Copyright 2025-2026 NXP
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Reduced board support for the MIMXRT2660-EVK (NXP iMXRT2660, Cortex-M85).
 * Derived from the NXP MCUX SDK board files, trimmed to what the Coremark port needs.
 */

#ifndef _BOARD_H_
#define _BOARD_H_

#include "clock_config.h"
#include "fsl_common.h"
#include "fsl_clock.h"
#include "fsl_trdc_soc.h"

/*******************************************************************************
 * Definitions
 ******************************************************************************/
/*! @brief The board name */
#define BOARD_NAME "MIMXRT2660-EVK"

/*! @brief Route every TRDC master to the privileged (domain 0) view.
 *  Selects the exhaustive branch of BOARD_ConfigTRDC() which walks every MAIN / CMPT / WAKE / AUDIO / COMM / MEDIA
 *  master and pins its MDA to DID=0. Set to 0 to fall back to the minimal init. */
#ifndef BOARD_TRDC_ALL_MASTER_TO_PREVELEGE_DOMAIN
	#define BOARD_TRDC_ALL_MASTER_TO_PREVELEGE_DOMAIN 1
#endif

/*! @brief The UART used for the debug output: HSP__LPUART_0 (PIO3_30 = TXD, PIO3_31 = RXD) */
#define BOARD_DEBUG_UART_CLK_FREQ CLOCK_GetRootClockFreq(kCLOCK_Root_MAIN_lpuart0_fclk)
#ifndef BOARD_DEBUG_UART_INSTANCE
	#define BOARD_DEBUG_UART_INSTANCE 0U
#endif
#ifndef BOARD_DEBUG_UART_BAUDRATE
	#define BOARD_DEBUG_UART_BAUDRATE (115200U)
#endif

/*! @brief The board flash size (XSPI0 NOR flash) */
#define BOARD_FLASH_SIZE (0x800000U)

/* ELE API related macros */
#define RELEASE_RDC               (0x17C40206u)
#define RELEASE_RDC_SIZE          (0x2u)
#define RELEASE_RDC_RESPONSE_HDR  (0xE1C40206u)
#define ALL_RDC                   (0xAAu)
#define SHIFT_8                   (8u)
#define RESPONSE_SUCCESS          (0xd6u)
#define RESPONSE_ALREADY_GRANTED  (0xd329u)

#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus */


// Workaround - usually this should be in fsl_clock.h
#define kCLOCK_CoreSysClk kCLOCK_Root_CMPT_cpu_clk
inline uint32_t CLOCK_GetFreq (enum _clock_root name)
{
	return CLOCK_GetRootClockFreq (name);
}

/*******************************************************************************
 * API
 ******************************************************************************/
/*! @brief Early initialization, called by SystemInit(): enables the TCM, the I-cache and the LLC. */
void BOARD_EarlyInit (void);

/*! @brief Disable cache and MPU and clear all MPU regions. */
void BOARD_ResetMPU (void);

/*! @brief Install the MPU map and enable the caches. */
void BOARD_ConfigMPU (void);

/*! @brief Request the release of the TRDC from the ELE. */
void BOARD_RequestTRDC (void);

/*! @brief Release the TRDC from the ELE and assign the bus masters to the domain 0. */
void BOARD_ConfigTRDC (void);

/*! @brief MPU, power framework, boot clocks (HP run) and TRDC. Must be called once at start of main(). */
void BOARD_CommonSetting (void);

#if defined(__cplusplus)
}
#endif /* __cplusplus */

#endif /* _BOARD_H_ */
