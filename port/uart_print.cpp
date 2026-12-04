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
#include <cstdarg>
#include <cstdio>
//#include <stdlib.h>

#include "fsl_device_registers.h"
#include "uart_print.h"
#if defined LPUART_BASE_PTRS
	#include "fsl_lpuart.h"
#elif defined USART_BASE_PTRS
	#include "fsl_usart.h"
#else
	#error "unknown serial port driver"
#endif
#include "board.h"
#include "pin_mux.h"
#include "port.h"

namespace
{
	#if defined LPUART_BASE_PTRS
		LPUART_Type * const uart [] = LPUART_BASE_PTRS;
	#elif defined USART_BASE_PTRS
		USART_Type * const uart [] = USART_BASE_PTRS;
	#else
		#error "unknown serial port driver"
	#endif
}

void InitUart (void)
{
	const uint32_t clockFrequency = InitUartClock ();

	if (HasDummyPrint ())
		uartBuffer->Initialize ();
	else
	{
		#if defined LPUART_BASE_PTRS
			lpuart_config_t config;
			LPUART_GetDefaultConfig (&config);
			config.baudRate_Bps = 115200U;
			config.enableTx     = true;
			config.enableRx     = true;
			[[maybe_unused]] status_t status = LPUART_Init (uart[BOARD_DEBUG_UART_INSTANCE], &config, clockFrequency);
		#elif defined USART_BASE_PTRS
			usart_config_t config;
			USART_GetDefaultConfig (&config);
			config.baudRate_Bps     = 115200U;
			config.enableTx         = true;
			config.enableRx         = true;
			[[maybe_unused]] status_t status = USART_Init (uart[BOARD_DEBUG_UART_INSTANCE], &config, clockFrequency);
		#else
			#error "unknown serial port driver"
		#endif
		BOARD_InitPins ();
	}
}

extern "C" void MyPrintf (const char *message, ...)
{
	static char buffer [128];
	va_list argPtr;
	va_start(argPtr, message);
	size_t length = vsnprintf (buffer, sizeof(buffer), message, argPtr);
	va_end(argPtr);

	if (length > 0 && length <= sizeof(buffer))
	{
		if (HasDummyPrint ())
			uartBuffer->Print (buffer, length);
		else
		{
			#if defined LPUART_BASE_PTRS
				LPUART_WriteBlocking (uart[BOARD_DEBUG_UART_INSTANCE], reinterpret_cast<const uint8_t *>(buffer), length);
			#elif defined USART_BASE_PTRS
				USART_WriteBlocking (uart[BOARD_DEBUG_UART_INSTANCE], reinterpret_cast<const uint8_t *>(buffer), length);
			#endif
		}
	}
}

extern "C" void MyPrint  (const char *message, size_t characters)
{
	#if defined LPUART_BASE_PTRS
		LPUART_WriteBlocking (uart[BOARD_DEBUG_UART_INSTANCE], reinterpret_cast<const uint8_t *>(message), characters);
	#elif defined USART_BASE_PTRS
		USART_WriteBlocking (uart[BOARD_DEBUG_UART_INSTANCE], reinterpret_cast<const uint8_t *>(message), characters);
	#endif
}

[[gnu::weak]]bool HasDummyPrint (void)
{
	return false;
}
[[gnu::weak]]void DummyPrint (const char *message, uint32_t size)
{
}