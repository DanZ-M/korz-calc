/* korz-calc core: the editor, the expression evaluator and the history. Plain C, no Zephyr,
 * so it is tested on the computer (tests/test_calc_core.c). */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "calc_defaults.h"

/* the edit line holds one byte per key press ("tokens"): digits and + - * / ^ ( ) are their
 * ASCII character, the rest are these codes. The cursor moves over a whole token. */
enum {
	CT_NEG = 0x80, /* unary minus, the (-) key */
	CT_PI, CT_E, CT_ANS,
	CT_SQ, CT_INV, CT_PCT, CT_FACT, /* after a number: x^2, x^-1, %, ! */
	CT_EXPN,                        /* x10^n inside a number: 1.5E3 */
	CT_MOD,
	CT_SQRT = 0x90, CT_ABS,
	CT_SIN, CT_COS, CT_TAN, CT_ASIN, CT_ACOS, CT_ATAN,
	CT_LN, CT_LOG, CT_EXPE, CT_TENX, /* these include their opening bracket */
};

#define CALC_ERR_SYNTAX 1
#define CALC_ERR_MATH   2

struct calc_hist {
	uint8_t tok[CALC_EDIT_MAX];
	uint8_t n;
	double value;
};

struct calc_core {
	uint8_t tok[CALC_EDIT_MAX]; /* the line being edited */
	uint8_t n, cur;
	bool insert, deg, second;
	uint8_t err;   /* CALC_ERR_* of the last evaluation, cleared by the next key */
	bool has_ans;
	double ans;
	struct calc_hist hist[CALC_HISTORY]; /* [0] = newest */
	uint8_t hn;
	int8_t sel;    /* history line picked with up/down, -1 = editing the line */
	int8_t conv;   /* the converter pair shown/used by CONV_NEXT, 0.. */
	bool conv_rev; /* converting to -> from */
};

void cc_init(struct calc_core *c);

/* editing: false = refused (full, disabled function, not allowed here) */
bool cc_put(struct calc_core *c, uint8_t token);
bool cc_put_number(struct calc_core *c, const char *text); /* replaces the number at the cursor */
void cc_left(struct calc_core *c);
void cc_right(struct calc_core *c);
void cc_home(struct calc_core *c);
void cc_end(struct calc_core *c);
void cc_delete(struct calc_core *c);        /* the token before the cursor */
bool cc_clear(struct calc_core *c);         /* empties the line; on an empty line empties the history */
void cc_up(struct calc_core *c);
void cc_down(struct calc_core *c);
void cc_toggle_insert(struct calc_core *c);
void cc_toggle_deg(struct calc_core *c);
bool cc_exe(struct calc_core *c);           /* evaluate the line into the history (or replay a picked line) */
bool cc_value(const struct calc_core *c, double *v); /* the picked result, else the last result */

/* converters (CALC_CONVERSIONS): the value (picked result, else the line, else the last result)
 * is converted with pair `index` and put into the line as a number. index < 0 = the selected pair. */
int cc_conv_count(void);
bool cc_convert(struct calc_core *c, int index, bool reverse);
void cc_conv_next(struct calc_core *c);
void cc_conv_rev(struct calc_core *c);
void cc_conv_label(const struct calc_core *c, int index, bool reverse, char *out, size_t size);

/* text */
int cc_expand(const uint8_t *tok, uint8_t n, int cursor, char *out, size_t size, int *col);
bool cc_format(double v, char *out, size_t size);
double cc_parse(const char *s);
