---
name: datax-capi-stm32
description: Write, build, flash and run a CAPI app for the CN0414 (AD4111) on an STM32 NUCLEO-F756ZG, F767ZI, H563ZI or H753ZI, printed on the console (the default) or, when the user asks for IIO, served over IIO. Use it when the datax-no-os skill sends you here after the user picked STM32. Do NOT use it on its own: start with datax-no-os, which asks the family first and holds the output contract and the serial-log console viewer.
license: Apache-2.0
compatibility: Linux host (arm64 or x86-64) with a CAPI workspace ($CAPI_WORKSPACE) holding capi, capi-stm32 and no-OS-click, plus STM32CubeMX with the STM32Cube firmware packages, the ST OpenOCD, the Arm GNU toolchain, cmake, ninja and libiio 1.x host tools. Needs the datax-no-os skill installed next to it. Needs no network access.
metadata:
  displayName: "STM32 NUCLEO with the CN0414 (AD4111), CAPI and IIO (ADI DataX™)"
  program: datax
  version: "1.1.0"
  home: "capi-stm32/skills/datax-capi-stm32"
  owner: "@stolniceanuiustin"
  maintainers: "@stolniceanuiustin @Nicolae-daniel-Deaconescu_adi"
---

# STM32 NUCLEO: the CN0414 (AD4111)

Goal: by default the voltages are printed on the console once a second; if the user asks for
something else ("stream the voltages over IIO", "show them in Scopy") you do that instead.
You **write that application yourself**, build it, flash it, and show it working. No finished app
ships with this skill. The facts live in two READMEs in the workspace; read them before writing
anything:

- **Board:** `$CAPI_WORKSPACE/capi-stm32/boards/<board>/README.md`: preset, `TARGET`, OpenOCD,
  USB port, Arduino pins, RESET, what works with the CN0414, known failures.
- **Part:** `SKILL_DIR/assets/apps/cn0414/README.md` (EVAL-CN0414-ARDZ with the AD4111): wiring, ADC setup, validated boards, the critical app code, the IIO
  device and its channels, expected readings, known failures, streaming.

`SKILL_DIR/assets/apps/README.md` has the build-file layout common to every app.

Assume the user is not an experienced embedded developer: before each step say in one plain
sentence what it does, name the exact cable, jumper or board, show the commands you run, and
report outcomes rather than raw output. The only questions are the configuration (1). Tell the
user the physical setup once, in one message (3), and carry on as if it is done: the checks show
when it is not, and then you tell the user what to change.

`SKILL_DIR` is this skill's folder (normally `~/.claude/skills/datax-capi-stm32`). The `datax-no-os`
skill sent you here; the output contract and the `serial-log` console viewer are defined in it
(its `SKILL.md`, installed next to this skill).

## Output contract

Use the contract line from the `datax-no-os` skill: `ADI DATAX CAPI: READY - <family> <board> <app>, <one reading line>` or `ADI DATAX CAPI: INCOMPLETE - <first step that failed or was skipped>`.

READY only when the app was built and flashed in this run, and the part answered: `iio_info`
listed the IIO device the part's README names, with its channels, and a `raw` read gave a value
(IIO app), or the console printed the ID and readings (console app).

## 1. Collect the inputs

Ask the board as a multiple-choice question, **every run**, even when the user already named a
board. When the answer arrives, start working at once: no recap, no "shall I start?", no
confirmation. Use your harness's multiple-choice feature with exactly these options and do not ask
in free text; if it has none, show the list numbered and ask for the number.

**Board:** `NUCLEO-F756ZG`, `NUCLEO-F767ZI`, `NUCLEO-H563ZI`, `NUCLEO-H753ZI`. The board name is
   printed on the Nucleo's PCB. If the user is unsure, run `ls /dev/serial/by-id` and `lsusb`
   once and say what you see.
**Do not ask what the app should do.** Build the console app that prints VIN0..VIN7 once a second
(`ad4111_console`). If the user's request already says something else, do that: a request that
names IIO, libiio, `iio_info`, `iio_attr` or Scopy means the IIO app (`ad4111_iio`); hints for
other goals are only some channels, a different input range, sample rate or averaging, the
reference and temperature check channels as well, or something with the board's LED or button
together with the readings.

`<board>` is the board name in lower case with a dash: `nucleo-f756zg`, `nucleo-f767zi`,
`nucleo-h563zi`, `nucleo-h753zi`.

## 2. Read what is known to work

Read the board's README and the part's README section (above). If either marks the chosen board
as not working or not compiling, say so before going on. The part's README says which
ADC the CN0414 carries: never ask the user. Do not promise more than the READMEs record.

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
USB connector), send it, and carry on without waiting for a reply. For a console app (the default)
add line 3; for an IIO app leave it out:

> Set the board up like this. I will carry on and tell you if something does not answer.
> 1. The **CN0414** <how it is fitted, from the part's README>.
> 2. The Nucleo's **<USB connector, from the board's README>** cable into this computer.
> 3. In a second terminal, type `serial-log` and leave it running.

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
checker's `IIO_PORT`). For a console app (the default) tell the user to type `serial-log` (it finds the port
by itself; with two boards plugged in, `serial-log <port>`); if their terminal says `command not
found`, they run `SKILL_DIR/../datax-no-os/scripts/serial-log.sh` with the full path.

## 4. Write the app

Read `SKILL_DIR/assets/apps/README.md`, then the part's README, `SKILL_DIR/assets/apps/cn0414/README.md`.
Write the files they list in `$CAPI_WORKSPACE/no-OS-click/examples/<app>/`, for the user's board
and goal, with `TARGET` from the board's README. Use the folder name the part's README suggests
unless the goal needs another. If the folder already exists, ask whether to overwrite it (yes or
no). For a streaming app also read `SKILL_DIR/assets/apps/cn0414/streaming.md`: it has **not been run**, so say
so, be ready to iterate, tell the user the real per-channel rate, and report what rate was reached,
what failed and what was not tried. Keep everything the READMEs mark as required, and for an IIO app no `printf` and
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

**IIO app.** The IIO client opens the board's port, so nothing else may be reading it. Close the
serial connection yourself first, without asking the user:
`bash SKILL_DIR/../datax-no-os/scripts/free-port.sh $IIO_PORT` (it pauses the user's `serial-log`
and closes any other serial reader; it must print `port free`). Read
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

These commands only read: never give `iio_attr` a value to write unless the user asks. Never leave
`serial-log` running on an IIO app: the UART carries the IIO protocol and a reader splits it. On "no
answer after 30 seconds", tell the user to press the board's RESET button once (the board's README
names it), run it again, then go to 7.

**Console app.** If `~/.serial-log.pause` exists (an earlier IIO run paused the user's `serial-log`),
remove it: `rm -f ~/.serial-log.pause`. You read the result from `~/serial.log`; the user does not report it. Note where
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

- **Console app (the default):** the values are in the user's `serial-log` window and in
  `~/serial.log`.
- **IIO app, terminal:** the commands in 6, repeated, or
  `watch -n1 "iio_attr -u serial:<port>,115200,8n1 -c <device> <channel> raw"`.
- **Scopy (an IIO app only): always prompt the user to open it.** Follow "Show an IIO device in
  Scopy" in the `datax-no-os` skill, with `<device>` and `<channel>` from the part's README ("IIO
  device") and 115200 baud. The default app has no buffer, so point to the Debugger and the Data
  Logger; a streaming app can also be captured with the ADC tool. Scopy on another computer works
  the same way: plug the board into it, and use the port name that computer gives (`COMx` on
  Windows; the board's README, "USB and console").

## 9. Report

Start with the output contract line, then:

- The board, what the app does, and its folder.
- The build line and result, and whether it was flashed (`Verified OK`).
- The `iio_info` or console output that showed the part, and the readings with what they mean.
- What was not done in this run (a streaming app, Scopy if the user did not open it, the other boards), and anything wrong.
- Anything that looks wrong in capi, capi-stm32 or no-OS-click, as a proposed change; do not
  apply it.
- New results worth recording (a board or app that now runs), as a proposed change to the board's
  or the part's README; do not apply it.

## Fallback

- A prerequisite in 3 is missing: say which one and stop. Do not install, clone or pull anything.
- The part never answers after the fixes in 7: report `INCOMPLETE` with the step and what the
  client printed. Never invent a reading.

## Limitations

- Only the EVAL-CN0414-ARDZ (AD4111) on the four NUCLEO boards in 1. The validated combinations
  are in the READMEs.
- Needs the user at the board to fit the CN0414, plug the USB cable and press RESET; it assumes
  the setup is done and finds out from the checks.
- Reads `~/serial.log`, device listings and (for an IIO app) one `iio_info` call itself; it does
  not open the serial port otherwise, and a console app relies on the user running `serial-log`.
- Expects the CAPI workspace layout (`capi`, `capi-stm32`, `no-OS-click`, the STM32Cube
  firmware packages, STM32CubeMX and the ST OpenOCD) with its environment set in the login shell.
