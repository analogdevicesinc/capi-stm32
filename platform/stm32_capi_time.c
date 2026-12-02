/*
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

/**
 * @file   stm32_capi_time.c
 * @brief  CAPI time backend for STM32: delays and uptime.
 *
 * The build skips this file when CONFIG_FREERTOS is set.
 */

#include <stdbool.h>
#include <stdint.h>
#include "stm32_capi_hal.h"
#include "capi_time.h"

/**
 * @brief Wait at least the given number of microseconds.
 *
 * Cores with a DWT cycle counter (Cortex-M3/M4/M7) use it for a precise delay.
 * Other cores use HAL_Delay, which has a 1 ms resolution.
 *
 * @param us - Minimum number of microseconds to wait.
 */
#if defined(DWT)
#pragma GCC push_options
#pragma GCC optimize ("O3")
void capi_wait_us_impl(uint32_t us)
{
	static bool dwt_initialised = false;
	volatile uint32_t cycles = (SystemCoreClock / 1000000U) * us;
	volatile uint32_t start;

	if (!dwt_initialised) {
		CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
#ifdef STM32F7
		/* Unlock the DWT registers */
		DWT->LAR = 0xC5ACCE55;
#endif
		DWT->CTRL |= 1;
		dwt_initialised = true;
	}

	start = DWT->CYCCNT;
	while (DWT->CYCCNT - start < cycles)
		;
}
#pragma GCC pop_options
#else
void capi_wait_us_impl(uint32_t us)
{
	if (us)
		HAL_Delay((us - 1) / 1000 + 1);
}
#endif

/**
 * @brief Wait at least the given number of milliseconds.
 *
 * HAL_Delay uses SysTick. Its accuracy is +/- 1 ms.
 *
 * @param ms - Minimum number of milliseconds to wait.
 */
void capi_wait_ms_impl(uint32_t ms)
{
	HAL_Delay(ms);
}

/**
 * @brief Get the time since boot in microseconds.
 *
 * The milliseconds come from HAL_GetTick, the sub-millisecond part from the
 * SysTick counter that drives it, so the result never goes back. When
 * SysTick does not run (another HAL time base), this part is zero.
 *
 * @param us - Pointer to the uptime in microseconds.
 * @return 0 in case of success.
 */
int capi_uptime_impl(uint64_t *us)
{
	uint32_t load = SysTick->LOAD;
	uint32_t ms, val, frac_us = 0;

	if (!(SysTick->CTRL & SysTick_CTRL_ENABLE_Msk) || !load) {
		*us = (uint64_t)HAL_GetTick() * 1000U;
		return 0;
	}

	/* A tick between the two reads: read again. */
	do {
		ms = HAL_GetTick();
		val = SysTick->VAL;
	} while (ms != HAL_GetTick());

	/*
	 * The counter wrapped, but the tick is not counted yet (interrupts
	 * masked, or a higher priority): the counter is back near LOAD.
	 */
	if ((SCB->ICSR & SCB_ICSR_PENDSTSET_Msk) && val > load / 2)
		ms++;

	/* SysTick counts down, from LOAD to 0, once a millisecond. */
	frac_us = (uint32_t)(((uint64_t)(load - val) * 1000U) / (load + 1U));

	*us = (uint64_t)ms * 1000U + frac_us;

	return 0;
}
