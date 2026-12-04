/* Copyright 2021-2026 Markus Klein

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

    http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License. */

#include "board.h"
#include "port.h"
#include "pin_mux.h"
#include "fsl_device_registers.h"
#if (defined(MIMXRT735S_cm33_core0_SERIES) || defined(MIMXRT735S_cm33_core1_SERIES) || \
	 defined(MIMXRT758S_cm33_core0_SERIES) || defined(MIMXRT758S_cm33_core1_SERIES) || \
	 defined(MIMXRT798S_cm33_core0_SERIES) || defined(MIMXRT798S_cm33_core1_SERIES))
	#include "fsl_power.h"
	#include "pmic_support.h"
#endif


#if (defined(MIMXRT735S_cm33_core0_SERIES) || defined(MIMXRT758S_cm33_core0_SERIES) || defined(MIMXRT798S_cm33_core0_SERIES))
	void StartCore (void)
	{
		// Start CPU1 (sense domain), compare mcmgr_start_core_internal() of the NXP SDK.
		// The AHBSC and the main clock of the sense domain are already configured (see above).

		// Power up the SRAM partitions 18 to 29 (SRAM arbiter 1, contains the RAM of CPU1)
		PMC0->PDRUNCFG2 &= ~0x3FFC0000U;
		PMC0->PDRUNCFG3 &= ~0x3FFC0000U;
		POWER_ApplyPD ();

		// When CPU1 is debugged, the debugger script (iMXRT700_Target.js) has already released it from reset and
		// the debugger has loaded and started its application. CPU1 must not be touched then (once released, it
		// can't be put back into reset by RSTCTL3).
		if ((RSTCTL3->PRSTCTL0 & RSTCTL3_PRSTCTL0_CPU1_MASK) != 0UL)
		{
			// CPU1 has no access to XSPI0 and can't execute in place. The CPU1 image is linked to its SRAM (memory
			// map macros of the core1 project) and stored in the flash directly after the CPU0 image ("Additional
			// Load File" of the core0 project).
			extern uint32_t __XSPI0_segment_end__[];
			static constexpr uint32_t Cpu1ImageAddress = 0x00600000;
			static constexpr uint32_t Cpu1ImageSize    = 0x10000;
			memcpy (reinterpret_cast<void *>(Cpu1ImageAddress), __XSPI0_segment_end__, Cpu1ImageSize);
			__DSB ();

			GlikeyWriteEnable (GLIKEY4, 1U);
			SYSCON3->CPU1_NSVTOR = Cpu1ImageAddress >> 7U;
			SYSCON3->CPU1_SVTOR  = Cpu1ImageAddress >> 7U;
			GlikeyClearConfig (GLIKEY4);

			CLOCK_EnableClock (kCLOCK_Cpu1);
			RESET_ClearPeripheralReset (kCPU1_RST_SHIFT_RSTn);
			SYSCON3->CPU_STATUS &= ~SYSCON3_CPU_STATUS_CPU_WAIT_MASK;
		}
	}

	bool HasSecondCore (void)
	{
		return true;
	}
#endif // #if (defined(MIMXRT735S_cm33_core0_SERIES) || defined(MIMXRT758S_cm33_core0_SERIES) || defined(MIMXRT798S_cm33_core0_SERIES))

#if (defined(MIMXRT735S_cm33_core0_SERIES) || defined(MIMXRT735S_cm33_core1_SERIES) || \
	 defined(MIMXRT758S_cm33_core0_SERIES) || defined(MIMXRT758S_cm33_core1_SERIES) || \
	 defined(MIMXRT798S_cm33_core0_SERIES) || defined(MIMXRT798S_cm33_core1_SERIES))
	uint32_t InitUartClock (void)
	{
		// Functional clock of the LP_FLEXCOMM
		#if (defined(MIMXRT735S_cm33_core0_SERIES) || defined(MIMXRT758S_cm33_core0_SERIES) || defined(MIMXRT798S_cm33_core0_SERIES))
			// Compute domain: LP_FLEXCOMM0 (debug console) is clocked via FCCLK0
			CLOCK_AttachClk (kOSC_CLK_to_FCCLK0);
			CLOCK_SetClkDiv (kCLOCK_DivFcclk0Clk, 1U);
			CLOCK_AttachClk (kFCCLK0_to_FLEXCOMM0);
		#else
			// Sense domain: LP_FLEXCOMM19 (debug console)
			CLOCK_AttachClk (kSENSE_BASE_to_FLEXCOMM19);
			CLOCK_SetClkDiv (kCLOCK_DivLPFlexComm19Clk, 1U);
		#endif

		// The LPUART is only one of the functions of a LP_FLEXCOMM (LPUART/LPSPI/LPI2C). The generic fsl_lpuart-driver
		// does not know about this, so we have to do what LP_FLEXCOMM_Init() does before accessing the LPUART registers:
		// enable the clock, release the reset and select the LPUART function in PSELID.
		// Without this the LPUART registers are not accessible (STAT[TDRE] never gets set -> endless loop in the transmit routine)
		static constexpr clock_ip_name_t FlexcommClocks [] = LP_FLEXCOMM_CLOCKS;
		static constexpr reset_ip_name_t FlexcommResets [] = LP_FLEXCOMM_RSTS;
		static LP_FLEXCOMM_Type * const  FlexcommBases  [] = LP_FLEXCOMM_BASE_PTRS;

		CLOCK_EnableClock (FlexcommClocks[BOARD_DEBUG_UART_INSTANCE]);
		RESET_ClearPeripheralReset (FlexcommResets[BOARD_DEBUG_UART_INSTANCE]);
		FlexcommBases[BOARD_DEBUG_UART_INSTANCE]->PSELID = LP_FLEXCOMM_PSELID_PERSEL(1U);	// 1 = LPUART

		const uint32_t clockFrequency = CLOCK_GetLPFlexCommClkFreq (BOARD_DEBUG_UART_INSTANCE);
		return clockFrequency;
	}

	void InitCoreClock (void)
	{
		#if (defined(MIMXRT735S_cm33_core1_SERIES) || defined(MIMXRT758S_cm33_core1_SERIES) || defined(MIMXRT798S_cm33_core1_SERIES))
			// The sense domain has no access to the shared peripherals (e.g. RSTCTL3 in BOARD_InitPins) before the AHBSC
			// is configured. In a debug session CPU1 is started by the debugger and can't rely on CPU0 doing this first.
			BOARD_InitAHBSC ();

			// In a debug session CPU1 runs in parallel to CPU0. CPU0 sets flag F0 of MU1, when VDD1 is raised to 1.1V and
			// the PMIC isn't accessed any more. Until then the sense domain clocks must not be changed: the PMIC I2C
			// (LPI2C15) is clocked by SENSE_BASE.
			RESET_ClearPeripheralReset (kMU1_RST_SHIFT_RSTn);
			CLOCK_EnableClock (kCLOCK_Mu1);
			while ((MU1_MUB->FSR & MU_FSR_F0_MASK) == 0U)
			{
			}
		#endif

		// Initialize board hardware.
		BOARD_ConfigMPU       ();
		BOARD_BootClockRUN    ();

		#if (defined(MIMXRT735S_cm33_core0_SERIES) || defined(MIMXRT758S_cm33_core0_SERIES) || defined(MIMXRT798S_cm33_core0_SERIES))
			// Maximum clock: CPU0 325MHz needs VDD2 1.1V, CPU1 250MHz needs VDD1 1.1V. Both are supplied by the PMIC
			// (MIMXRT700-EVK: JP1 and JP3 closed). Compare BOARD_InitHardware() of the NXP SDK example
			// eiq_examples/tflm_cifar10_hifi1.

			// The PMC and the PMIC I2C (LPI2C15) are shared resources of the sense domain
			BOARD_InitAHBSC ();
			POWER_DisablePD (kPDRUNCFG_SHUT_SENSEP_MAINCLK);

			POWER_SetVddnSupplySrc (kVddSrc_PMIC);
			POWER_SetVdd1SupplySrc (kVddSrc_PMIC);
			POWER_SetVdd2SupplySrc (kVddSrc_PMIC);
			POWER_ApplyPD ();
			BOARD_InitPmicPins ();
			BOARD_InitPmic ();
			BOARD_SetPmicVdd2Voltage (1100000U);
			BOARD_SetPmicVdd1Voltage (1100000U);

			BOARD_BootClockHSRUN ();

			// Allow CPU1 to switch to its maximum clock
			RESET_ClearPeripheralReset (kMU1_RST_SHIFT_RSTn);
			CLOCK_EnableClock (kCLOCK_Mu1);
			MU1_MUA->FCR = MU_FCR_F0_MASK;
		#elif (defined(MIMXRT735S_cm33_core1_SERIES) || defined(MIMXRT758S_cm33_core1_SERIES) || defined(MIMXRT798S_cm33_core1_SERIES))
			BOARD_BootClockHSRUN ();
		#endif
	}
#endif
