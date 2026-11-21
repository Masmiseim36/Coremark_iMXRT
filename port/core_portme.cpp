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

#include <cstdint>
#include "fsl_device_registers.h"
#include "fsl_clock.h"
#include "board.h"
#include "port.h"
#include "uart_print.h"

extern "C"
{
	#include "core_portme.h"
	#include "coremark.h"
	#include <STDARG.H>
	#include <stdio.h>
	using namespace std;

	ee_u32 default_num_contexts=1;
	#if VALIDATION_RUN
		volatile ee_s32 seed1_volatile=0x3415;
		volatile ee_s32 seed2_volatile=0x3415;
		volatile ee_s32 seed3_volatile=0x66;
	#endif
	#if PERFORMANCE_RUN
		volatile ee_s32 seed1_volatile=0x0;
		volatile ee_s32 seed2_volatile=0x0;
		volatile ee_s32 seed3_volatile=0x66;
	#endif
	#if PROFILE_RUN
		volatile ee_s32 seed1_volatile=0x8;
		volatile ee_s32 seed2_volatile=0x8;
		volatile ee_s32 seed3_volatile=0x8;
	#endif
	#if __CORTEX_M == 7 || __CORTEX_M == 85
		volatile ee_s32 seed4_volatile = 50000;
	#else
		volatile ee_s32 seed4_volatile = 15000;
	#endif
	volatile ee_s32 seed5_volatile=0;

	// Devices with two cores of the same type (iMXRT700) append the core to the name. StartTest.sh takes the last word of
	// the line "Coremark done - ..." as the name of the core.
	#if defined(MIMXRT735S_cm33_core0_SERIES) || defined(MIMXRT758S_cm33_core0_SERIES) || defined(MIMXRT798S_cm33_core0_SERIES)
		static const char CoreSuffix [] = " core0";
	#elif defined(MIMXRT735S_cm33_core1_SERIES) || defined(MIMXRT758S_cm33_core1_SERIES) || defined(MIMXRT798S_cm33_core1_SERIES)
		static const char CoreSuffix [] = " core1";
	#else
		static const char CoreSuffix [] = "";
	#endif


	// Time Control
	volatile uint32_t tickCounter = 0;
	uint32_t TickLength = 0;
	uint32_t StartTick = 0;
	uint32_t StopTick = 0;


	void SysTick_Handler (void)
	{
		tickCounter++;
	}

	bool InitializeSystemTick (uint32_t SysTickInMS)
	{
		if (SysTickInMS == 0)
			return false;

		TickLength = SysTickInMS;


		SysTick->CTRL	= 0;
		SysTick->LOAD	= (SystemCoreClock / (1000/SysTickInMS)) -1;
		SysTick->VAL	= 0;
		SysTick->CTRL	= SysTick_CTRL_TICKINT_Msk | SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

		__enable_irq ();
		return true;
	}


	void portable_init (core_portable *p, int *argc, char *argv[])
	{
		InitCoreClock ();
		SystemCoreClockUpdate ();
		InitUart ();
		InitializeSystemTick (1);

		MyPrintf ("Hello Coremark on CM%d%s\r\n", __CORTEX_M, (CoreSuffix[0] != '\0') ? CoreSuffix : " core");
		MyPrintf ("Compiled at " __DATE__ " - " __TIME__ "\r\n");

		// Clock of the core this code is running on, calculated from the clock registers
		const uint32_t coreClock = CLOCK_GetFreq (kCLOCK_CoreSysClk);
		MyPrintf ("Core clock       : %lu.%06lu MHz\r\n", static_cast<unsigned long>(coreClock / 1000000U), static_cast<unsigned long>(coreClock % 1000000U));
		if (coreClock != SystemCoreClock)
		{
			// The SysTick and therefore the time measurement are based on SystemCoreClock
			MyPrintf ("WARNING: SystemCoreClock is %lu Hz\r\n", static_cast<unsigned long>(SystemCoreClock));
		}

		#if defined GCC_OPTIONS
			MyPrintf ("\r\n");
			MyPrintf (GCC_OPTIONS);
			MyPrintf ("\r\n");
		#endif

		StartCore (); // Start second core - if available
	}

	/* Function : portable_fini
	Target specific final code */
	void portable_fini (core_portable *p)
	{
		p->portable_id=0;
		MyPrintf ("Coremark done - CM%d%s\r\n", __CORTEX_M, CoreSuffix);
		if (HasSecondCore ())
		{
			while (!uartBuffer->IsReady())
			{
				const uint32_t now = tickCounter;
				while (tickCounter - now < 2000)
					;
				MyPrint (".", 1);
			}
			MyPrint ("\r\n", 2);
			uartBuffer->FlushBuffer();
		}
		else if (HasDummyPrint ())
			uartBuffer->SetDone();
	}

	/* Function : start_time
	This function will be called right before starting the timed portion of the benchmark.

	Implementation may be capturing a system timer (as implemented in the example code)
	or zeroing some system parameters - e.g. setting the cpu clocks cycles to 0.	*/
	void start_time (void)
	{
		StartTick = tickCounter;
	}


	/* Function : stop_time
	This function will be called right after ending the timed portion of the benchmark.

	Implementation may be capturing a system timer (as implemented in the example code)
	or other system parameters - e.g. reading the current value of cpu cycles counter.	*/
	void stop_time (void)
	{
		StopTick = tickCounter;
	}


	/* Function : get_time
	Return an abstract "ticks" number that signifies time on the system.
	
	Actual value returned may be cpu cycles, milliseconds or any other value,
	as long as it can be converted to seconds by <time_in_secs>.
	This methodology is taken to accomodate any hardware or simulated platform.
	The sample implementation returns millisecs by default,
	and the resolution is controlled by <TIMER_RES_DIVIDER> */
	CORE_TICKS get_time (void)
	{
		return (StopTick - StartTick);
	}
	/* Function : time_in_secs
	Convert the value returned by get_time to seconds.

	The <secs_ret> type is used to accomodate systems with no support for floating point.
	Default implementation implemented by the EE_TICKS_PER_SEC macro above.*/
	secs_ret time_in_secs (CORE_TICKS ticks)
	{
		double Time = ticks;
		Time /= 1000.0;
		return Time;
	}
};
