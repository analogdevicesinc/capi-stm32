# CAPI apps on STM32 NUCLEO: the build-file layout

The apps are not shipped as code. Write the files from this page (the layout, common to every app)
plus two READMEs in the workspace:

- the board's: `$CAPI_WORKSPACE/capi-stm32/boards/<board>/README.md` (preset, `TARGET`, OpenOCD,
  port, pins, known failures);
- the part's: for the CN0414 (AD4111), `$CAPI_WORKSPACE/no-OS-click/drivers/adc/ad717x/README.md`,
  section "AD4111 on the EVAL-CN0414-ARDZ" (driver build lines, `project.conf`, includes, the
  critical code, expected readings, streaming).

The folder goes in `$CAPI_WORKSPACE/no-OS-click/examples/<app>/` (the CMake uses `../../drivers`
and `../../util`) and holds `CMakeLists.txt  CMakePresets.json  module.yml  project.conf
.gitignore  src/main.c`. Start the C and CMake files with the ADI header,
`Copyright (c) 2026 Analog Devices, Inc.` and `SPDX-License-Identifier: BSD-3-Clause`.

## CMakeLists.txt

Order matters. `<app>` is the project and target name. The driver lines come from the part's
README.

```cmake
cmake_minimum_required(VERSION 3.27)
if(NOT DEFINED CAPI_DIR)
    if(NOT DEFINED ENV{CAPI_DIR})
        message(FATAL_ERROR "CAPI_DIR not set")
    endif()
    set(CAPI_DIR "$ENV{CAPI_DIR}")
endif()
include("${CAPI_DIR}/sdk/cmake/capi_create_application.cmake")
capi_resolve_platform()               # before project(): CMake reads the toolchain file there
project(<app> LANGUAGES C ASM)        # a literal call, not in a macro

# driver sources, capi_create_application(<app> SOURCES src/main.c ...) and
# target_include_directories(...): from the part's README

add_subdirectory("${LIBIIO_DIR}" "${CMAKE_BINARY_DIR}/libiio")   # IIO apps only
target_link_libraries(<app> PRIVATE libiio::capi)
```

## module.yml, project.conf, .gitignore, CMakePresets.json

```yaml
name: <app>
type: application
version: "0.9.0"
description: "<one line>"
capi_version_requirement: ">=0.9.0"
depends:
  platform:
    stm32: {git: "https://github.com/analogdevicesinc/capi-stm32.git", checkout: main}
  packages:                     # IIO apps only; it gives LIBIIO_DIR
    - libiio: {version: ">=1.0.0", git: "https://github.com/CioRadu1/libiio.git", checkout: capi-port-without-capi-value, subdir: capi}
```

- `project.conf`: the `CONFIG_*` lines the part's README lists (`CONFIG_UART=y` always).
- `.gitignore`: `build/`, `build-*/`, `capi.lock.yml`.
- `CMakePresets.json`: version 7, `cmakeMinimumRequired` 3.27, one configure preset per board,
  generator `Ninja`, `binaryDir` `${sourceDir}/build-stm32/<board>`, and in `cacheVariables`
  `PLATFORM=stm32`, `BOARD=<board>`, `TARGET=<from the board's README>`,
  **`USE_VENDOR_TOOLCHAIN=OFF`** (builds with the `arm-none-eabi-gcc` the checker found; `ON`
  would need STM32CubeIDE).

## src/main.c: rules for every app

1. `capi_platform_init();` first, then `capi_uart_init(&uart, &bsp_uart_cfg);`.
2. **IIO app: do not call `capi_stdio_init()` and never `printf`.** The UART carries the IIO
   protocol; text on it corrupts the client's session. **Console app: call
   `capi_stdio_init(uart)` first and use `\r\n`.**
3. IIO objects (the IIO device and the driver handle) must stay alive: static or heap, not the
   stack of a function that returns.
4. **IIO app, last line: `return iiod_uart_run(uart, NULL);`**. It does not return. Call it even
   if the part did not answer: the client then sees an empty context (0 devices). `idle` (the
   second argument) is for your own short work (e.g. blinking an LED); it must not block or use
   the UART.
5. A console app prints the chip ID once, then the readings. Print integers, not floats.

## What does not work (seen)

- An `arm-none-eabi-gcc` whose newlib lacks `PRIu64` (the Debian/Ubuntu package): the build stops
  with `expected ')' before 'PRIu64'`. The checker rejects such a compiler.
- libiio 0.26 clients: they cannot open the firmware's context. Use libiio 1.x.
- `serial:/dev/serial/by-id/*...` in a URI (globs are not expanded): resolve with `readlink -f`.
- Editing the drivers or capi-stm32 to get past an error: do not; fix the application.
