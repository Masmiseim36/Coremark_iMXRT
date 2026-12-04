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


#ifndef UART_PRINT_H
#define UART_PRINT_H

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstddef>
#include <cstring>
#include "fsl_device_registers.h"
#if defined FSL_FEATURE_SOC_LMEM_COUNT || defined FSL_FEATURE_SOC_XCACHE_COUNT || defined __DCACHE_PRESENT
	#include "fsl_cache.h"
#endif


void InitUart (void);
extern "C" void MyPrintf (const char *message, ...);
extern "C" void MyPrint  (const char *message, size_t characters);

bool HasDummyPrint    (void);


// Buffer in a RAM which is visible to both cores. The secondary core (HasDummyPrint) writes its output into it
// instead of the UART, the main core sends it after its own output. Layout: start, done, text.
// The object is aligned to a cache line, so that cache operations on the buffer never touch other data.
struct alignas(32) UartBuffer
{
private:
	volatile uint32_t start;
	volatile bool done;
	std::array<char, 4096> buffer;

	// Make the writes of this core visible to the other core
	void CleanCache (void)
	{
		#if defined(MIMXRT735S_cm33_core0_SERIES) || defined(MIMXRT758S_cm33_core0_SERIES) || defined(MIMXRT798S_cm33_core0_SERIES)
			// The XCACHE0 caches the SRAM. The address based functions don't find the buffer: the address of
			// the SRAM alias which is used here is not in XCACHE_PHYMEM_BASES. Therefore the whole cache is handled.
			XCACHE_CleanCache (XCACHE0);
		#elif defined FSL_FEATURE_SOC_LMEM_COUNT
			L1CACHE_CleanSystemCache ();
		#elif defined FSL_FEATURE_SOC_XCACHE_COUNT || defined __DCACHE_PRESENT
			DCACHE_CleanByRange (reinterpret_cast<uint32_t>(this), sizeof(UartBuffer));
		#endif
	}

	// Read what the other core has written
	void InvalidateCache (void)
	{
		#if defined(MIMXRT735S_cm33_core0_SERIES) || defined(MIMXRT758S_cm33_core0_SERIES) || defined(MIMXRT798S_cm33_core0_SERIES)
			// See CleanCache(). Modified data of this core must not get lost, so clean and invalidate.
			XCACHE_CleanInvalidateCache (XCACHE0);
		#elif defined FSL_FEATURE_SOC_LMEM_COUNT || defined FSL_FEATURE_SOC_XCACHE_COUNT || defined __DCACHE_PRESENT
			DCACHE_InvalidateByRange (reinterpret_cast<uint32_t>(this), sizeof(UartBuffer));
		#endif
	}

public:
	char * GetStart (void)
	{
		return this->buffer.data() + this->start;
	}
	uint32_t GetFreeMem (void)
	{
		return this->buffer.size() - this->start;
	}

	void Initialize (void)
	{
		memset (this, 0, sizeof(UartBuffer));
		CleanCache ();
	}

	void Print (const char *message, uint32_t size)
	{
		const uint32_t bytes2Send = std::min (this->GetFreeMem(), size);
		memcpy (this->GetStart(), message, bytes2Send);
		this->start += bytes2Send;
	}

	// Main core: send the text of the other core and prepare the buffer for the next run
	void FlushBuffer (void)
	{
		InvalidateCache ();
		const uint32_t length = this->start;
		MyPrint (this->buffer.data(), std::min<uint32_t>(length, this->buffer.size()));
		this->start = 0;
		this->done  = false;
		CleanCache ();
	}

	// Main core: the other core has finished its output
	bool IsReady (void)
	{
		InvalidateCache ();
		return this->done;
	}

	// Secondary core: the output is complete. The text must be in the RAM before the flag.
	void SetDone (void)
	{
		CleanCache ();
		this->done = true;
		CleanCache ();
	}
};

// The buffer must be at the same address for both cores of a device
#if defined(MIMXRT735S_cm33_core0_SERIES) || defined(MIMXRT735S_cm33_core1_SERIES) || \
	defined(MIMXRT758S_cm33_core0_SERIES) || defined(MIMXRT758S_cm33_core1_SERIES) || \
	defined(MIMXRT798S_cm33_core0_SERIES) || defined(MIMXRT798S_cm33_core1_SERIES)
	// iMXRT700: the two cores have no common RAM segment. The end of the RAM of core1 (sense domain, memory map macros
	// SRAMALIAS2START/SRAMALIAS2SIZE of the project "iMXRT700-EVK core1") is used, which core0 also sees at this address.
	// The project of core1 must not use the RAM of the buffer: keep its SRAMALIAS2SIZE 0x2000 smaller than the RAM.
	inline constexpr uint32_t uartBufferEnd { 0x205D0000U };
#elif defined(MIMXRT633S_SERIES) || defined(MIMXRT685S_cm33_SERIES)
	// The address of a linker symbol is not a constant expression for the compiler (reinterpret_cast)
	extern uint8_t __SRAM_segment_end__ [];
	inline const uint32_t uartBufferEnd { reinterpret_cast<uint32_t>(__SRAM_segment_end__) };
#else
	extern uint8_t __OCRAM_segment_end__ [];
	inline const uint32_t uartBufferEnd { reinterpret_cast<uint32_t>(__OCRAM_segment_end__) };
#endif

inline UartBuffer * const uartBuffer
{
	reinterpret_cast<UartBuffer *>((uartBufferEnd - sizeof(UartBuffer)) & ~(alignof(UartBuffer) - 1U))
};

#endif