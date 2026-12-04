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

#include "port.h"
#include "fsl_device_registers.h"
#include "board.h"

#if defined MIMXRT1166_cm7_SERIES || defined MIMXRT1165_cm7_SERIES || defined MIMXRT1173_cm7_SERIES || defined MIMXRT1175_cm7_SERIES || defined MIMXRT1176_cm7_SERIES
	void StartCore (void)
	{
		// start the M4 core
		extern uint32_t __FlexSPI_segment_end__;
		const uint32_t bootAddress = (uint32_t)&__FlexSPI_segment_end__;
		IOMUXC_LPSR_GPR->GPR0 = IOMUXC_LPSR_GPR_GPR0_CM4_INIT_VTOR_LOW ((uint32_t)bootAddress >> 3);
		IOMUXC_LPSR_GPR->GPR1 = IOMUXC_LPSR_GPR_GPR1_CM4_INIT_VTOR_HIGH((uint32_t)bootAddress >> 16);
		SRC->SCR |= SRC_SCR_BT_RELEASE_M4_MASK;
	}
	bool HasSecondCore (void)
	{
		return true;
	}
#endif // #if defined MIMXRT1166_cm7_SERIES || defined MIMXRT1165_cm7_SERIES || defined MIMXRT1173_cm7_SERIES || defined MIMXRT1175_cm7_SERIES || defined MIMXRT1176_cm7_SERIES


#if (defined(MIMXRT1151_SERIES)     || defined(MIMXRT1152_SERIES)     || \
	 defined(MIMXRT1165_cm7_SERIES) || defined(MIMXRT1166_cm7_SERIES) || defined(MIMXRT1165_cm4_SERIES) || defined(MIMXRT1166_cm4_SERIES) || \
	 defined(MIMXRT1171_SERIES)     || defined(MIMXRT1172_SERIES)     || \
	 defined(MIMXRT1173_cm7_SERIES) || defined(MIMXRT1175_cm7_SERIES) || defined(MIMXRT1176_cm7_SERIES) || \
	 defined(MIMXRT1173_cm4_SERIES) || defined(MIMXRT1175_cm4_SERIES) || defined(MIMXRT1176_cm4_SERIES))
	uint32_t InitUartClock (void)
	{
		// Configure Lpuartx using SysPll2
		static const clock_root_t RootClocks [] = {static_cast<clock_root_t>(0x7F), kCLOCK_Root_Lpuart1, kCLOCK_Root_Lpuart2, kCLOCK_Root_Lpuart3, kCLOCK_Root_Lpuart4, kCLOCK_Root_Lpuart5, kCLOCK_Root_Lpuart6, kCLOCK_Root_Lpuart7, kCLOCK_Root_Lpuart8, kCLOCK_Root_Lpuart9, kCLOCK_Root_Lpuart10, kCLOCK_Root_Lpuart11, kCLOCK_Root_Lpuart12};
		static const _clock_lpcg clocks [] = LPUART_CLOCKS;

		clock_root_config_t rootCfg {};
		rootCfg.mux = 6;
		rootCfg.div = 21;
		CLOCK_SetRootClock (RootClocks[BOARD_DEBUG_UART_INSTANCE], &rootCfg);
		CLOCK_ControlGate  (clocks[BOARD_DEBUG_UART_INSTANCE], kCLOCK_On);

		const uint32_t clockFrequency = CLOCK_GetRootClockFreq (RootClocks[BOARD_DEBUG_UART_INSTANCE]);
		return clockFrequency;
	}
#endif
