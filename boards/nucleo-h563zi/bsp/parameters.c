/*
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include "parameters.h"

extern UART_HandleTypeDef huart3;

struct stm32_uart_extra_config bsp_uart_extra = {
	.huart = &huart3,
};

struct capi_uart_line_config bsp_uart_line_cfg = {
	.baudrate = CONSOLE_UART_BAUDRATE,
	.size = CAPI_UART_DATA_BITS_8,
	.parity = CAPI_UART_PARITY_NONE,
	.stop_bits = CAPI_UART_STOP_1_BIT,
	.flow_control = CAPI_UART_FLOW_CONTROL_NONE,
};

/* Weak, so an application can define its own bsp_uart_cfg */
__attribute__((weak)) struct capi_uart_config bsp_uart_cfg = {
	.identifier = CONSOLE_UART_INSTANCE,
	.line_config = &bsp_uart_line_cfg,
	.extra = &bsp_uart_extra,
	.ops = &stm32_capi_uart_ops,
};

static struct stm32_gpio_extra_config bsp_led_gpio_extra = {
	.port = GPIOB,
};

/*
 * Weak, so an application can define its own bsp_led_gpio_cfg and bsp_led.
 * It must also define its own extra config, because it replaces the struct.
 */
__attribute__((weak)) struct capi_gpio_port_config bsp_led_gpio_cfg = {
	.ops = &stm32_capi_gpio_ops,
	.identifier = (uint64_t)(uintptr_t)GPIOB,
	.num_pins = 16,
	.extra = &bsp_led_gpio_extra,
};

__attribute__((weak)) struct capi_gpio_pin bsp_led = {
	.port_handle = NULL,
	.number = 0,
};

extern SPI_HandleTypeDef hspi1;

struct stm32_spi_extra_config bsp_spi_extra = {
	.hspi = &hspi1,
};

/* Weak, so an application can define its own bsp_spi_cfg */
__attribute__((weak)) struct capi_spi_config bsp_spi_cfg = {
	.ops = &stm32_capi_spi_ops,
	.identifier = BSP_SPI_INSTANCE,
	.extra = &bsp_spi_extra,
};

static struct stm32_gpio_extra_config bsp_gpiod_extra = {
	.port = GPIOD,
};

static struct stm32_gpio_extra_config bsp_gpioe_extra = {
	.port = GPIOE,
};

static struct stm32_gpio_extra_config bsp_gpiog_extra = {
	.port = GPIOG,
};

struct capi_gpio_port_config bsp_gpiod_cfg = {
	.ops = &stm32_capi_gpio_ops,
	.identifier = (uint64_t)(uintptr_t)GPIOD,
	.num_pins = 16,
	.extra = &bsp_gpiod_extra,
};

struct capi_gpio_port_config bsp_gpioe_cfg = {
	.ops = &stm32_capi_gpio_ops,
	.identifier = (uint64_t)(uintptr_t)GPIOE,
	.num_pins = 16,
	.extra = &bsp_gpioe_extra,
};

struct capi_gpio_port_config bsp_gpiog_cfg = {
	.ops = &stm32_capi_gpio_ops,
	.identifier = (uint64_t)(uintptr_t)GPIOG,
	.num_pins = 16,
	.extra = &bsp_gpiog_extra,
};

struct capi_gpio_pin bsp_ard_d2 = {
	.number = ARD_D2_GPIO_PIN,
};

struct capi_gpio_pin bsp_ard_d4 = {
	.number = ARD_D4_GPIO_PIN,
};

struct capi_gpio_pin bsp_ard_d6 = {
	.number = ARD_D6_GPIO_PIN,
};

struct capi_gpio_pin bsp_ard_d10 = {
	.number = ARD_D10_GPIO_PIN,
};
