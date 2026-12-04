# NUCLEO-H563ZI

STMicroelectronics NUCLEO-H563ZI board (STM32H563ZI) for capi-stm32.

## Build settings

| Item | Value |
|---|---|
| CMake preset / `BOARD` | `nucleo-h563zi` |
| `TARGET` | `stm32h563` |
| MCU | STM32H563ZI |
| Project generator | STM32CubeMX, from `nucleo-h563zi.ioc` (saved with STM32CubeMX 6.12.1) during `cmake --preset` |
| Firmware package | `STM32Cube FW_H5 V1.7.0` (the `.ioc` names it), installed for STM32CubeMX in `~/STM32Cube/Repository` |
| Toolchain | `USE_VENDOR_TOOLCHAIN=OFF` builds with an `arm-none-eabi-gcc` whose newlib has `PRIu64` (the Arm GNU Toolchain; the Debian/Ubuntu package lacks it). `ON` needs STM32CubeIDE |
| OpenOCD | **ST's fork** (github.com/STMicroelectronics/OpenOCD), with `target/stm32h5x.cfg`. Upstream OpenOCD and ADI's fork cannot flash an STM32H5. Pass it as `-DOPENOCD_PATH=<openocd>` |

```bash
cmake --preset nucleo-h563zi -DOPENOCD_PATH=<openocd>
cmake --build build-stm32/nucleo-h563zi --target flash      # ends with "Verified OK"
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
| SPI | SPI1 (`bsp_spi_cfg`): SCK D13 (PA5), MISO D12 (PG9), MOSI D11 (PB5) |
| D10 as a GPIO | D10 = PD14, `ARD_D10_GPIO_PIN` and `bsp_ard_d10` in the BSP |

On these boards an SPI chip select on D10 is driven as a GPIO (`.cs_gpio = &bsp_ard_d10`,
`.cs_gpio_num = 1`), not with `.native_cs`.

## EVAL-CN0414-ARDZ (AD4111)

How to use the CN0414 in an app, and its expected readings: `no-OS-click/drivers/adc/ad717x/README.md`, section "AD4111 on the EVAL-CN0414-ARDZ".

## Known failures

| Symptom | Cause and fix |
|---|---|
| Console prints nothing, or `iio_info` gets no answer, on `/dev/ttyACM0` | The board's port is the `usb-STMicroelectronics_STM32_STLink_*-if02` one, often not `ttyACM0`. Resolve it with `readlink -f` |
| Will not flash | The OpenOCD is not ST's fork. Pass ST's fork as `-DOPENOCD_PATH=<openocd>` |
