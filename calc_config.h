/* ===========================================================================
 * calc_config.h - the ONE file you edit for the korz-calc module.
 * Copy it to your ZMK config folder (config/calc_config.h, next to keyfx_config.h).
 * Without it the module uses the defaults written here.
 *
 * HOW IT WORKS
 *   &calc CALC_MODE switches calculator mode on/off. While it is on:
 *   - digits, . , + - * / ( ) ^ % = Enter Backspace Escape (top row or keypad) go to the calculator,
 *     not the computer. Every other key (arrows, letters, Tab ...) still goes to the computer.
 *   - each caliper reading becomes the number being typed (and is kept as "C"),
 *     unless &calc CALC_PASS is on: then readings go to the computer as usual.
 *   - &calc CALC_SEND types the result into the computer, then the suffix below.
 *   The calculator follows the usual order of operations, like a Casio: 2 + 3 * 4 = 14, with
 *   brackets, a cursor to edit the line, and a history of the last results (see below).
 *
 * Key names are ZMK's (the ones you use in the keymap).
 * =========================================================================== */

/* ---- sending the result ---- */
#define CALC_SEND_SUFFIX      TAB  /* key after the number; CALC_NONE = nothing               */
#define CALC_DECIMALS         3    /* digits after the point, rounded                         */
#define CALC_TRIM_ZEROS       1    /* 1: 12.700 is sent and shown as 12.7                      */
#define CALC_DECIMAL_KEY      DOT  /* key typed for the decimal point (COMMA for 12,7)         */
#define CALC_KEY_MS           10   /* how long each typed key is held, and the gap after it    */
#define CALC_CLEAR_AFTER_SEND 1    /* 1: start a new calculation after sending (M and C stay)  */
#define CALC_EXIT_AFTER_SEND  0    /* 1: also leave calculator mode after sending              */

/* ---- caliper ---- */
#define CALC_PASS_AT_START    0    /* 1: readings go to the computer until CALC_PASS is pressed */

/* ---- memory of the calculation ---- */
#define CALC_KEEP_STATE       1    /* 1: turning calculator mode off (CALC_MODE, leaving the layer)
                                      and on again keeps the calculation in progress: the number
                                      being typed, the pending operator and the line above it, the
                                      last result. 0: every switch starts from a clean calculator.
                                      Pressing CALC_CLEAR twice always clears. M and C are kept
                                      either way. Power off or reset clears everything.           */

/* ---- following a layer ---- */
#define CALC_LAYER            1    /* the layer the calculator keys live on (your NUMB layer),
                                      counted from 0 like in the keymap; -1 = not tied to a layer */
#define CALC_OFF_WITH_LAYER   1    /* 1: leaving CALC_LAYER (toggle off, layer timeout ...)
                                      switches calculator mode off too                         */
#define CALC_ON_WITH_LAYER    0    /* 1: entering CALC_LAYER switches calculator mode on       */

/* ---- editing and history ---- */
#define CALC_HISTORY          10   /* results kept: pick one with CALC_UP / CALC_DOWN (1..20)    */
#define CALC_EDIT_MAX         64   /* key presses in the line being edited (16..120)             */
#define CALC_INSERT_DEFAULT   1    /* 1: typing inserts, 0: typing overwrites (CALC_INS toggles) */
#define CALC_WRAP_CURSOR      1    /* 1: CALC_LEFT at the start jumps to the end, and back       */

/* ---- functions: 1 = built in and the keys work, 0 = left out of the firmware ----
 * Always built in: ( ) + - * / ^  x^2  sqrt  1/x  (-)  pi  Ans  %  and the converters.   */
#define CALC_FN_TRIG          0    /* sin cos tan asin acos atan, CALC_DEGRAD                    */
#define CALC_FN_LOG           0    /* ln log e^x 10^x e                                          */
#define CALC_FN_EXTRA         0    /* EXP (1.5E3), mod, n!, abs                                  */
#define CALC_DEG_DEFAULT      1    /* 1: angles in degrees at start, 0: radians                  */

/* ---- converters ----
 * One line per pair: CALC_CONV("from", "to", factor, offset)   to = from * factor + offset.
 * The order is the number of the key: &calc CALC_CONV(0) is the first line, CALC_CONV(1) the
 * second, ...  &calc CALC_CONVR(n) converts the other way (mm > in). &calc CALC_CONV_NEXT
 * picks a pair, CALC_CONV_REV swaps its direction, CALC_CONV_APPLY converts with it.
 * The value converted is the picked history result, else the line (evaluated), else the last
 * result; the converted number replaces the line so you can keep calculating with it.
 * Names: up to 4 characters. Add, remove or reorder lines freely. */
#define CALC_CONVERSIONS \
	CALC_CONV("in",  "mm",  25.4,         0)  \
	CALC_CONV("ft",  "m",   0.3048,       0)  \
	CALC_CONV("cm3", "L",   0.001,        0)  \
	CALC_CONV("kg",  "lb",  2.2046226218, 0)  \
	CALC_CONV("C",   "F",   1.8,          32) \
	CALC_CONV("bar", "psi", 14.5037738,   0)
