---
name: datax-capi-stm32
description: Write, build, flash and run a CAPI app for ADI DataX™ with the CN0414 (AD4111) on an STM32 NUCLEO-F756ZG, F767ZI, H563ZI or H753ZI, served over IIO or printed on the console. Use when the datax-capi skill sends you here after the user picked STM32. Do NOT use it on its own; start with datax-capi, which asks the family first and holds the output contract and the serial-log console viewer.
license: Apache-2.0
compatibility: Linux host (arm64 or x86-64) with a CAPI workspace ($CAPI_WORKSPACE) holding capi, capi-stm32 and no-OS-click, plus STM32CubeMX with the STM32Cube firmware packages, the ST OpenOCD, the Arm GNU toolchain, cmake, ninja and libiio 1.x host tools. Needs the datax-capi skill installed next to it. Needs no network access.
metadata:
  displayName: "STM32 NUCLEO with the CN0414 (AD4111), CAPI and IIO (ADI DataX™)"
  program: datax
  version: "1.2.0"
  home: "capi-stm32/skills/datax-capi-stm32"
  owner: "@stolniceanuiustin"
  maintainers: "@stolniceanuiustin"
---

# ADI DataX™ CAPI apps on STM32 NUCLEO boards with the CN0414 (AD4111)

Goal: the user says what they want ("read the voltages over IIO", "print them once a second");
you **write that application yourself**, build it, flash it, and show it working. No finished app
ships with this skill. The facts live in two READMEs in the workspace; read them before writing
anything:

- **Board:** `$CAPI_WORKSPACE/capi-stm32/boards/<board>/README.md`: preset, `TARGET`, OpenOCD,
  USB port, Arduino pins, RESET, known failures.
- **Part:** `$CAPI_WORKSPACE/no-OS-click/drivers/adc/ad717x/README.md`, section "AD4111 on the
  EVAL-CN0414-ARDZ": wiring, ADC setup, the critical app code, the IIO
  device and its channels, expected readings, known failures.

`SKILL_DIR/assets/apps/README.md` has the build-file layout common to every app.

Assume the user is not an experienced embedded developer: before each step say in one plain
sentence what it does, name the exact cable, jumper or board, show the commands you run, and
report outcomes rather than raw output. The only questions are the configuration (1). Tell the
user the physical setup once, in one message (3), and carry on as if it is done: the checks show
when it is not, and then you tell the user what to change.

`SKILL_DIR` is this skill's folder (normally `~/.claude/skills/datax-capi-stm32`). The `datax-capi`
skill sent you here; the output contract and the `serial-log` console viewer are defined in it
(its `SKILL.md`, installed next to this skill).

## Output contract

Use the contract line from the `datax-capi` skill: `ADI DATAX CAPI: READY - <family> <board> <app>, <one reading line>` or `ADI DATAX CAPI: INCOMPLETE - <first step that failed or was skipped>`.

READY only when the app was built and flashed in this run, and the part answered: `iio_info`
listed the IIO device the part's README names, with its channels, and a `raw` read gave a value
(IIO app), or the console printed the ID and readings (console app).

## 1. Collect the inputs

Ask both as multiple-choice questions in the same round, **every run**, even when the user already
named a board or a goal. Use your harness's multiple-choice feature with exactly these options and
do not ask in free text; if it has none, show each list numbered and ask for the number.

1. **Board:** `NUCLEO-F756ZG`, `NUCLEO-F767ZI`, `NUCLEO-H563ZI`, `NUCLEO-H753ZI`. The board name is
   printed on the Nucleo's PCB. If the user is unsure, run `ls /dev/serial/by-id` and `lsusb`
   once and say what you see.
2. **What should it do:** `Read the voltages over IIO (default)`, `Print the voltages once a
   second on the console`, `Something else`. For the third, take a free-text answer; hints are
   only some channels, a different input range, sample rate or averaging, the reference and
   temperature check channels as well, or something with the board's LED or button together with
   the readings.

`<board>` is the board name in lower case with a dash: `nucleo-f756zg`, `nucleo-f767zi`,
`nucleo-h563zi`, `nucleo-h753zi`.

## 2. Read the READMEs

Read the board's README and the part's README section (above). If the board's "Known failures"
hits what the user wants (the NUCLEO-H753ZI has no D10 chip select), say so before going on. The
part's README says which ADC the CN0414 carries: never ask the user.

## 3. Set up and check

Run the checker with `<board>`. It searches this computer (nothing is assumed: workspace,
toolchain, STM32CubeMX, firmware package, OpenOCD, libiio client, the board's USB port) and prints
`OK` or `MISSING <what>: <how to fix>`:

```bash
bash SKILL_DIR/scripts/check-stm32-setup.sh <board>
```

- **Any `MISSING` line: stop.** Show the user those lines and say what the setup lacks. Do not
  install, clone, download or work around anything, and do not go on to write code.
- With no `MISSING`, use the `EXPORT` lines it prints (`PATH`, `CAPI_WORKSPACE`, `CAPI_DIR`,
  `OPENOCD_PATH`, `IIO_PORT`) as shell exports in every build, flash and read command: a shell
  does not keep them between commands.
- Only code from the repos is used: `capi`, `capi-stm32`, `no-OS-click` (branch `feature/iio`)
  and the CAPI port of libiio. They are read-only: if `git status` of one of them shows modified
  files, tell the user, and do not edit them to get past an error. The application goes in a
  **new folder**, `$CAPI_WORKSPACE/no-OS-click/examples/<app>/`.

**Tell the user the physical setup once, then assume it is done.** Build one message from the
part's README ("Wiring": how the add-on is fitted) and the board's README ("USB and console": which
USB connector), send it, and carry on without waiting for a reply. For a console app add line 3;
for an IIO app add line 4:

> Set the board up like this. I will carry on and tell you if something does not answer.
> 1. The **CN0414** <how it is fitted, from the part's README>.
> 2. The Nucleo's **<USB connector, from the board's README>** cable into this computer.
> 3. In a second terminal, type `serial-log <port>` and leave it running.
> 4. No serial terminal open on the Nucleo's port: the IIO client needs it to itself.

Then check that the board's port is there (the checker only notes its absence), with one bounded
wait that ends by itself. `<port-glob>` is the "Linux port" pattern in the board's README:

```bash
for i in $(seq 30); do
  ls <port-glob> >/dev/null 2>&1 && { echo "port found"; break; }
  sleep 2
  [ "$i" = 30 ] && echo "no port after 1 minute"
done
```

With no port after a minute, tell the user to plug the board's USB cable (the one the board's
README names) into this computer. Resolve the port with `readlink -f` to `<port>` (it is the
checker's `IIO_PORT`). For a console app give the user the exact `serial-log <port>` line; if
their terminal says `command not found`, they run `SKILL_DIR/../datax-capi/scripts/serial-log.sh
<port>` with the full path.

## 4. Write the app

Read `SKILL_DIR/assets/apps/README.md`, then the part's README section "Using it in a CAPI app".
Write the files they list in `$CAPI_WORKSPACE/no-OS-click/examples/<app>/`, for the user's board
and goal, with `TARGET` from the board's README. Use the folder name the part's README suggests
unless the goal needs another. If the folder already exists, ask whether to overwrite it (yes or
no). An IIO app serves the part's attribute-only IIO device ("IIO device" in the part's README):
the host reads its values with `iio_info` and `iio_attr`. It has no buffer: do not write one, and
do not use `iio_rwdev` or `iio_readdev`. Keep everything the READMEs mark as required, and for an IIO app no `printf` and
`return iiod_uart_run(uart, NULL)` as the last line.

## 5. Build and flash

```bash
cd $CAPI_WORKSPACE/no-OS-click/examples/<app>
cmake --preset <board> -DOPENOCD_PATH=<openocd>
cmake --build build-stm32/<board>
```

`<openocd>` is the `OPENOCD_PATH` the checker printed; the board's README says which OpenOCD the
board needs. If the build fails, read the first error and fix **your** code; do not edit the
drivers or capi-stm32. Then flash, which overwrites the program on the board, as the user asked
by choosing a board and a goal:

```bash
cmake --build build-stm32/<board> --target flash
```

Success ends with `Verified OK`. Right after a flash, wait two seconds.

## 6. Show it working

`<device>` and `<channel>` are the IIO device name and a channel name from the part's README
("IIO device").

**IIO app.** The IIO client opens the board's port, so nothing else may be reading it (3). Read
with one bounded command that retries, because the first call after a flash or reset often times
out (`$IIO_PORT` from the checker; globs in a URI are not expanded, so use the `readlink -f` path):

```bash
URI=serial:$IIO_PORT,115200,8n1
for i in $(seq 6); do
  iio_info -u $URI > /tmp/iio.out 2>&1 && { echo "iio ok"; break; }
  sleep 5
  [ "$i" = 6 ] && echo "no answer after 30 seconds"
done
cat /tmp/iio.out                                                  # compare with "Expected readings"
iio_attr -u $URI -c <device> <channel> raw                        # one reading
```

These commands only read: never give `iio_attr` a value to write unless the user asks. Do not run
`serial-log` on an IIO app: the UART carries the IIO protocol and a reader splits it. On "no
answer after 30 seconds", tell the user to press the board's RESET button once (the board's README
names it), run it again, then go to 7.

**Console app.** You read the result from `~/serial.log`; the user does not report it. Note where
the log ends, tell the user what to do, and wait for new lines:

```bash
wc -l < ~/serial.log > /tmp/serial.mark
```

Tell the user: "Press the Nucleo's <RESET button, from the board's README> once. I will read the
console myself." Then:

```bash
N=$(cat /tmp/serial.mark)
for i in $(seq 30); do
  tr -d '\r' < ~/serial.log | tail -n +$((N + 1)) | grep -a -q . && { echo "console active"; break; }
  sleep 2
  [ "$i" = 30 ] && echo "no console lines after 1 minute"
done
```

On "console active", wait about 5 seconds and read the new lines once with
`N=$(cat /tmp/serial.mark); tr -d '\r' < ~/serial.log | tail -n +$((N + 1)) | tail -25`. On "no
console lines after 1 minute", go to 7 and tell the user the fix (is `serial-log` running on the
right port, did they press RESET), then wait again with the same mark.

Compare the readings with the part's README "Expected readings". If it says the value with open
inputs is not a measurement, say so, and suggest the user apply a known voltage to one input and
read that channel again. Report what was seen, not what was expected.

## 7. If something fails

Say the most likely fix as an instruction, then run the same check or wait again and carry on with
what it shows. Give the next fix to try if that does not work. Look the symptom up in this order:

1. The board's README, "Known failures" (wrong port, a board that does not compile or flash).
2. The part's README, "Known failures" (0 devices, wrong readings): it says what to check on the
   hardware before any code change.
3. `SKILL_DIR/assets/apps/README.md`, "What does not work" (compiler, libiio client, URI globs).

## 8. How to view the data (always end with this)

- **Terminal, on the host:** the commands in 6, repeated, or
  `watch -n1 "iio_attr -u serial:<port>,115200,8n1 -c <device> <channel> raw"`.
- **Scopy (an IIO app): always prompt the user to open it.** Follow "Show an IIO device in
  Scopy" in the `datax-capi` skill, with `<device>` and `<channel>` from the part's README ("IIO
  device") and 115200 baud. The app has no buffer, so point to the Debugger and the Data
  Logger. Scopy on another computer works
  the same way: plug the board into it, and use the port name that computer gives (`COMx` on
  Windows; the board's README, "USB and console").

## 9. Report

Start with the output contract line, then:

- The board, what the app does, and its folder.
- The build line and result, and whether it was flashed (`Verified OK`).
- The `iio_info` or console output that showed the part, and the readings with what they mean.
- What was not tested in this run (Scopy, the other boards), and anything wrong.
- Anything that looks wrong in capi, capi-stm32 or no-OS-click, as a proposed change; do not
  apply it.
- New pitfalls worth recording, as a proposed change to the board's or the part's README; do not
  apply it.

## Fallback

- A prerequisite in 3 is missing: say which one and stop. Do not install, clone or pull anything.
- The part never answers after the fixes in 7: report `INCOMPLETE` with the step and what the
  client printed. Never invent a reading.

## Limitations

- Only the EVAL-CN0414-ARDZ (AD4111) on the four NUCLEO boards in 1. The NUCLEO-H753ZI BSP has no
  D10 chip select (its README, "Known failures").
- IIO is attribute-only on every board: `iio_info` and `iio_attr` read the values. There is no
  buffer, so `iio_rwdev` and `iio_readdev` do not work.
- Scopy has not been tried with this app: say so when you prompt the user to open it.
- Needs the user at the board to fit the CN0414, plug the USB cable and press RESET; it assumes
  the setup is done and finds out from the checks.
- Reads `~/serial.log`, device listings and (for an IIO app) one `iio_info` call itself; it does
  not open the serial port otherwise, and a console app relies on the user running `serial-log`.
- Expects the CAPI workspace layout (`capi`, `capi-stm32`, `no-OS-click`, the STM32Cube
  firmware packages, STM32CubeMX and the ST OpenOCD) with its environment set in the login shell.
