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

/* ---- unit converter (the converter window, &calc CALC_CONV_OPEN) ----
 * One line per unit: CALC_UNIT("group", "unit", factor, offset). Units with the same group name
 * must be listed together; the group is a page of the window and any two units of it convert into
 * each other. factor and offset bring a value to the group's base unit:
 *     base = value * factor + offset       (the first unit of each group is the base, or any one you like)
 * so a pair needs no table of its own. Group names: up to 12 characters; unit names: up to 8. */
#define CALC_UNITS \
	CALC_UNIT("Length", "um", 1e-06, 0) \
	CALC_UNIT("Length", "mm", 0.001, 0) \
	CALC_UNIT("Length", "cm", 0.01, 0) \
	CALC_UNIT("Length", "m", 1.0, 0) \
	CALC_UNIT("Length", "km", 1000.0, 0) \
	CALC_UNIT("Length", "mil", 2.54e-05, 0) \
	CALC_UNIT("Length", "in", 0.0254, 0) \
	CALC_UNIT("Length", "ft", 0.3048, 0) \
	CALC_UNIT("Length", "yd", 0.9144, 0) \
	CALC_UNIT("Length", "mi", 1609.344, 0) \
	CALC_UNIT("Area", "mm2", 1e-06, 0) \
	CALC_UNIT("Area", "cm2", 0.0001, 0) \
	CALC_UNIT("Area", "m2", 1.0, 0) \
	CALC_UNIT("Area", "ha", 10000.0, 0) \
	CALC_UNIT("Area", "in2", 0.00064516, 0) \
	CALC_UNIT("Area", "ft2", 0.09290304, 0) \
	CALC_UNIT("Area", "yd2", 0.83612736, 0) \
	CALC_UNIT("Volume", "mm3", 1e-09, 0) \
	CALC_UNIT("Volume", "cm3", 1e-06, 0) \
	CALC_UNIT("Volume", "mL", 1e-06, 0) \
	CALC_UNIT("Volume", "L", 0.001, 0) \
	CALC_UNIT("Volume", "m3", 1.0, 0) \
	CALC_UNIT("Volume", "in3", 1.6387064e-05, 0) \
	CALC_UNIT("Volume", "ft3", 0.028316846592, 0) \
	CALC_UNIT("Volume", "floz", 2.95735295625e-05, 0) \
	CALC_UNIT("Volume", "qtUS", 0.000946352946, 0) \
	CALC_UNIT("Volume", "galUS", 0.003785411784, 0) \
	CALC_UNIT("Volume", "galUK", 0.00454609, 0) \
	CALC_UNIT("Mass", "mg", 1e-06, 0) \
	CALC_UNIT("Mass", "g", 0.001, 0) \
	CALC_UNIT("Mass", "kg", 1.0, 0) \
	CALC_UNIT("Mass", "t", 1000.0, 0) \
	CALC_UNIT("Mass", "oz", 0.028349523125, 0) \
	CALC_UNIT("Mass", "lb", 0.45359237, 0) \
	CALC_UNIT("Force", "N", 1.0, 0) \
	CALC_UNIT("Force", "kN", 1000.0, 0) \
	CALC_UNIT("Force", "lbf", 4.4482216152605, 0) \
	CALC_UNIT("Force", "kgf", 9.80665, 0) \
	CALC_UNIT("Force", "ozf", 0.2780138509537812, 0) \
	CALC_UNIT("Temperature", "C", 1.0, 0) \
	CALC_UNIT("Temperature", "F", 0.5555555555555556, -17.77777777777778) \
	CALC_UNIT("Temperature", "K", 1.0, -273.15) \
	CALC_UNIT("Temperature", "R", 0.5555555555555556, -273.15) \
	CALC_UNIT("Pressure", "Pa", 1.0, 0) \
	CALC_UNIT("Pressure", "hPa", 100.0, 0) \
	CALC_UNIT("Pressure", "kPa", 1000.0, 0) \
	CALC_UNIT("Pressure", "MPa", 1000000.0, 0) \
	CALC_UNIT("Pressure", "mbar", 100.0, 0) \
	CALC_UNIT("Pressure", "bar", 100000.0, 0) \
	CALC_UNIT("Pressure", "psi", 6894.757293168, 0) \
	CALC_UNIT("Pressure", "ksi", 6894757.293168, 0) \
	CALC_UNIT("Pressure", "atm", 101325.0, 0) \
	CALC_UNIT("Pressure", "kgf/cm2", 98066.5, 0) \
	CALC_UNIT("Pressure", "mmHg", 133.322387415, 0) \
	CALC_UNIT("Pressure", "torr", 133.32236842105263, 0) \
	CALC_UNIT("Pressure", "inHg", 3386.389, 0) \
	CALC_UNIT("Pressure", "mmH2O", 9.80665, 0) \
	CALC_UNIT("Pressure", "inH2O", 249.0889, 0) \
	CALC_UNIT("Flow rate", "m3/s", 1.0, 0) \
	CALC_UNIT("Flow rate", "m3/min", 0.016666666666666666, 0) \
	CALC_UNIT("Flow rate", "m3/h", 0.0002777777777777778, 0) \
	CALC_UNIT("Flow rate", "L/s", 0.001, 0) \
	CALC_UNIT("Flow rate", "L/min", 1.6666666666666667e-05, 0) \
	CALC_UNIT("Flow rate", "L/h", 2.7777777777777776e-07, 0) \
	CALC_UNIT("Flow rate", "mL/s", 1e-06, 0) \
	CALC_UNIT("Flow rate", "mL/min", 1.6666666666666667e-08, 0) \
	CALC_UNIT("Flow rate", "gal/min", 6.30901964e-05, 0) \
	CALC_UNIT("Flow rate", "gal/h", 1.0515032733333334e-06, 0) \
	CALC_UNIT("Flow rate", "ukg/min", 7.576816666666667e-05, 0) \
	CALC_UNIT("Flow rate", "ft3/s", 0.028316846592, 0) \
	CALC_UNIT("Flow rate", "ft3/min", 0.0004719474432, 0) \
	CALC_UNIT("Flow rate", "ft3/h", 7.86579072e-06, 0) \
	CALC_UNIT("Speed", "mm/s", 0.001, 0) \
	CALC_UNIT("Speed", "mm/min", 1.6666666666666667e-05, 0) \
	CALC_UNIT("Speed", "m/s", 1.0, 0) \
	CALC_UNIT("Speed", "m/min", 0.016666666666666666, 0) \
	CALC_UNIT("Speed", "km/h", 0.2777777777777778, 0) \
	CALC_UNIT("Speed", "in/s", 0.0254, 0) \
	CALC_UNIT("Speed", "in/min", 0.00042333333333333334, 0) \
	CALC_UNIT("Speed", "ft/s", 0.3048, 0) \
	CALC_UNIT("Speed", "ft/min", 0.00508, 0) \
	CALC_UNIT("Speed", "mph", 0.44704, 0) \
	CALC_UNIT("Speed", "kn", 0.5144444444444445, 0) \
	CALC_UNIT("Angle", "deg", 1.0, 0) \
	CALC_UNIT("Angle", "rad", 57.29577951308232, 0) \
	CALC_UNIT("Angle", "grad", 0.9, 0) \
	CALC_UNIT("Angle", "rev", 360.0, 0) \
	CALC_UNIT("Angle", "arcmin", 0.016666666666666666, 0) \
	CALC_UNIT("Angle", "arcsec", 0.0002777777777777778, 0) \
	CALC_UNIT("Torque", "Nm", 1.0, 0) \
	CALC_UNIT("Torque", "kNm", 1000.0, 0) \
	CALC_UNIT("Torque", "Nmm", 0.001, 0) \
	CALC_UNIT("Torque", "Ncm", 0.01, 0) \
	CALC_UNIT("Torque", "lbf.ft", 1.3558179483314003, 0) \
	CALC_UNIT("Torque", "lbf.in", 0.1129848290276167, 0) \
	CALC_UNIT("Torque", "kgf.m", 9.80665, 0) \
	CALC_UNIT("Torque", "kgf.cm", 0.0980665, 0) \
	CALC_UNIT("Torque", "ozf.in", 0.007061551814, 0)
