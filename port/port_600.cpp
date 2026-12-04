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

#if defined(MIMXRT633S_SERIES) || defined(MIMXRT685S_cm33_SERIES)
	uint32_t InitUartClock (void)
	{
		const clock_frg_clk_config_t clockConfig
		{
			0, _clock_frg_clk_config::kCLOCK_FrgPllDiv, 255, 0
		};

		CLOCK_SetFRGClock (&clockConfig);
		static constexpr clock_attach_id_t Clock[] = {kFRG_to_FLEXCOMM0, kFRG_to_FLEXCOMM1, kFRG_to_FLEXCOMM2, kFRG_to_FLEXCOMM3, kFRG_to_FLEXCOMM4, kFRG_to_FLEXCOMM5, kFRG_to_FLEXCOMM6, kFRG_to_FLEXCOMM7};
		CLOCK_AttachClk   (Clock[BOARD_DEBUG_UART_INSTANCE]);

		const uint32_t clockFrequency = CLOCK_GetFlexCommClkFreq (BOARD_DEBUG_UART_INSTANCE);
		return clockFrequency;
	}
#endif
