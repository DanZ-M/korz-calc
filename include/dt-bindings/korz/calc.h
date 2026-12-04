/* korz-calc: commands for &calc */
#pragma once

#define CALC_MODE  0 /* calculator mode on/off */
#define CALC_SEND  1 /* type the result into the computer (then the suffix, Tab by default) */
#define CALC_PASS  2 /* caliper readings: to the computer / into the calculator (toggle) */
#define CALC_MS    3 /* memory store: M = the number shown */
#define CALC_MR    4 /* memory recall: M becomes the number being typed */
#define CALC_MSC   5 /* M = the last caliper reading */
#define CALC_CR    6 /* the last caliper reading becomes the number being typed */
#define CALC_CLEAR 7 /* clear entry; pressed again: clear all (M and the reading stay) */
#define CALC_ON    8
#define CALC_OFF   9
