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

/* ---- unit converter window: CALC_UNIT("group", "unit", factor, offset), see calc_config.h ---- */
#ifndef CALC_UNITS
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
