/*
 * Copyright 2025-2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Boot configuration of the iMXRT2660 for booting from the XSPI0 NOR flash.
 *
 * Layout of the flash (compare the NXP SDK linker script MIMXRT2663xxxxx_xspi_nor.ld):
 *   0x0000 ... 0x03FF   .boot_offset         (startup_MIMXRT2663.s, empty)
 *   0x0400 ... 0x06FF   FCB                  XSPI NOR configuration block (0x300 bytes)
 *   0x0A00 ... 0x0A07   XMCD                 external memory configuration data (only the first 8 bytes are used)
 *   0x1000 ...          container            (flexspi_container_config.c)
 *   0xC000 ...          application image    (vector table, see VECTOR_OFFSET)
 *
 * The placement file (placement_flexspi.xml) places the sections .boot_hdr.conf, .boot_hdr.ivt (unused) and
 * .boot_hdr.container in this order. To get the XMCD to its fixed offset 0xA00 before the container at 0x1000,
 * the FCB, the gap and the XMCD are combined to the one object xspi_boot_conf which fills the section .boot_hdr.conf
 * from 0x400 up to the container at 0x1000.
 */

#include <stdint.h>

#if defined XIP_BOOT_XSPI0 && defined XIP_EXTERNAL_FLASH && defined XIP_BOOT_HEADER_ENABLE && (XIP_BOOT_HEADER_ENABLE == 1)

#define XSPI_BOOT_FCB_OFFSET       0x0400U
#define XSPI_BOOT_FCB_SIZE         0x0300U
#define XSPI_BOOT_XMCD_OFFSET      0x0A00U
#define XSPI_BOOT_XMCD_WORDS       2U
#define XSPI_BOOT_CONTAINER_OFFSET 0x1000U

typedef struct __attribute__((packed))
{
	// XSPI NOR configuration block. All zero: the ROM probes the flash with the default (auto probe) settings
	// like it is done in the NXP SDK for the MIMXRT2660-EVK (xspi_nor_qspi_probe_config).
	uint32_t fcb [XSPI_BOOT_FCB_SIZE / sizeof (uint32_t)];
	uint32_t reserved1 [(XSPI_BOOT_XMCD_OFFSET - (XSPI_BOOT_FCB_OFFSET + XSPI_BOOT_FCB_SIZE)) / sizeof (uint32_t)];
	// External memory configuration data. Invalid (0xFFFFFFFF): no external memory (PSRAM) is configured by the ROM.
	uint32_t xmcd [XSPI_BOOT_XMCD_WORDS];
	uint32_t reserved2 [(XSPI_BOOT_CONTAINER_OFFSET - (XSPI_BOOT_XMCD_OFFSET + XSPI_BOOT_XMCD_WORDS * sizeof (uint32_t))) / sizeof (uint32_t)];
} xspi_boot_conf_t;

__attribute__((section(".boot_hdr.conf"), used))
const xspi_boot_conf_t xspi_boot_conf =
{
	.fcb       = {0},
	.reserved1 = {0},
	.xmcd      = {0xFFFFFFFFUL, 0xFFFFFFFFUL},
	.reserved2 = {0}
};

_Static_assert (sizeof (xspi_boot_conf_t) == (XSPI_BOOT_CONTAINER_OFFSET - XSPI_BOOT_FCB_OFFSET), "The boot configuration has to end at the container offset");

#endif // XIP_BOOT_XSPI0
