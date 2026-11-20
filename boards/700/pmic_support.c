/*
 * Copyright 2023-2025 NXP
 *
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "fsl_common.h"
#include "board.h"
#include "pmic_support.h"

/*******************************************************************************
 * Variables
 ******************************************************************************/
static pca9422_handle_t pca9422Handle;

/*******************************************************************************
 * Code
 ******************************************************************************/
void BOARD_InitPmic(void)
{
    pca9422_regulator_config_t pca9422RegConfig;

    CLOCK_AttachClk(kSENSE_BASE_to_LPI2C15);
    CLOCK_SetClkDiv(kCLOCK_DivLpi2c15Clk, 1U);
    RESET_ClearPeripheralReset(kLPI2C15_RST_SHIFT_RSTn);
    BOARD_PMIC_I2C_Init();

    /* Unlike the NXP SDK, PCA9422_InitRegulator() isn't called: it would reprogram all regulators with the driver
       defaults and switch the buck converters to DVS pin control. */
    PCA9422_GetRegulatorDefaultConfig(&pca9422RegConfig);
    pca9422Handle.I2C_SendFunc    = BOARD_PMIC_I2C_Send;
    pca9422Handle.I2C_ReceiveFunc = BOARD_PMIC_I2C_Receive;
    pca9422Handle.slaveAddress    = pca9422RegConfig.slaveAddress;
}

/* Get the output type for RegulatorSwitch1, 2, 3 for the given power mode. */
static pca9422_vout_t BOARD_GetSW123VoutType(pca9422_power_mode_t curMode)
{
    pca9422_vout_t voutType = kPCA9422_SWDVS0Vout;
    switch (curMode)
    {
        case kPCA9422_ActiveModeDVS0:
            voutType = kPCA9422_SWDVS0Vout;
            break;
        case kPCA9422_ActiveModeDVS1:
            voutType = kPCA9422_SWDVS1Vout;
            break;
        case kPCA9422_ActiveModeDVS2:
            voutType = kPCA9422_SWDVS2Vout;
            break;
        case kPCA9422_ActiveModeDVS3:
            voutType = kPCA9422_SWDVS3Vout;
            break;
        case kPCA9422_ActiveModeDVS4:
            voutType = kPCA9422_SWDVS4Vout;
            break;
        case kPCA9422_ActiveModeDVS5:
            voutType = kPCA9422_SWDVS5Vout;
            break;
        case kPCA9422_ActiveModeDVS6:
            voutType = kPCA9422_SWDVS6Vout;
            break;
        case kPCA9422_ActiveModeDVS7:
            voutType = kPCA9422_SWDVS7Vout;
            break;
        case kPCA9422_SleepMode:
            voutType = kPCA9422_RegSleepVout;
            break;
        case kPCA9422_StandbyMode:
        case kPCA9422_DPStandbyMode:
            voutType = kPCA9422_RegStandbyVout;
            break;
        default:
            voutType = kPCA9422_SWDVS0Vout; /* Default to DVS0 */
            break;
    }
    return voutType;
}

void BOARD_SetPmicVdd2Voltage(uint32_t volt)
{
    pca9422_power_mode_t currMode;

    PCA9422_GetCurrentPowerMode(&pca9422Handle, &currMode);
    PCA9422_SetRegulatorVoltage(&pca9422Handle, kPCA9422_RegulatorSwitch1, BOARD_GetSW123VoutType(currMode), volt);
}

void BOARD_SetPmicVdd1Voltage(uint32_t volt)
{
    pca9422_power_mode_t currMode;

    PCA9422_GetCurrentPowerMode(&pca9422Handle, &currMode);
    PCA9422_SetRegulatorVoltage(&pca9422Handle, kPCA9422_RegulatorSwitch3, BOARD_GetSW123VoutType(currMode), volt);
}

uint32_t BOARD_GetPmicVdd2Voltage(void)
{
    pca9422_power_mode_t currMode;
    uint32_t volt = 0U;

    PCA9422_GetCurrentPowerMode(&pca9422Handle, &currMode);
    PCA9422_GetRegulatorVoltage(&pca9422Handle, kPCA9422_RegulatorSwitch1, BOARD_GetSW123VoutType(currMode), &volt);
    return volt;
}

uint32_t BOARD_GetPmicVdd1Voltage(void)
{
    pca9422_power_mode_t currMode;
    uint32_t volt = 0U;

    PCA9422_GetCurrentPowerMode(&pca9422Handle, &currMode);
    PCA9422_GetRegulatorVoltage(&pca9422Handle, kPCA9422_RegulatorSwitch3, BOARD_GetSW123VoutType(currMode), &volt);
    return volt;
}
