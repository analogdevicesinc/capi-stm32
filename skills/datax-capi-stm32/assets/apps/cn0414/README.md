# cn0414: EVAL-CN0414-ARDZ (AD4111) on an STM32 NUCLEO, over SPI

Reads the AD4111's eight voltage inputs. Generate it from `../README.md` (boards, build files,
the facts that made it work, what does not work) plus the values and code below. Read `../README.md`
first: its section "src/main.c: what works" lists the numbered facts this page refers to.

| Item | Value |
|---|---|
| Bus | **SPI** on the Nucleo's Arduino header: SPI1, SCK D13, MISO D12, MOSI D11, **CS = D10 (PD14) as a GPIO**. Mode 3, 1 MHz |
| Chip and driver | AD4111 (ID register reads `0x30Dx`), no-OS-click `drivers/adc/ad717x` and its `iio/` folder |
| Setup | internal 2.5 V reference, bipolar, input buffer on, ODR `sps_1007`, continuous mode |
| Default app | folder `ad4111_console`: prints VIN0..VIN7 once a second on the ST-LINK console, banner `*** ad4111_console: EVAL-CN0414-ARDZ ***` |
| IIO app (only when the user asks for IIO, libiio, `iio_info` or Scopy) | folder `ad4111_iio`: serves the AD4111 as the IIO device `ad4111` on the ST-LINK UART. **Never `printf`**: the UART carries the IIO protocol |

## Critical code in `src/main.c` (IIO app)

Include `ad411x_regs.h` in this one `.c` file only. No `capi_stdio_init()`.

```c
static struct iio_ad717x iio;            /* iio and dev must outlive main's locals */
static struct capi_spi_device spi_dev = { .max_speed_hz = 1000000, .mode = CAPI_SPI_MODE_3 };
ad717x_init_param param = {
	.spi_dev = &spi_dev,
	.active_device = ID_AD4111,
	.regs = ad4111_regs,
	.num_regs = NO_OS_ARRAY_SIZE(ad4111_regs),
	.ref_en = true,
	.num_setups = 1,
	.setups[0] = { .bi_unipolar = true, .ref_buff = false, .input_buff = true,
	               .ref_source = INTERNAL_REF },
	.filter_configuration[0].odr = sps_1007,
	.mode = CONTINUOUS,
	.num_channels = 8,            /* 10 adds the two check channels below */
};
```

Channels: VIN0..VIN7 against VINCOM, **not enabled** (the IIO read enables one channel per
conversion; with all enabled the reads come back wrong). The two optional check channels have a
known value:

```c
for (ch = 0; ch < 8; ch++)
	param.chan_map[ch] = (struct ad717x_channel_map) {
		.channel_enable = false,
		.analog_inputs.analog_input_pairs =
			(enum ad717x_analog_input_pairs)(VIN0_VINCOM + 0x20 * ch),
	};
/* num_channels = 10:  chan_map[8].analog_inputs.analog_input_pairs = REFERENCE;
 *                     chan_map[9].analog_inputs.analog_input_pairs = TEMPERATURE_SENSOR; */
```

Bring-up, after `capi_platform_init()`, `capi_uart_init()`, the SPI controller and the D10 chip
select (`../README.md`, facts 1 to 4). Reading the ID first shows a missing or unpowered board:

```c
spi_dev.controller = spi;                   /* cs_gpio = &bsp_ard_d10, cs_gpio_num = 1 */

ad717x_dev probe = {0};                     /* any register table has the ID */
probe.spi_dev = &spi_dev;
probe.regs = ad4111_regs;
probe.num_regs = NO_OS_ARRAY_SIZE(ad4111_regs);
AD717X_Reset(&probe);
capi_wait_us(500);
AD717X_ReadRegister(&probe, AD717X_ID_REG);
/* id = AD717X_GetReg(&probe, AD717X_ID_REG)->value & AD717X_ID_REG_MASK;
 * 0x0000 = no answer (MISO low); an AD411x reads AD411X_ID_REG_VALUE (0x30Dx). */

if (AD717X_Init(&dev, param) == 0)
	iio_ad717x_register(&iio, dev, 2500);   /* 2500 = the 2.5 V reference, in mV */
return iiod_uart_run(uart, NULL);           /* last line, does not return; call it even if
                                               the AD4111 did not answer: the client then
                                               sees 0 devices */
```

## Critical code: console app (the default)

Same includes and bring-up, but call `capi_stdio_init(uart);` right after `capi_uart_init()` and
use `\r\n` in every `printf`. Print the ID once, then loop. `ad717x_single_read()` does one
conversion and returns the 24-bit code (offset binary); the IIO driver shifts it right by 8 when the
chip appends a status byte, so if codes look 256 times too large do the same:

```c
printf("AD4111 ID 0x%04X\r\n", id);
while (1) {
	for (ch = 0; ch < 8; ch++) {
		int32_t raw;

		if (ad717x_single_read(dev, ch, &raw)) {
			printf("VIN%u: read failed\r\n", ch);
			continue;
		}
		long mv = (long)(((int64_t)(uint32_t)raw - 8388608) * 25000 / 8388608);   /* x10: the CN0414 input divider */
		printf("VIN%u: %ld mV (raw %lu)\r\n", ch, mv, (unsigned long)raw);
	}
	capi_wait_ms(1000);
}
```

mV = (raw - 8388608) x 25000 / 2^23: the 2.5 V reference times 10, the same factor as the IIO
device's `scale` (0.00298 mV per code). Without the 10 the console reads ten times lower than
`iio_info`. Print integers, not floats. A console app reads on the
ST-LINK port in a `serial-log` window; the IIO app must **not** be read that way (see `SKILL.md`).

## Healthy output

IIO app, read with `iio_info -u serial:<port>,115200,8n1`:
`IIO context has 1 devices:  iio:device0: ad4111  8 channels found` (10 with the check
channels), each channel with `offset`, `raw` and `scale`. With open inputs raw is near 9.23
million, about 2.5 V (mid-scale, not a measurement). Voltage in mV = (raw + offset) x scale.

`IIO context has 0 devices`: the AD4111 did not answer. Check the CN0414's jumpers, its power and
its seating on the header first (that was the cause the one time it happened), before any code
change.

Console app: after the banner, `AD4111 ID 0x30D0 (expect 0x30Dx)` and one line a second with VIN0..VIN7 in mV.
With open inputs all eight channels read the same, about 2.6 V: that is not a measurement.

For a streaming app (an IIO buffer instead of single reads) see `streaming.md`.

## Validated

| Board | App | Validated |
|---|---|---|
| NUCLEO-F756ZG | console and IIO (`iio_info`, `iio_attr`, Scopy) | yes |
| NUCLEO-F767ZI | console and IIO (`iio_info`, `iio_attr`, Scopy) | yes |
| NUCLEO-H563ZI | console and IIO (`iio_info`, `iio_attr`, Scopy) | yes |
| NUCLEO-H753ZI | console and IIO (`iio_info`, `iio_attr`, Scopy) | yes |
