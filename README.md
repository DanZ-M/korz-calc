# korz-calc

A calculator inside the keyboard (ZMK central / dongle). Numbers come from the keyboard and,
with [korz-caliper](https://github.com/DanZ-M/korz-caliper), straight from the caliper. The
result is typed into the computer with one key. [korz-epaper](https://github.com/DanZ-M/korz-epaper)
shows it on the e-paper in place of the layer sphere.

## Keys

While calculator mode is on, these keys go to the calculator and not to the computer:
digits, `.` (or `,`), `+ - * /`, `=` / Enter, Backspace (delete a digit), and Escape / Delete
(first press clears the number, second press clears everything). Top-row and keypad keys both
work. Every other key (arrows, Tab, letters, ...) still reaches the computer, so you can move
between Excel cells while calculating.

The `&calc` behavior covers the rest:

| binding | does |
|---|---|
| `&calc CALC_MODE` | calculator mode on/off (`CALC_ON`, `CALC_OFF` also exist); the calculation in progress is kept across off/on (`CALC_KEEP_STATE`, default 1) |
| `&calc CALC_SEND` | finish the calculation, type the result + Tab into the computer |
| `&calc CALC_PASS` | caliper readings: to the computer as usual / into the calculator |
| `&calc CALC_MS` | M = the number shown |
| `&calc CALC_MR` | M becomes the number being typed |
| `&calc CALC_MSC` | M = the last caliper reading |
| `&calc CALC_CR` | the last caliper reading becomes the number being typed |
| `&calc CALC_CLEAR` | same as Escape |

Calculator mode can follow your number layer (`CALC_LAYER` in `calc_config.h`): by default it
switches off when that layer goes off (toggled off, or your layer timeout returns to QWERTY).
With `CALC_ON_WITH_LAYER 1` it also switches on when the layer comes on.

It works left to right like a pocket calculator: `2 + 3 * 4 =` gives 20. A minus right after an
operator starts a negative number: `5 * -2`.

### Example: face to bore centre

1. `CALC_MODE`, then measure the bore: `25.43` appears.
2. `/ 2 =` gives `12.715`. Press `CALC_MS` to store it in M.
3. Measure from the face to the near side of the bore: `8.30` appears.
4. `+`, then `CALC_MR`, then `=` gives `21.015`.
5. `CALC_SEND` types `21.015` and Tab into Excel.

## Wiring it in (dongle)

1. `config/west.yml`: add `korz-calc` (remote DanZ-M, revision main).
2. Copy `calc_config.h` to `config/calc_config.h` and edit it there.
3. Dongle `.conf`: `CONFIG_KORZ_CALC=y`.
4. Keymap: `#include <dt-bindings/korz/calc.h>` and `#include <behaviors/calc.dtsi>`, then bind
   the `&calc` commands you want (for example on the number layer).

## How it works

`src/calc.c` is added to ZMK's app target, like korz-keys, so its keycode listener runs before
ZMK's HID listener and can keep calculator keys away from the computer. Caliper readings come
through `korz_caliper_set_reading_handler()`: while calculator mode is on (and pass is off),
korz-caliper collects a reading's characters until the caliper's Enter and hands over the text.
Displays read the state with `korz_calc_get_view()` whenever `korz_calc_changed` is raised.
