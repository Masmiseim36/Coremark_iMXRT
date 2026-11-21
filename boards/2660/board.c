/*
 * Copyright 2025-2026 NXP
 * All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Reduced board support for the MIMXRT2660-EVK (NXP iMXRT2660, Cortex-M85).
 * Derived from the NXP MCUX SDK board.c, trimmed to what the Coremark port needs:
 *  - early initialization (TCM enable, I-cache, LLC) which is called by SystemInit()
 *  - MPU and cache configuration
 *  - power framework / boot clock (HP run, 1 GHz) and the TRDC configuration
 */

#include "fsl_common.h"
#include "board.h"
#include "pin_mux.h"
#include "fsl_power.h"
#include "fsl_iomuxc.h"

/*******************************************************************************
 * Early initialization: runs from SystemInit() out of the external flash (XiP),
 * before the C runtime (and with it the copy of the code into the TCM) starts.
 ******************************************************************************/
#if defined(__ARMCC_VERSION)
__attribute__((section("InRoot$$Sections"), __noinline__))
#elif defined(__GNUC__)
__attribute__((used, section(".text.startup")))
#elif defined(__ICCARM__)
__attribute__((section(".text.startup")))
#endif
static void BOARD_EarlyConfigMisc (void)
{
	/* Enable TCM (bank 0) via SYSCON POWERCON. GPR_COLD[0] bit 0 is the cold-reset-latched TCM enable strap read by the
	 * SoC power/reset logic; set it before any code needs TCM behind the CPU. */
	SYSCON__POWERCON_SOC_CTRL->GPR_COLD[0] |= 1U;

	// Enable I cache to speed up startup
	__DSB ();
	__ISB ();
	SCB->ICIALLU = 0U;
	__DSB ();
	__ISB ();
	SCB->CCR |= SCB_CCR_IC_Msk;
	__DSB ();
	__ISB ();
}

#if defined(__ARMCC_VERSION)
__attribute__((section("InRoot$$Sections"), __noinline__))
#elif defined(__GNUC__)
__attribute__((used, section(".text.startup")))
#elif defined(__ICCARM__)
__attribute__((section(".text.startup")))
#endif
static void BOARD_EarlyConfigLLC (void)
{
	LLC_Type *llc = CMPT__LLC;

	/* Skip if LLC is already up (LOOKUPEN or FILLEN already set). ROM / BootROM / prior boot stage may have initialized
	 * LLC; re-running the init sequence on a live LLC risks disturbing valid tags in-flight. */
	if ((llc->CCUCTCR & (LLC_CCUCTCR_LOOKUPEN_MASK | LLC_CCUCTCR_FILLEN_MASK)) != 0U)
	{
		return;
	}

	/* Step 1: "Initialize valid entries" on Tag Array (ARRAYID=0, MNTOP=0).
	 * Writing CCUCMWVR (all 8 ways) is REQUIRED even though 0xFF is the default, otherwise the tag invalidate misses
	 * ways and the LLC returns 0 on cached flash reads. */
	llc->CCUCMWVR = 0xFFU;
	llc->CCUCMCR  = LLC_CCUCMCR_ARRAYID (0U) | LLC_CCUCMCR_MNTOP (0U);
	while ((llc->CCUCMAR & LLC_CCUCMAR_MNTOPACTV_MASK) != 0U) { }

	/* Step 2: "Initialize all entries" on Data Array (ARRAYID=1, MNTOP=0) */
	llc->CCUCMCR = LLC_CCUCMCR_ARRAYID (1U) | LLC_CCUCMCR_MNTOP (0U);
	while ((llc->CCUCMAR & LLC_CCUCMAR_MNTOPACTV_MASK) != 0U) { }

	/* Step 3: Skip (no scratchpad). Step 4: Enable LLC lookups. */
	llc->CCUCTCR = LLC_CCUCTCR_LOOKUPEN (1U);
	/* Step 5: Enable LLC fills. */
	llc->CCUCTCR = LLC_CCUCTCR_LOOKUPEN (1U) | LLC_CCUCTCR_FILLEN (1U);
	/* Step 6: Enable LLC error detection (both bits per RM). */
	llc->CCUUEDR = LLC_CCUUEDR_PROTERRDETEN (1U) | LLC_CCUUEDR_MEMERRDETEN (1U);
	/* Step 7: Enable LLC partial write allocation. */
	llc->CCUCAOR = LLC_CCUCAOR_WRALLOCPARTIALEN (1U);
}

/* Invoked from SystemInit() before SystemInitHook(). Overrides the weak default in system_MIMXRT2663.c */
#if defined(__ARMCC_VERSION)
__attribute__((section("InRoot$$Sections"), __noinline__))
#elif defined(__GNUC__)
__attribute__((used, section(".text.startup")))
#elif defined(__ICCARM__)
__attribute__((section(".text.startup")))
#endif
void BOARD_EarlyInit (void)
{
	BOARD_EarlyConfigMisc ();
	BOARD_EarlyConfigLLC ();
}


/*******************************************************************************
 * TRDC
 ******************************************************************************/
void BOARD_RequestTRDC (void)
{
	S3MU_Type *const mu = MAIN__SENTMU0_SENTMUA;
	uint32_t response[RELEASE_RDC_SIZE];

	/* Send Release-RDC message. Wait for TSR[i]=1 (TR[i] empty) before each write. */
	while ((mu->TSR & S3MU_TSR_TEn (1U << 0)) == 0U) { }
	mu->TR[0] = RELEASE_RDC;
	while ((mu->TSR & S3MU_TSR_TEn (1U << 1)) == 0U) { }
	mu->TR[1] = ((uint32_t)ALL_RDC << SHIFT_8) | 0x1U;

	/* Wait for RSR[i]=1 (RR[i] full) and drain the ELE response. */
	while ((mu->RSR & S3MU_RSR_RFn (1U << 0)) == 0U) { }
	response[0] = mu->RR[0];
	while ((mu->RSR & S3MU_RSR_RFn (1U << 1)) == 0U) { }
	response[1] = mu->RR[1];

	/* Verify the ELE accepted the request. A rejection means the RDC cannot be released and downstream masters would
	 * fault on access -- trap so the failure is visible on the debugger. */
	if ((response[0] != RELEASE_RDC_RESPONSE_HDR) ||
	    ((response[1] != RESPONSE_SUCCESS) && (response[1] != RESPONSE_ALREADY_GRANTED)))
	{
		while (1) { __NOP (); }
	}
}

void BOARD_ConfigTRDC (void)
{
	BOARD_RequestTRDC ();

#if defined(BOARD_TRDC_ALL_MASTER_TO_PREVELEGE_DOMAIN) && (BOARD_TRDC_ALL_MASTER_TO_PREVELEGE_DOMAIN == 1)
	/* Exhaustive: assign every TRDC master (MAIN / CMPT / WAKE / AUDIO / COMM / MEDIA) to domain 0 so all initiator
	 * transfers see the same access-control view as the CPU. Upper bounds are the last enumerator in each block of
	 * trdc_master_t (fsl_trdc_soc.h); ranges are contiguous. */
	for (uint32_t i = 0U; i <= (uint32_t)kTRDC_MAIN_MasterTESTPORT; i++)
	{
		/* Skip reserved MAIN master slots. */
		if (i == (uint32_t)kTRDC_MAIN_MasterReserved0 ||
		    i == (uint32_t)kTRDC_MAIN_MasterReserved1 ||
		    i == (uint32_t)kTRDC_MAIN_MasterReserved2 ||
		    i == (uint32_t)kTRDC_MAIN_MasterReserved3 ||
		    i == (uint32_t)kTRDC_MAIN_MasterReserved4)
		{
			continue;
		}
		MAIN__TRDC->MDA_DFMT1[i].MDA_W_DFMT1[0] = TRDC_MDA_W_DFMT1_DID (0) | TRDC_MDA_W_DFMT1_VLD_MASK;
	}
	/* Skip kTRDC_CMPT_MasterCPU0_AXIM (0), kTRDC_CMPT_MasterCPU0_AHBP (1) (already in DID 0) and
	 * kTRDC_CMPT_MasterReserved0/1 (2, 3). */
	for (uint32_t i = (uint32_t)kTRDC_CMPT_MasterLLC_RD; i <= (uint32_t)kTRDC_CMPT_MasterNPU; i++)
	{
		CMPT__TRDC->MDA_DFMT1[i].MDA_W_DFMT1[0] = TRDC_MDA_W_DFMT1_DID (0) | TRDC_MDA_W_DFMT1_VLD_MASK;
	}
	for (uint32_t i = 0U; i <= (uint32_t)kTRDC_WAKE_MasterWEDMA3Ch0_4; i++)
	{
		WAKE__TRDC->MDA_DFMT1[i].MDA_W_DFMT1[0] = TRDC_MDA_W_DFMT1_DID (0) | TRDC_MDA_W_DFMT1_VLD_MASK;
	}
	for (uint32_t i = 0U; i <= (uint32_t)kTRDC_AUDIO_MasterAEDMA3Ch0_4; i++)
	{
		AUDIO__TRDC->MDA_DFMT1[i].MDA_W_DFMT1[0] = TRDC_MDA_W_DFMT1_DID (0) | TRDC_MDA_W_DFMT1_VLD_MASK;
	}
	for (uint32_t i = 0U; i <= (uint32_t)kTRDC_COMM_MasterXSPI_RESP; i++)
	{
		COMM__TRDC->MDA_DFMT1[i].MDA_W_DFMT1[0] = TRDC_MDA_W_DFMT1_DID (0) | TRDC_MDA_W_DFMT1_VLD_MASK;
	}
	for (uint32_t i = 0U; i <= (uint32_t)kTRDC_MEDIA_MasterJPEG; i++)
	{
		MEDIA__TRDC->MDA_DFMT1[i].MDA_W_DFMT1[0] = TRDC_MDA_W_DFMT1_DID (0) | TRDC_MDA_W_DFMT1_VLD_MASK;
	}
#else
	/* Assign MAIN non-processor masters to domain 0 so EDMA5 / MEDMA3 initiator transfers see the same access-control
	 * view as the CPU. */
	MAIN__TRDC->MDA_DFMT1[kTRDC_MAIN_MasterEDMA5Ch0_1].MDA_W_DFMT1[0]  = TRDC_MDA_W_DFMT1_DID (0) | TRDC_MDA_W_DFMT1_VLD_MASK;
	MAIN__TRDC->MDA_DFMT1[kTRDC_MAIN_MasterMEDMA3Ch0_1].MDA_W_DFMT1[0] = TRDC_MDA_W_DFMT1_DID (0) | TRDC_MDA_W_DFMT1_VLD_MASK;

	COMM__TRDC->MDA_DFMT1[kTRDC_COMM_MasterUSB0].MDA_W_DFMT1[0]  = TRDC_MDA_W_DFMT1_DID (0) | TRDC_MDA_W_DFMT1_VLD_MASK;
	COMM__TRDC->MDA_DFMT1[kTRDC_COMM_MasterUSB1].MDA_W_DFMT1[0]  = TRDC_MDA_W_DFMT1_DID (0) | TRDC_MDA_W_DFMT1_VLD_MASK;
	COMM__TRDC->MDA_DFMT1[kTRDC_COMM_MasterSDHC0].MDA_W_DFMT1[0] = TRDC_MDA_W_DFMT1_DID (0) | TRDC_MDA_W_DFMT1_VLD_MASK;
#endif
}


/*******************************************************************************
 * MPU and cache
 ******************************************************************************/
/* Disable cache and MPU and clear all MPU regions which is needed before whole MPU reconfiguration. */
void BOARD_ResetMPU (void)
{
	uint32_t region_count = (MPU->TYPE & MPU_TYPE_DREGION_Msk) >> MPU_TYPE_DREGION_Pos;

	/* Disable branch predictor before invalidating the memory map; stale predictions captured under the old MPU regions
	 * must not be used once regions change. The caller is responsible for re-enabling SCB_CCR_BP_Msk. */
	SCB->CCR &= ~SCB_CCR_BP_Msk;

#if defined(__ICACHE_PRESENT) && __ICACHE_PRESENT
	SCB_DisableICache ();
#endif
#if defined(__DCACHE_PRESENT) && __DCACHE_PRESENT
	SCB_DisableDCache ();
#endif

	ARM_MPU_Disable ();

	for (uint32_t i = 0; i < region_count; i++)
	{
		ARM_MPU_ClrRegion (i);
	}
}

/* MPU + cache configuration.
 * The Coremark port needs neither DMA nor a non-cacheable region, therefore the layout is reduced to:
 *   R0 peripherals (device, XN), R1 ITCM, R2 DTCM, R3/R4 XSPI0 flash (direct / LLC-cached window), R5 OCRAM (cacheable) */
void BOARD_ConfigMPU (void)
{
	/* Disable branch predictor and caches, then disable MPU while remapping. */
	SCB->CCR &= ~SCB_CCR_BP_Msk;
#if defined(__ICACHE_PRESENT) && __ICACHE_PRESENT
	SCB_DisableICache ();
#endif
#if defined(__DCACHE_PRESENT) && __DCACHE_PRESENT
	SCB_DisableDCache ();
#endif
	ARM_MPU_Disable ();

	/* -- Memory attribute indices -- */
	uint32_t attr_outer_wb = ARM_MPU_ATTR_MEMORY_ (0U, 1U, 1U, 1U);
#if defined(CACHE_MODE_WRITE_THROUGH)
	uint32_t attr_inner_cacheable = ARM_MPU_ATTR_MEMORY_ (0U, 0U, 1U, 0U);
#else
	uint32_t attr_inner_cacheable = ARM_MPU_ATTR_MEMORY_ (0U, 1U, 1U, 1U);
#endif

	ARM_MPU_SetMemAttr (0U, ARM_MPU_ATTR (ARM_MPU_ATTR_DEVICE, ARM_MPU_ATTR_DEVICE_nGnRnE));
	ARM_MPU_SetMemAttr (1U, ARM_MPU_ATTR (ARM_MPU_ATTR_NON_CACHEABLE, ARM_MPU_ATTR_NON_CACHEABLE));
	ARM_MPU_SetMemAttr (2U, ARM_MPU_ATTR (attr_outer_wb, attr_inner_cacheable));
	ARM_MPU_SetMemAttr (3U, ARM_MPU_ATTR (attr_outer_wb, ARM_MPU_ATTR_NON_CACHEABLE));

	/* -- Regions -- */
	/* ARM_MPU_RBAR(BASE, SH, RO, NP, XN)  --  RO=1 read-only, NP=1 allow-unpriv, XN=1 no-exec */
	/* ARM_MPU_RLAR(LIMIT, ATTR_IDX) */

	/* R0: Peripheral (AIPS) -- Device, XN. */
	ARM_MPU_SetRegion (0U, ARM_MPU_RBAR (0x40000000UL, ARM_MPU_SH_NON, 0U, 1U, 1U), ARM_MPU_RLAR (0x5FFFFFFFUL, 0U));

	/* R1: ITCM -- 256K, non-cacheable RW+exec. */
	ARM_MPU_SetRegion (1U, ARM_MPU_RBAR (0x00000000UL, ARM_MPU_SH_NON, 0U, 1U, 0U), ARM_MPU_RLAR (0x0003FFFFUL, 1U));

	/* R2: DTCM -- 256K, non-cacheable RW, XN. */
	ARM_MPU_SetRegion (2U, ARM_MPU_RBAR (0x20000000UL, ARM_MPU_SH_NON, 0U, 1U, 1U), ARM_MPU_RLAR (0x2003FFFFUL, 1U));

	/* R3: XSPI0 flash direct (LLC-bypass) window -- 64M, cacheable RO+exec. Active execution path (flash base 0x6000_0000) */
	ARM_MPU_SetRegion (3U, ARM_MPU_RBAR (0x60000000UL, ARM_MPU_SH_NON, 1U, 1U, 0U), ARM_MPU_RLAR (0x63FFFFFFUL, 2U));

	/* R4: XSPI0 flash LLC-cached window -- 64M, cacheable RO+exec. */
	ARM_MPU_SetRegion (4U, ARM_MPU_RBAR (0x68000000UL, ARM_MPU_SH_NON, 1U, 1U, 0U), ARM_MPU_RLAR (0x6BFFFFFFUL, 2U));

	/* R5: SRAM cacheable -- SRAM0+SRAM1+SRAM2 (768K), RW+exec. */
	ARM_MPU_SetRegion (5U, ARM_MPU_RBAR (0x22000000UL, ARM_MPU_SH_NON, 0U, 1U, 0U), ARM_MPU_RLAR (0x220BFFFFUL, 2U));

	/* Enable MPU with PRIVDEFENA + HFNMIENA:
	 *   PRIVDEFENA -- privileged access to unmapped ranges falls back to the default memory map. Required for the
	 *                 Cortex-M85 SCS at 0xE000_0000+ and other system-space accesses.
	 *   HFNMIENA   -- MPU stays active during HardFault / NMI / FAULTMASK handlers. */
	ARM_MPU_Enable (MPU_CTRL_PRIVDEFENA_Msk | MPU_CTRL_HFNMIENA_Msk);

	/* Re-enable branch predictor and both caches now that the MPU map is installed. */
	SCB->CCR |= SCB_CCR_BP_Msk;
	SCB_EnableICache ();
	SCB_EnableDCache ();
}


/*******************************************************************************
 * Common board settings
 ******************************************************************************/
/* Install the MPU map, bring up the power framework and the boot clocks (HP run: CM85 = 1000 MHz).
 * The debug UART pins and the UART itself are configured by the Coremark port (portable_init).
 * The TRDC is not touched by default: the Coremark port neither uses DMA nor any other bus master. Define
 * BOARD_CONFIG_TRDC=1 to release the TRDC from the ELE and to assign all masters to the domain 0 like the NXP SDK does. */
void BOARD_CommonSetting (void)
{
	power_init_config_t powerConfig;

	BOARD_ConfigMPU ();

	POWER_GetDefaultInitConfig (&powerConfig);
	POWER_Init (&powerConfig);

	BOARD_InitBootClocks ();

#if defined(BOARD_CONFIG_TRDC) && (BOARD_CONFIG_TRDC == 1)
	BOARD_ConfigTRDC ();
#endif
}
