# NUCLEO-F767ZI

STMicroelectronics NUCLEO-F767ZI board (STM32F767ZI) for capi-stm32.

## Build settings

| Item | Value |
|---|---|
| CMake preset / `BOARD` | `nucleo-f767zi` |
| `TARGET` | `stm32f767` |
| MCU | STM32F767ZI |
| Project generator | STM32CubeMX, from `nucleo-f767zi.ioc` (saved with STM32CubeMX 6.18.1) during `cmake --preset` |
| Firmware package | `STM32Cube FW_F7 V1.17.4` (the `.ioc` names it), installed for STM32CubeMX in `~/STM32Cube/Repository` |
| Toolchain | `USE_VENDOR_TOOLCHAIN=OFF` builds with an `arm-none-eabi-gcc` whose newlib has `PRIu64` (the Arm GNU Toolchain; the Debian/Ubuntu package lacks it). `ON` needs STM32CubeIDE |
| OpenOCD | Any OpenOCD 0.12 with the ST-LINK driver and `target/stm32f7x.cfg`. Pass it as `-DOPENOCD_PATH=<openocd>` |

```bash
cmake --preset nucleo-f767zi -DOPENOCD_PATH=<openocd>
cmake --build build-stm32/nucleo-f767zi --target flash      # ends with "Verified OK"
```

## USB and console

| Item | Value |
|---|---|
| USB | The **ST-LINK USB** connector: flashing and the console |
| Console | USART3 on the ST-LINK virtual COM port, 115200 8n1. A console app can be read with `cat` after `stty 115200 raw -echo` |
| Linux port | `/dev/serial/by-id/usb-STMicroelectronics_STM32_STLink_*-if02`, often not `/dev/ttyACM0`. Resolve it with `readlink -f` before using it in an IIO URI (globs are not expanded there) |
| Windows port | `COMx`, shown in Device Manager as "STMicroelectronics STLink Virtual COM Port" |
| Reset | The black RESET button |

## Arduino header

| Signal | Pins |
|---|---|
| SPI | SPI1 (`bsp_spi_cfg`): SCK D13 (PA5), MISO D12 (PA6), MOSI D11 (PA7) |
| D10 as a GPIO | D10 = PD14, `ARD_D10_GPIO_PIN` and `bsp_ard_d10` in the BSP. Same Arduino pins as the NUCLEO-F756ZG |

On these boards an SPI chip select on D10 is driven as a GPIO (`.cs_gpio = &bsp_ard_d10`,
`.cs_gpio_num = 1`), not with `.native_cs`.

## EVAL-CN0414-ARDZ (AD4111)

How to use the CN0414 in an app, and its expected readings: `no-OS-click/drivers/adc/ad717x/README.md`, section "AD4111 on the EVAL-CN0414-ARDZ".

## Known failures

| Symptom | Cause and fix |
|---|---|
| Console prints nothing, or `iio_info` gets no answer, on `/dev/ttyACM0` | The board's port is the `usb-STMicroelectronics_STM32_STLink_*-if02` one, often not `ttyACM0`. Resolve it with `readlink -f` |
