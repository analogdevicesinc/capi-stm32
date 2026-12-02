/*
 * Copyright (c) 2025-2026 Analog Devices, Inc.
 * SPDX-License-Identifier: BSD-3-Clause
 */

#ifndef BOARD_PARAMETERS_H
#define BOARD_PARAMETERS_H

#include "stm32_capi_hal.h"
#include "stm32_capi_uart.h"
#include "stm32_capi_spi.h"
#include "capi_uart.h"
#include "capi_gpio.h"
#include "capi_spi.h"

/* Console UART */
#define CONSOLE_UART_INSTANCE  3
#define CONSOLE_UART_IRQN      USART3_IRQn
#define CONSOLE_UART_BAUDRATE  115200

/* User LED */
#define LED_GPIO_PORT          GPIOB
#define LED_GPIO_PIN           0

/* SPI1 on the Arduino header: SCK=PA5/D13, MISO=PA6/D12, MOSI=PA7/D11 */
#define BSP_SPI_INSTANCE       1

/* Arduino header GPIOs: D2=PF15, D4=PF14, D6=PE9, D10=PD14 */
#define ARD_D2_GPIO_PIN        15
#define ARD_D4_GPIO_PIN        14
#define ARD_D6_GPIO_PIN        9
#define ARD_D10_GPIO_PIN       14

/* Board peripheral configs (defined in parameters.c) */
extern struct stm32_uart_extra_config bsp_uart_extra;
extern struct capi_uart_line_config bsp_uart_line_cfg;
extern struct capi_uart_config bsp_uart_cfg;

#include "stm32_capi_gpio.h"

extern struct capi_gpio_port_config bsp_led_gpio_cfg;
extern struct capi_gpio_pin bsp_led;

extern struct stm32_spi_extra_config bsp_spi_extra;
extern struct capi_spi_config bsp_spi_cfg;

/*
 * GPIO ports of the Arduino header pins. Initialize a port and set it as the
 * port_handle of its pins before using them.
 */
extern struct capi_gpio_port_config bsp_gpiod_cfg;
extern struct capi_gpio_port_config bsp_gpioe_cfg;
extern struct capi_gpio_port_config bsp_gpiof_cfg;

extern struct capi_gpio_pin bsp_ard_d2;		/* Port F */
extern struct capi_gpio_pin bsp_ard_d4;		/* Port F */
extern struct capi_gpio_pin bsp_ard_d6;		/* Port E */
extern struct capi_gpio_pin bsp_ard_d10;	/* Port D */

#endif /* BOARD_PARAMETERS_H */
