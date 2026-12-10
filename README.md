# korz-calc

A calculator inside the keyboard (ZMK central / dongle). Numbers come from the keyboard and,
with [korz-caliper](https://github.com/DanZ-M/korz-caliper), straight from the caliper. The
result is typed into the computer with one key. [korz-epaper](https://github.com/DanZ-M/korz-epaper)
shows it on the e-paper in place of the layer sphere.

## Keys

While calculator mode is on, these keys go to the calculator and not to the computer:
digits, `.` (or `,`), `+ - * /`, `Shift+9` `Shift+0` (brackets), `Shift+6` (`^`), `Shift+5` (`%`),
`=` / Enter, Backspace (delete before the cursor) and Escape / Delete (empties the line; again on an
empty line: empties the history). Every other key (arrows, Tab, letters, ...) still reaches the
computer, so you can move between Excel cells while calculating. The calculator's own cursor and
history keys are `&calc` commands, put on a layer of your choice.

It follows the usual order of operations: `2 + 3 * 4 =` gives 14. Brackets, `2pi` and `3(4+1)` work.
A `+ - * / ^` typed on an empty line starts with the last result (`Ans`).

### &calc commands (dt-bindings/korz/calc.h)

| group | commands |
|---|---|
| mode / caliper | `CALC_MODE` `CALC_ON` `CALC_OFF` `CALC_PASS` `CALC_CR` `CALC_MSC` |
| result | `CALC_EXE` `CALC_SEND` `CALC_CLEAR` `CALC_MS` `CALC_MR` |
| cursor and editing | `CALC_LEFT` `CALC_RIGHT` `CALC_HOME` `CALC_END` `CALC_DEL` `CALC_INS` |
| history | `CALC_UP` `CALC_DOWN` (pick a line), `CALC_EXE` on a picked line (edit its expression), `CALC_PASTE` (its result into the line), `CALC_SEND` (type its result), `CALC_ANS` |
| basics (always built in) | `CALC_LPAR` `CALC_RPAR` `CALC_POW` `CALC_SQ` `CALC_SQRT` `CALC_INV` `CALC_NEG` `CALC_PI` `CALC_PCT` |
| `CALC_FN_TRIG` | `CALC_SIN` `CALC_COS` `CALC_TAN` `CALC_ASIN` `CALC_ACOS` `CALC_ATAN` `CALC_DEGRAD` |
| `CALC_FN_LOG` | `CALC_LN` `CALC_LOG` `CALC_EXPE` `CALC_TENX` `CALC_E` |
| `CALC_FN_EXTRA` | `CALC_EXPN` `CALC_MOD` `CALC_FACT` `CALC_ABS` |
| 2nd | `CALC_SECOND`: the next function key is its inverse (sin to asin, ln to e^x, x^2 to sqrt) |
| converters | `CALC_CONV(n)` / `CALC_CONVR(n)` (pair n, either way), `CALC_CONV_NEXT` `CALC_CONV_REV` `CALC_CONV_APPLY` |

A function whose switch is 0 in `calc_config.h` does nothing and is not built into the firmware.

### Converters

The pairs are the lines of `CALC_CONVERSIONS` in `calc_config.h` (in/mm, ft/m, cm3/L, kg/lb, C/F,
bar/psi by default; edit, add or reorder freely). `&calc CALC_CONV(0)` converts with the first
line (in to mm); the value is the picked history result, else the line (evaluated), else the last
result. The converted number replaces the line, so you can go on calculating with it.

### Example: face to bore centre

1. `CALC_MODE`, then measure the bore: `25.43` appears.
2. Type `/ 2 =` and the result is `12.715`. `CALC_MS` stores it in M.
3. Measure from the face to the near side of the bore: `8.30` appears.
4. `+`, then `CALC_MR`, then `=` gives `21.015`.
5. `CALC_SEND` types `21.015` and Tab into Excel.

## Tests

`sh tests/run.sh` builds the calculator core for the computer and runs it (editing, precedence,
history, converters, functions).

## Wiring it in (dongle)

1. `config/west.yml`: add `korz-calc` (remote DanZ-M, revision main).
2. Copy `calc_config.h` to `config/calc_config.h` and edit it there.
3. Dongle `.conf`: `CONFIG_KORZ_CALC=y`.
4. Keymap: `#include <dt-bindings/korz/calc.h>` and `#include <behaviors/calc.dtsi>`, then bind
   the `&calc` commands you want (for example on the number layer).

## How it works

`src/calc_core.c` is the calculator itself (plain C, tested on the computer); `src/calc.c` is added to ZMK's app target, like korz-keys, so its keycode listener runs before
ZMK's HID listener and can keep calculator keys away from the computer. Caliper readings come
through `korz_caliper_set_reading_handler()`: while calculator mode is on (and pass is off),
korz-caliper collects a reading's characters until the caliper's Enter and hands over the text.
Displays read the state with `korz_calc_get_view()` whenever `korz_calc_changed` is raised.
