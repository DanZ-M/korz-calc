/* ===========================================================================
 * calc_config.h - the ONE file you edit for the korz-calc module.
 * Copy it to your ZMK config folder (config/calc_config.h, next to keyfx_config.h).
 * Without it the module uses the defaults written here.
 *
 * HOW IT WORKS
 *   &calc CALC_MODE switches calculator mode on/off. While it is on:
 *   - digits, . , + - * / = Enter Backspace Escape (top row or keypad) go to the calculator,
 *     not the computer. Every other key (arrows, letters, Tab ...) still goes to the computer.
 *   - each caliper reading becomes the number being typed (and is kept as "C"),
 *     unless &calc CALC_PASS is on: then readings go to the computer as usual.
 *   - &calc CALC_SEND types the result into the computer, then the suffix below.
 *   The calculator works left to right like a pocket calculator: 2 + 3 * 4 = 20.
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
