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


[[gnu::weak]] void StartCore (void)
{
	// Nothing to do here
}


[[gnu::weak]]void InitCoreClock (void)
{
	// Initialize board hardware.
	BOARD_ConfigMPU    ();
	BOARD_BootClockRUN ();
}

[[gnu::weak]]bool HasSecondCore (void)
{
	return false;
}