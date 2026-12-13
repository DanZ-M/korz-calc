#include "calc_conv.h"

#include <math.h>
#include <string.h>

struct unit {
	const char *group, *name;
	double factor, offset; /* base = value * factor + offset */
};

#define CALC_UNIT(g, n, f, o) {g, n, f, o},
static const struct unit units[] = {CALC_UNITS};
#undef CALC_UNIT
#define NUNITS ((int)(sizeof(units) / sizeof(units[0])))

/* the units of one group are neighbours in the table */
static int group_first(int g)
{
	int seen = -1;

	for (int i = 0; i < NUNITS; i++) {
		if (i == 0 || strcmp(units[i].group, units[i - 1].group) != 0) {
			if (++seen == g) {
				return i;
			}
		}
	}
	return 0;
}

int cv_group_count(void)
{
	int n = 0;

	for (int i = 0; i < NUNITS; i++) {
		if (i == 0 || strcmp(units[i].group, units[i - 1].group) != 0) {
			n++;
		}
	}
	return n;
}

const char *cv_group_name(int g) { return units[group_first(g)].group; }

int cv_unit_count(int g)
{
	int s = group_first(g), n = 0;

	while (s + n < NUNITS && strcmp(units[s + n].group, units[s].group) == 0) {
		n++;
	}
	return n;
}

const char *cv_unit_name(int g, int u) { return units[group_first(g) + u].name; }

static const struct unit *unit_of(const struct calc_conv *v, int line)
{
	return &units[group_first(v->group) + v->unit[line]];
}

/* ---- text <-> number ---- */

bool cv_format(double x, char *out, size_t size)
{
	char buf[32];
	int n = 0;

	if (!isfinite(x)) {
		return false;
	}
	double a = fabs(x);

	if (a < 1e-12) {
		buf[n++] = '0';
	} else {
		int e = (int)floor(log10(a));
		bool neg = x < 0;

		if (e >= 10 || e < -6) { /* 1.23457E-7 */
			double m = a / pow(10, e);
			int64_t q = (int64_t)(m * 1000000 + 0.5);

			if (q >= 10000000) {
				q /= 10;
				e++;
			}
			if (neg) {
				buf[n++] = '-';
			}
			buf[n++] = '0' + (int)(q / 1000000);
			int64_t f = q % 1000000;

			if (f) {
				buf[n++] = '.';
				for (int64_t d = 100000; d >= 1 && f; d /= 10) {
					buf[n++] = '0' + (int)(f / d);
					f %= d;
				}
			}
			buf[n++] = 'E';
			if (e < 0) {
				buf[n++] = '-';
				e = -e;
			}
			if (e >= 100) {
				buf[n++] = '0' + e / 100;
			}
			if (e >= 10) {
				buf[n++] = '0' + (e / 10) % 10;
			}
			buf[n++] = '0' + e % 10;
		} else {
			int dec = 6 - e;

			if (dec < 0) {
				dec = 0;
			}
			int64_t p = 1;

			for (int i = 0; i < dec; i++) {
				p *= 10;
			}
			int64_t s = (int64_t)(a * (double)p + 0.5);
			int64_t ip = s / p, fp = s % p;

			if (neg && s != 0) {
				buf[n++] = '-';
			}
			char t[20];
			int k = 0;

			do {
				t[k++] = '0' + (int)(ip % 10);
				ip /= 10;
			} while (ip > 0);
			while (k > 0) {
				buf[n++] = t[--k];
			}
			if (dec > 0 && fp != 0) {
				buf[n++] = '.';
				for (int i = dec - 1; i >= 0; i--) {
					int64_t d = fp;

					for (int j = 0; j < i; j++) {
						d /= 10;
					}
					buf[n++] = '0' + (int)(d % 10);
				}
				while (buf[n - 1] == '0') {
					n--;
				}
			}
		}
	}
	buf[n] = '\0';
	if ((size_t)n + 1 > size) {
		return false;
	}
	memcpy(out, buf, n + 1);
	return true;
}

static double parse(const char *s)
{
	double v = 0, scale = 1;
	bool neg = false, frac = false;

	if (*s == '-') {
		neg = true;
		s++;
	}
	for (; *s; s++) {
		if (*s == '.') {
			frac = true;
		} else if (*s >= '0' && *s <= '9') {
			if (frac) {
				scale /= 10;
				v += (*s - '0') * scale;
			} else {
				v = v * 10 + (*s - '0');
			}
		} else if (*s == 'E') {
			int e = 0;
			bool en = false;

			for (s++; *s; s++) {
				if (*s == '-') {
					en = true;
				} else if (*s >= '0' && *s <= '9') {
					e = e * 10 + (*s - '0');
				}
			}
			v *= pow(10, en ? -e : e);
			break;
		}
	}
	return neg ? -v : v;
}

double cv_number(const struct calc_conv *v, int line) { return parse(v->txt[line]); }

/* the line `src` is the truth: the other one is computed from it */
static void recompute(struct calc_conv *v)
{
	int s = v->src, d = 1 - s;
	const struct unit *us = unit_of(v, s), *ud = unit_of(v, d);
	double base = cv_number(v, s) * us->factor + us->offset;
	double out = (base - ud->offset) / ud->factor;

	if (!cv_format(out, v->txt[d], CV_TXT)) {
		strcpy(v->txt[d], "ERR");
	}
	v->fresh[d] = true;
}

/* ---- window ---- */

void cv_open(struct calc_conv *v, bool has, double value)
{
	bool keep = v->inited;
	uint8_t g = v->group, u0 = v->unit[0], u1 = v->unit[1];

	memset(v, 0, sizeof(*v));
	v->open = true;
	v->focus = CVF_VAL0;
	v->inited = true;
	if (keep && g < cv_group_count() && u0 < cv_unit_count(g) && u1 < cv_unit_count(g)) {
		v->group = g; /* the group and units of the last conversion */
		v->unit[0] = u0;
		v->unit[1] = u1;
	} else {
		v->unit[1] = cv_unit_count(0) > 1 ? 1 : 0;
	}
	if (!has || !cv_format(value, v->txt[0], CV_TXT)) {
		strcpy(v->txt[0], "1");
	}
	v->fresh[0] = true;
	recompute(v);
}

void cv_close(struct calc_conv *v) { v->open = false; v->list = false; }

/* the line a key on the focused item belongs to; the group belongs to the line last edited */
static int line_of(const struct calc_conv *v)
{
	switch (v->focus) {
	case CVF_VAL0: case CVF_UNIT0: return 0;
	case CVF_VAL1: case CVF_UNIT1: return 1;
	default: return v->src;
	}
}

bool cv_digit(struct calc_conv *v, char ch)
{
	if (v->list) {
		return false;
	}
	int l = line_of(v);
	char *t = v->txt[l];
	size_t n = strlen(t);

	v->src = l;
	if (v->fresh[l]) {
		t[0] = '\0';
		n = 0;
		v->fresh[l] = false;
	}
	if (ch == '.') {
		if (strchr(t, '.')) {
			return false;
		}
		if (n == 0 || (n == 1 && t[0] == '-')) {
			if (n + 2 >= CV_TXT) {
				return false;
			}
			t[n++] = '0';
		}
	} else if (n == 1 && t[0] == '0') {
		n = 0; /* no leading zeros */
	} else if (n == 2 && t[0] == '-' && t[1] == '0') {
		n = 1;
	}
	if (n + 2 > CV_TXT) {
		return false;
	}
	t[n] = ch;
	t[n + 1] = '\0';
	recompute(v);
	return true;
}

void cv_neg(struct calc_conv *v)
{
	if (v->list) {
		return;
	}
	int l = line_of(v);
	char *t = v->txt[l];

	v->src = l;
	v->fresh[l] = false;
	if (t[0] == '-') {
		memmove(t, t + 1, strlen(t));
	} else if (strlen(t) + 2 <= CV_TXT && strcmp(t, "0") != 0) {
		memmove(t + 1, t, strlen(t) + 1);
		t[0] = '-';
	}
	recompute(v);
}

void cv_delete(struct calc_conv *v)
{
	if (v->list) {
		return;
	}
	int l = line_of(v);
	char *t = v->txt[l];
	size_t n = strlen(t);

	v->src = l;
	if (v->fresh[l]) {
		cv_clear(v);
		return;
	}
	if (n > 0) {
		t[n - 1] = '\0';
	}
	if (t[0] == '\0' || strcmp(t, "-") == 0) {
		strcpy(t, "0");
		v->fresh[l] = true;
	}
	recompute(v);
}

void cv_clear(struct calc_conv *v)
{
	if (v->list) {
		return;
	}
	int l = line_of(v);

	v->src = l;
	strcpy(v->txt[l], "0");
	v->fresh[l] = true;
	recompute(v);
}

/* moving onto a line makes it the source, so the other follows what you see */
static void focus_to(struct calc_conv *v, int f)
{
	v->focus = f;
	if (f != CVF_GROUP) {
		int l = line_of(v);

		if (v->src != l) {
			v->src = l;
			recompute(v);
		}
	}
}

/* ---- drop-down list ---- */

int cv_list_count(const struct calc_conv *v)
{
	return v->focus == CVF_GROUP ? cv_group_count() : cv_unit_count(v->group);
}

const char *cv_list_name(const struct calc_conv *v, int i)
{
	return v->focus == CVF_GROUP ? cv_group_name(i) : cv_unit_name(v->group, i);
}

bool cv_list_blocked(const struct calc_conv *v, int i)
{
	if (v->focus == CVF_GROUP || cv_unit_count(v->group) < 2) {
		return false;
	}
	return i == v->unit[1 - line_of(v)];
}

bool cv_list_open(const struct calc_conv *v) { return v->list; }

void cv_right(struct calc_conv *v)
{
	if (v->list || (v->focus != CVF_GROUP && v->focus != CVF_UNIT0 && v->focus != CVF_UNIT1)) {
		return;
	}
	v->list = true;
	v->list_i = v->focus == CVF_GROUP ? v->group : v->unit[line_of(v)];
}

void cv_list_cancel(struct calc_conv *v) { v->list = false; }

void cv_left(struct calc_conv *v)
{
	if (!v->list) {
		return;
	}
	v->list = false;
	if (v->focus == CVF_GROUP) {
		if (v->list_i != v->group) {
			v->group = v->list_i;
			v->unit[0] = 0;
			v->unit[1] = cv_unit_count(v->group) > 1 ? 1 : 0;
			recompute(v);
		}
	} else {
		int l = line_of(v);

		v->unit[l] = v->list_i;
		v->src = l; /* the number you see stays, the other line follows the new unit */
		recompute(v);
	}
}

static void list_step(struct calc_conv *v, int dir)
{
	int n = cv_list_count(v);

	for (int i = v->list_i + dir; i >= 0 && i < n; i += dir) {
		if (!cv_list_blocked(v, i)) {
			v->list_i = i; /* the unit the other line uses is skipped */
			return;
		}
	}
}

void cv_up(struct calc_conv *v)
{
	if (v->list) {
		list_step(v, -1);
	} else if (v->focus > 0) {
		focus_to(v, v->focus - 1);
	}
}

void cv_down(struct calc_conv *v)
{
	if (v->list) {
		list_step(v, 1);
	} else if (v->focus + 1 < CVF_COUNT) {
		focus_to(v, v->focus + 1);
	}
}

void cv_swap(struct calc_conv *v)
{
	if (v->list) {
		return;
	}
	char t[CV_TXT];
	uint8_t u = v->unit[0];
	bool f = v->fresh[0];

	memcpy(t, v->txt[0], CV_TXT);
	memcpy(v->txt[0], v->txt[1], CV_TXT);
	memcpy(v->txt[1], t, CV_TXT);
	v->unit[0] = v->unit[1];
	v->unit[1] = u;
	v->fresh[0] = v->fresh[1];
	v->fresh[1] = f;
	v->src = 1 - v->src;
}

int cv_result_line(const struct calc_conv *v)
{
	return v->focus == CVF_GROUP ? 1 : line_of(v);
}
