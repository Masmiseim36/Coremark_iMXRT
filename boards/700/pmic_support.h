/*
 * Copyright 2023-2025 NXP
 *
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */
#ifndef _PMIC_SUPPORT_H_
#define _PMIC_SUPPORT_H_

#include "fsl_pca9422.h"
#include "fsl_power.h"

/*******************************************************************************
 * API
 ******************************************************************************/
#if defined(__cplusplus)
extern "C" {
#endif /* __cplusplus*/

/*!
 * @brief  Initialize the PMIC I2C interface (LPI2C15) and the PMIC handle.
 * The configuration of the PMIC regulators set up by the board is kept.
 */
void BOARD_InitPmic(void);
/*!
 *  @brief  Set PMIC for VDD1 voltage.
 *  Note, disable LDO1 by POWER_SetVdd1SupplySrc(kVddSrc_PMIC) before changing PMIC supply.
 *  @param  volt: the voltage in uV to be set.
 */
void BOARD_SetPmicVdd1Voltage(uint32_t volt);
/*!
 *  @brief  Set PMIC for VDD2 voltage.
 *  Note, disable LDO2 by POWER_SetVdd2SupplySrc(kVddSrc_PMIC) before changing PMIC supply.
 *  @param  volt: the voltage in uV to be set.
 */
void BOARD_SetPmicVdd2Voltage(uint32_t volt);
/*!
 *  @brief  Get the VDD1 voltage set in the PMIC.
 *  @return the voltage in uV.
 */
uint32_t BOARD_GetPmicVdd1Voltage(void);
/*!
 *  @brief  Get the VDD2 voltage set in the PMIC.
 *  @return the voltage in uV.
 */
uint32_t BOARD_GetPmicVdd2Voltage(void);

#if defined(__cplusplus)
}
#endif /* __cplusplus*/

#endif /* _PMIC_SUPPORT_H_ */
