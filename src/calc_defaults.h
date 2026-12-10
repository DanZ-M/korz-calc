/* korz-calc: every setting with its default. config/calc_config.h (if it exists) is read first,
 * so a setting written there wins; this file only fills in what is missing.
 * Shared by the calculator core (host tests) and the Zephyr glue, so each default lives once. */
#pragma once

#define CALC_NONE 0

#if defined(__has_include)
#if __has_include("calc_config.h")
#include "calc_config.h"
#endif
#endif

/* ---- sending the result ---- */
#ifndef CALC_SEND_SUFFIX
#define CALC_SEND_SUFFIX TAB
#endif
#ifndef CALC_DECIMALS
#define CALC_DECIMALS 3
#endif
#ifndef CALC_TRIM_ZEROS
#define CALC_TRIM_ZEROS 1
#endif
#ifndef CALC_DECIMAL_KEY
#define CALC_DECIMAL_KEY DOT
#endif
#ifndef CALC_KEY_MS
#define CALC_KEY_MS 10
#endif
#ifndef CALC_CLEAR_AFTER_SEND
#define CALC_CLEAR_AFTER_SEND 1
#endif
#ifndef CALC_EXIT_AFTER_SEND
#define CALC_EXIT_AFTER_SEND 0
#endif

/* ---- caliper ---- */
#ifndef CALC_PASS_AT_START
#define CALC_PASS_AT_START 0
#endif

/* ---- memory of the calculation ---- */
#ifndef CALC_KEEP_STATE
#define CALC_KEEP_STATE 1
#endif

/* ---- following a layer ---- */
#ifndef CALC_LAYER
#define CALC_LAYER -1
#endif
#ifndef CALC_OFF_WITH_LAYER
#define CALC_OFF_WITH_LAYER 1
#endif
#ifndef CALC_ON_WITH_LAYER
#define CALC_ON_WITH_LAYER 0
#endif

/* ---- editing and history ---- */
#ifndef CALC_HISTORY
#define CALC_HISTORY 10
#endif
#ifndef CALC_EDIT_MAX
#define CALC_EDIT_MAX 64
#endif
#ifndef CALC_INSERT_DEFAULT
#define CALC_INSERT_DEFAULT 1
#endif
#ifndef CALC_WRAP_CURSOR
#define CALC_WRAP_CURSOR 1
#endif

/* ---- functions (0 = the key does nothing and the maths is not built into the firmware) ---- */
#ifndef CALC_DEG_DEFAULT
#define CALC_DEG_DEFAULT 1
#endif
#ifndef CALC_FN_TRIG
#define CALC_FN_TRIG 0
#endif
#ifndef CALC_FN_LOG
#define CALC_FN_LOG 0
#endif
#ifndef CALC_FN_EXTRA
#define CALC_FN_EXTRA 0
#endif

/* ---- converters: CALC_CONV("from", "to", factor, offset): to = from * factor + offset ----
 * One line per pair, in the order of the &calc CALC_CONV(n) keys (n counts from 0). The same pair
 * works in both directions (&calc CALC_CONV_REV). Names: at most 4 characters. */
#ifndef CALC_CONVERSIONS
#define CALC_CONVERSIONS \
	CALC_CONV("in",  "mm",  25.4,         0)  \
	CALC_CONV("ft",  "m",   0.3048,       0)  \
	CALC_CONV("cm3", "L",   0.001,        0)  \
	CALC_CONV("kg",  "lb",  2.2046226218, 0)  \
	CALC_CONV("C",   "F",   1.8,          32) \
	CALC_CONV("bar", "psi", 14.5037738,   0)
#endif

#if CALC_DECIMALS < 0 || CALC_DECIMALS > 6
#error "calc_config.h: CALC_DECIMALS must be 0..6"
#endif
#if CALC_HISTORY < 1 || CALC_HISTORY > 20
#error "calc_config.h: CALC_HISTORY must be 1..20"
#endif
#if CALC_EDIT_MAX < 16 || CALC_EDIT_MAX > 120
#error "calc_config.h: CALC_EDIT_MAX must be 16..120"
#endif
