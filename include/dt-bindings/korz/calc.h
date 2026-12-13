/* korz-calc: commands for &calc  (#include <dt-bindings/korz/calc.h>) */
#pragma once

/* mode and caliper */
#define CALC_MODE  0 /* calculator mode on/off */
#define CALC_SEND  1 /* type the picked result, else the line's result (then the suffix, Tab by default) */
#define CALC_PASS  2 /* caliper readings: to the computer / into the calculator (toggle) */
#define CALC_MS    3 /* memory store: M = the picked result, else the line's result */
#define CALC_MR    4 /* memory recall: M becomes the number at the cursor */
#define CALC_MSC   5 /* M = the last caliper reading */
#define CALC_CR    6 /* the last caliper reading becomes the number at the cursor */
#define CALC_CLEAR 7 /* empties the line; pressed again on an empty line: empties the history */
#define CALC_ON    8
#define CALC_OFF   9

/* cursor, history, editing */
#define CALC_LEFT  10 /* cursor one step left (wraps at the start, CALC_WRAP_CURSOR) */
#define CALC_RIGHT 11
#define CALC_UP    12 /* pick the previous history line; again: the one before */
#define CALC_DOWN  13 /* pick the next one; past the newest: back to the line */
#define CALC_HOME  14
#define CALC_END   15
#define CALC_DEL   16 /* delete before the cursor (same as Backspace) */
#define CALC_INS   17 /* insert / overwrite */
#define CALC_EXE   18 /* =  (a picked history line: copy its expression into the line to edit) */
#define CALC_ANS   19 /* the last result, inside the line */
#define CALC_PASTE 20 /* the picked result (else the last one) as a number at the cursor */

/* maths: the basics are always built in */
#define CALC_LPAR  21
#define CALC_RPAR  22
#define CALC_SQ    23 /* x^2 */
#define CALC_SQRT  24
#define CALC_POW   25 /* ^ */
#define CALC_INV   26 /* 1/x  (x^-1) */
#define CALC_NEG   27 /* the (-) key: a minus that always means "negative" */
#define CALC_PI    28
#define CALC_PCT   29 /* % */

/* optional (calc_config.h: CALC_FN_TRIG, CALC_FN_LOG, CALC_FN_EXTRA) */
#define CALC_SIN    30
#define CALC_COS    31
#define CALC_TAN    32
#define CALC_ASIN   33
#define CALC_ACOS   34
#define CALC_ATAN   35
#define CALC_LN     36
#define CALC_LOG    37
#define CALC_EXPE   38 /* e^x */
#define CALC_TENX   39 /* 10^x */
#define CALC_E      40
#define CALC_EXPN   41 /* x10^n inside a number: 1.5E3 */
#define CALC_MOD    42
#define CALC_FACT   43 /* n! */
#define CALC_ABS    44
#define CALC_DEGRAD 45 /* degrees / radians for sin, cos, tan and their inverses */
#define CALC_SECOND 46 /* 2nd: the next key is its inverse: sin->asin, cos->acos, tan->atan,
                          ln->e^x, log->10^x, x^2->sqrt */

/* unit converter window: groups and units are CALC_UNITS in calc_config.h */
#define CALC_CONV_OPEN 47 /* open the window (the line, the picked result or the last result is the
                             starting value); pressed again it closes without taking anything.
                             The group and units of the last conversion are kept.
                             Inside it: UP/DOWN move between the group, the two values and the two
                             units. RIGHT on the group or a unit opens its drop-down list: UP/DOWN
                             scroll it (the unit the other line uses is shown but skipped), LEFT or
                             EXE take the entry in the centre, CALC_CONV_OPEN cancels. Digits . and
                             NEG type into the focused line, DEL/CLEAR edit it, EXE puts the number
                             into the calculator line, SEND types it into the computer. */
#define CALC_CONV_SWAP 48 /* swap the two lines (units and numbers) */
