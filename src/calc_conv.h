/* korz-calc unit converter window: groups of units, two editable lines. Plain C, no Zephyr, so it
 * is tested on the computer (tests/test_calc_core.c). The groups and units are CALC_UNITS in
 * calc_config.h. */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "calc_defaults.h"

#define CV_TXT 16

/* what the up/down keys move between */
enum cv_focus { CVF_GROUP, CVF_VAL0, CVF_UNIT0, CVF_VAL1, CVF_UNIT1, CVF_COUNT };

struct calc_conv {
	bool open;
	uint8_t group;
	uint8_t unit[2];     /* unit of the upper and the lower line, index inside the group */
	uint8_t focus;       /* enum cv_focus */
	uint8_t src;         /* the line last edited: the other line is computed from it */
	bool fresh[2];       /* the line holds a computed value: the next digit replaces it */
	char txt[2][CV_TXT];
};

int cv_group_count(void);
const char *cv_group_name(int group);
int cv_unit_count(int group);
const char *cv_unit_name(int group, int unit);

/* open with a starting value (has = false: 1), the upper line is the source */
void cv_open(struct calc_conv *v, bool has, double value);
void cv_close(struct calc_conv *v);

bool cv_digit(struct calc_conv *v, char ch);  /* 0-9 . on the focused line */
void cv_neg(struct calc_conv *v);
void cv_delete(struct calc_conv *v);
void cv_clear(struct calc_conv *v);           /* the focused line to 0 */
void cv_up(struct calc_conv *v);
void cv_down(struct calc_conv *v);
void cv_left(struct calc_conv *v);            /* on the group or a unit: the previous one */
void cv_right(struct calc_conv *v);
void cv_swap(struct calc_conv *v);            /* the two lines trade places */

/* the number of line 0 or 1 */
double cv_number(const struct calc_conv *v, int line);
/* the line to hand over: the focused one, the lower one when the group is focused */
int cv_result_line(const struct calc_conv *v);

/* 7 significant digits, no trailing zeros, an exponent below 1E-6 or from 1E10 */
bool cv_format(double x, char *out, size_t size);
