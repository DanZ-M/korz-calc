/* korz-calc core: see calc_core.h */
#include "calc_core.h"

#include <math.h>
#include <string.h>

#define MAX_NUM 12 /* characters in one typed number */
#define PI_    3.14159265358979323846
#define E_     2.71828182845904523536

static bool is_num(uint8_t t) { return (t >= '0' && t <= '9') || t == '.'; }

static bool is_func(uint8_t t) { return t == CT_SQRT || (t >= CT_ABS && t <= CT_TENX); }

static bool allowed(uint8_t t)
{
	switch (t) {
	case CT_SIN: case CT_COS: case CT_TAN: case CT_ASIN: case CT_ACOS: case CT_ATAN:
		return CALC_FN_TRIG;
	case CT_LN: case CT_LOG: case CT_EXPE: case CT_TENX: case CT_E:
		return CALC_FN_LOG;
	case CT_EXPN: case CT_MOD: case CT_FACT: case CT_ABS:
		return CALC_FN_EXTRA;
	default:
		return true;
	}
}

void cc_init(struct calc_core *c)
{
	memset(c, 0, sizeof(*c));
	c->insert = CALC_INSERT_DEFAULT;
	c->deg = CALC_DEG_DEFAULT;
	c->sel = -1;
}

/* ---- editing ---- */

static void leave(struct calc_core *c)
{
	c->sel = -1;
	c->err = 0;
	c->second = false;
}

static bool room(const struct calc_core *c, int k) { return c->n + k <= CALC_EDIT_MAX; }

static void ins_at(struct calc_core *c, uint8_t t, bool overwrite)
{
	if (overwrite && c->cur < c->n) {
		c->tok[c->cur++] = t;
		return;
	}
	memmove(&c->tok[c->cur + 1], &c->tok[c->cur], c->n - c->cur);
	c->tok[c->cur++] = t;
	c->n++;
}

static void run_bounds(const struct calc_core *c, int *s, int *e)
{
	*s = c->cur;
	while (*s > 0 && is_num(c->tok[*s - 1])) {
		(*s)--;
	}
	*e = c->cur;
	while (*e < c->n && is_num(c->tok[*e])) {
		(*e)++;
	}
}

static bool binary(uint8_t t)
{
	return t == '+' || t == '-' || t == '*' || t == '/' || t == '^' || t == CT_MOD ||
	       t == CT_SQ || t == CT_INV || t == CT_PCT || t == CT_FACT;
}

bool cc_put(struct calc_core *c, uint8_t t)
{
	if (!allowed(t)) {
		return false;
	}
	leave(c);
	/* an operator on an empty line works on the last result: "+ 5" is "Ans + 5" */
	if (c->n == 0 && c->has_ans && binary(t)) {
		ins_at(c, CT_ANS, false);
	}
	bool ow = !c->insert;

	if (is_num(t)) {
		int s, e;

		run_bounds(c, &s, &e);
		if (e - s >= MAX_NUM) {
			return false;
		}
		if (t == '.') {
			for (int i = s; i < e; i++) {
				if (c->tok[i] == '.') {
					return false;
				}
			}
			if (c->cur == s) { /* ".5" is typed as "0.5" */
				if (!room(c, 2)) {
					return false;
				}
				ins_at(c, '0', false);
				ins_at(c, '.', false);
				return true;
			}
		} else if (e - s == 1 && c->tok[s] == '0' && c->cur == e) {
			c->tok[s] = t; /* no leading zero: 0 then 7 is 7 */
			return true;
		}
		ow = ow && !(t == '.');
	}
	if (!room(c, 1) && !(ow && c->cur < c->n)) {
		return false;
	}
	ins_at(c, t, ow);
	return true;
}

bool cc_put_number(struct calc_core *c, const char *text)
{
	uint8_t t[24];
	int k = 0;

	leave(c);
	for (; *text && k < (int)sizeof(t); text++) {
		if (is_num(*text)) {
			t[k++] = *text;
		} else if (*text == 'E') {
			t[k++] = CT_EXPN;
		} else if (*text == '-') {
			t[k] = k == 0 ? CT_NEG : '-';
			k++;
		}
	}
	int s, e;

	run_bounds(c, &s, &e);
	if (c->n - (e - s) + k > CALC_EDIT_MAX) {
		return false;
	}
	memmove(&c->tok[s + k], &c->tok[e], c->n - e);
	memcpy(&c->tok[s], t, k);
	c->n = c->n - (e - s) + k;
	c->cur = s + k;
	return true;
}

void cc_left(struct calc_core *c)
{
	leave(c);
	if (c->cur > 0) {
		c->cur--;
	} else if (CALC_WRAP_CURSOR) {
		c->cur = c->n;
	}
}

void cc_right(struct calc_core *c)
{
	leave(c);
	if (c->cur < c->n) {
		c->cur++;
	} else if (CALC_WRAP_CURSOR) {
		c->cur = 0;
	}
}

void cc_home(struct calc_core *c) { leave(c); c->cur = 0; }
void cc_end(struct calc_core *c) { leave(c); c->cur = c->n; }

void cc_delete(struct calc_core *c)
{
	bool was_browsing = c->sel >= 0;

	leave(c);
	if (was_browsing || c->cur == 0) {
		return;
	}
	memmove(&c->tok[c->cur - 1], &c->tok[c->cur], c->n - c->cur);
	c->cur--;
	c->n--;
}

bool cc_clear(struct calc_core *c)
{
	bool browsing = c->sel >= 0;

	if (browsing || c->n > 0 || c->err) {
		leave(c);
		if (!browsing) {
			c->n = c->cur = 0;
		}
		return false;
	}
	c->hn = 0; /* an empty line: clear the history and Ans */
	c->has_ans = false;
	c->ans = 0;
	return true;
}

void cc_up(struct calc_core *c)
{
	c->err = 0;
	if (c->hn == 0) {
		return;
	}
	if (c->sel < 0) {
		c->sel = 0;
	} else if (c->sel < (int)c->hn - 1) {
		c->sel++;
	}
}

void cc_down(struct calc_core *c)
{
	c->err = 0;
	if (c->sel >= 0) {
		c->sel--;
	}
}

void cc_toggle_insert(struct calc_core *c) { c->insert = !c->insert; }
void cc_toggle_deg(struct calc_core *c) { c->deg = !c->deg; }

/* ---- numbers <-> text (no printf floating point needed) ---- */

double cc_parse(const char *s)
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
		}
	}
	return neg ? -v : v;
}

/* 6 significant digits with an exponent: 1.2346E-5, 3E12 */
static bool format_sci(double v, char *out, size_t size)
{
	bool neg = v < 0;
	double a = neg ? -v : v;
	int e = 0;

	while (a >= 10) {
		a /= 10;
		e++;
	}
	while (a < 1) {
		a *= 10;
		e--;
	}
	int64_t m = (int64_t)(a * 100000 + 0.5);

	if (m >= 1000000) {
		m /= 10;
		e++;
	}
	char buf[32];
	int n = 0;

	if (neg) {
		buf[n++] = '-';
	}
	buf[n++] = '0' + m / 100000;
	int64_t f = m % 100000;

	if (f) {
		buf[n++] = '.';
		for (int64_t d = 10000; d >= 1 && f; d /= 10) {
			buf[n++] = '0' + f / d;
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
	buf[n] = '\0';
	if ((size_t)n + 1 > size) {
		return false;
	}
	memcpy(out, buf, n + 1);
	return true;
}

bool cc_format(double v, char *out, size_t size)
{
	int64_t p = 1;

	for (int i = 0; i < CALC_DECIMALS; i++) {
		p *= 10;
	}
	if (!isfinite(v)) {
		return false;
	}
	double a = v < 0 ? -v : v;

	if (a != 0 && (a >= 1e10 || a * (double)p < 0.5)) {
		return format_sci(v, out, size);
	}
	bool neg = v < 0;
	int64_t scaled = (int64_t)(a * (double)p + 0.5);
	int64_t ip = scaled / p, fp = scaled % p;
	char buf[32];
	int n = 0;

	if (neg && scaled != 0) {
		buf[n++] = '-';
	}
	char tmp[20];
	int t = 0;

	do {
		tmp[t++] = '0' + (ip % 10);
		ip /= 10;
	} while (ip > 0);
	while (t > 0) {
		buf[n++] = tmp[--t];
	}
	if (CALC_DECIMALS > 0) {
		buf[n++] = '.';
		for (int i = CALC_DECIMALS - 1; i >= 0; i--) {
			int64_t d = fp;

			for (int k = 0; k < i; k++) {
				d /= 10;
			}
			buf[n++] = '0' + (d % 10);
		}
		if (CALC_TRIM_ZEROS) {
			while (buf[n - 1] == '0') {
				n--;
			}
			if (buf[n - 1] == '.') {
				n--;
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

/* ---- the line as text ---- */

static const char *tok_text(uint8_t t, char *tmp)
{
	switch (t) {
	case CT_NEG: return "-";
	case CT_PI: return "pi";
	case CT_E: return "e";
	case CT_ANS: return "Ans";
	case CT_SQ: return "^2";
	case CT_INV: return "^-1";
	case CT_PCT: return "%";
	case CT_FACT: return "!";
	case CT_EXPN: return "E";
	case CT_MOD: return " mod ";
	case CT_SQRT: return "sqrt(";
	case CT_ABS: return "abs(";
	case CT_SIN: return "sin(";
	case CT_COS: return "cos(";
	case CT_TAN: return "tan(";
	case CT_ASIN: return "asin(";
	case CT_ACOS: return "acos(";
	case CT_ATAN: return "atan(";
	case CT_LN: return "ln(";
	case CT_LOG: return "log(";
	case CT_EXPE: return "e^(";
	case CT_TENX: return "10^(";
	default:
		tmp[0] = (char)t;
		tmp[1] = '\0';
		return tmp;
	}
}

int cc_expand(const uint8_t *tok, uint8_t n, int cursor, char *out, size_t size, int *col)
{
	size_t len = 0;
	char tmp[2];

	if (col) {
		*col = 0;
	}
	for (int i = 0; i <= n; i++) {
		if (i == cursor && col) {
			*col = (int)len;
		}
		if (i == n) {
			break;
		}
		for (const char *s = tok_text(tok[i], tmp); *s && len + 1 < size; s++) {
			out[len++] = *s;
		}
	}
	if (size) {
		out[len] = '\0';
	}
	return (int)len;
}

/* ---- evaluation ---- */

struct pr {
	const struct calc_core *c;
	const uint8_t *t;
	int n, p;
	int err;
};

static double p_expr(struct pr *P);

static void fail(struct pr *P, int e)
{
	if (!P->err) {
		P->err = e;
	}
}

static bool at(const struct pr *P, uint8_t t) { return P->p < P->n && P->t[P->p] == t; }

static bool starts_primary(const struct pr *P)
{
	if (P->p >= P->n) {
		return false;
	}
	uint8_t t = P->t[P->p];

	return is_num(t) || t == '(' || t == CT_PI || t == CT_E || t == CT_ANS || is_func(t);
}

static double p_number(struct pr *P)
{
	char buf[24];
	int k = 0, dots = 0;
	double v;

	while (P->p < P->n && is_num(P->t[P->p])) {
		if (P->t[P->p] == '.') {
			dots++;
		}
		if (k < (int)sizeof(buf) - 1) {
			buf[k++] = (char)P->t[P->p];
		}
		P->p++;
	}
	buf[k] = '\0';
	if (dots > 1 || (k == 1 && buf[0] == '.')) {
		fail(P, CALC_ERR_SYNTAX);
		return 0;
	}
	v = cc_parse(buf);
	if (CALC_FN_EXTRA && at(P, CT_EXPN)) {
		bool neg = false;
		int e = 0, digits = 0;

		P->p++;
		if (at(P, '-') || at(P, CT_NEG)) {
			neg = true;
			P->p++;
		}
		while (P->p < P->n && P->t[P->p] >= '0' && P->t[P->p] <= '9') {
			if (e < 1000) {
				e = e * 10 + (P->t[P->p] - '0');
			}
			digits++;
			P->p++;
		}
		if (!digits) {
			fail(P, CALC_ERR_SYNTAX);
			return 0;
		}
		v *= pow(10, neg ? -e : e);
	}
	return v;
}

static double to_rad(const struct pr *P, double x) { return P->c->deg ? x * (PI_ / 180) : x; }
static double from_rad(const struct pr *P, double x) { return P->c->deg ? x * (180 / PI_) : x; }

static double p_func(struct pr *P, uint8_t f)
{
	double x = p_expr(P), r = 0;

	if (at(P, ')')) {
		P->p++;
	}
	switch (f) {
	case CT_SQRT:
		if (x < 0) { fail(P, CALC_ERR_MATH); return 0; }
		return sqrt(x);
	case CT_ABS: return fabs(x);
	case CT_SIN: case CT_COS: case CT_TAN:
		if (f == CT_TAN && P->c->deg && fmod(fabs(x) - 90, 180) == 0) {
			fail(P, CALC_ERR_MATH);
			return 0;
		}
		r = f == CT_SIN ? sin(to_rad(P, x)) : f == CT_COS ? cos(to_rad(P, x)) : tan(to_rad(P, x));
		return fabs(r) < 1e-12 ? 0 : r;
	case CT_ASIN: case CT_ACOS:
		if (x > 1 || x < -1) { fail(P, CALC_ERR_MATH); return 0; }
		return from_rad(P, f == CT_ASIN ? asin(x) : acos(x));
	case CT_ATAN: return from_rad(P, atan(x));
	case CT_LN: case CT_LOG:
		if (x <= 0) { fail(P, CALC_ERR_MATH); return 0; }
		return f == CT_LN ? log(x) : log10(x);
	case CT_EXPE: return exp(x);
	case CT_TENX: return pow(10, x);
	}
	fail(P, CALC_ERR_SYNTAX);
	return 0;
}

static double p_primary(struct pr *P)
{
	if (P->p >= P->n) {
		fail(P, CALC_ERR_SYNTAX);
		return 0;
	}
	uint8_t t = P->t[P->p];

	if (is_num(t)) {
		return p_number(P);
	}
	P->p++;
	if (t == '(') {
		double v = p_expr(P);

		if (at(P, ')')) {
			P->p++;
		}
		return v;
	}
	if (t == CT_PI) { return PI_; }
	if (t == CT_E) { return E_; }
	if (t == CT_ANS) { return P->c->has_ans ? P->c->ans : 0; }
	if (is_func(t)) { return p_func(P, t); }
	fail(P, CALC_ERR_SYNTAX);
	return 0;
}

static double p_post(struct pr *P)
{
	double v = p_primary(P);

	for (;;) {
		if (at(P, CT_SQ)) {
			P->p++;
			v *= v;
		} else if (at(P, CT_INV)) {
			P->p++;
			if (v == 0) { fail(P, CALC_ERR_MATH); return 0; }
			v = 1 / v;
		} else if (at(P, CT_PCT)) {
			P->p++;
			v /= 100;
		} else if (CALC_FN_EXTRA && at(P, CT_FACT)) {
			P->p++;
			if (v < 0 || v > 170 || v != floor(v)) { fail(P, CALC_ERR_MATH); return 0; }
			double f = 1;

			for (int i = 2; i <= (int)v; i++) {
				f *= i;
			}
			v = f;
		} else {
			return v;
		}
	}
}

static double p_unary(struct pr *P);

static double p_power(struct pr *P)
{
	double b = p_post(P);

	if (at(P, '^')) {
		P->p++;
		double e;

		if (at(P, '-') || at(P, CT_NEG)) { /* 2^-3 */
			P->p++;
			e = -p_unary(P);
		} else {
			e = p_unary(P);
		}
		if ((b < 0 && e != floor(e)) || (b == 0 && e < 0)) {
			fail(P, CALC_ERR_MATH);
			return 0;
		}
		b = pow(b, e);
		if (!isfinite(b)) {
			fail(P, CALC_ERR_MATH);
			return 0;
		}
	}
	return b;
}

static double p_unary(struct pr *P)
{
	if (at(P, '-') || at(P, CT_NEG)) {
		P->p++;
		return -p_unary(P);
	}
	if (at(P, '+')) {
		P->p++;
		return p_unary(P);
	}
	return p_power(P);
}

static double p_term(struct pr *P)
{
	double v = p_unary(P);

	while (!P->err) {
		if (at(P, '*')) {
			P->p++;
			v *= p_unary(P);
		} else if (at(P, '/') || (CALC_FN_EXTRA && at(P, CT_MOD))) {
			bool mod = P->t[P->p] == CT_MOD;

			P->p++;
			double d = p_unary(P);

			if (d == 0) { fail(P, CALC_ERR_MATH); return 0; }
			v = mod ? fmod(v, d) : v / d;
		} else if (starts_primary(P)) {
			v *= p_unary(P); /* 2pi, 3(4+1): implied multiplication */
		} else {
			break;
		}
	}
	return v;
}

static double p_expr(struct pr *P)
{
	double v = p_term(P);

	while (!P->err) {
		if (at(P, '+')) {
			P->p++;
			v += p_term(P);
		} else if (at(P, '-')) {
			P->p++;
			v -= p_term(P);
		} else {
			break;
		}
	}
	return v;
}

static int evaluate(const struct calc_core *c, const uint8_t *tok, int n, double *out)
{
	struct pr P = {.c = c, .t = tok, .n = n};
	double v = p_expr(&P);

	if (!P.err && P.p < n) {
		P.err = CALC_ERR_SYNTAX; /* a ')' with nothing open, ... */
	}
	if (!P.err && !isfinite(v)) {
		P.err = CALC_ERR_MATH;
	}
	if (!P.err) {
		*out = fabs(v) < 1e-12 ? 0 : v; /* 0.1+0.2-0.3 is 0, not 5.5E-17 */
	}
	return P.err;
}

static void push(struct calc_core *c, const uint8_t *tok, int n, double v)
{
	memmove(&c->hist[1], &c->hist[0], sizeof(c->hist[0]) * (CALC_HISTORY - 1));
	memcpy(c->hist[0].tok, tok, n);
	c->hist[0].n = n;
	c->hist[0].value = v;
	if (c->hn < CALC_HISTORY) {
		c->hn++;
	}
	c->ans = v;
	c->has_ans = true;
}

bool cc_exe(struct calc_core *c)
{
	c->second = false;
	if (c->sel >= 0) { /* a picked history line: replay it into the line to edit */
		const struct calc_hist *h = &c->hist[c->sel];

		memcpy(c->tok, h->tok, h->n);
		c->n = c->cur = h->n;
		c->sel = -1;
		c->err = 0;
		return true;
	}
	if (c->n == 0) {
		return false;
	}
	double v;
	int e = evaluate(c, c->tok, c->n, &v);

	c->err = e;
	if (e) {
		return false;
	}
	push(c, c->tok, c->n, v);
	c->n = c->cur = 0;
	return true;
}

bool cc_value(const struct calc_core *c, double *v)
{
	if (c->sel >= 0) {
		*v = c->hist[c->sel].value;
		return true;
	}
	if (c->has_ans) {
		*v = c->ans;
		return true;
	}
	return false;
}

/* ---- converters ---- */

struct conv {
	const char *from, *to;
	double factor, offset;
};

#define CALC_CONV(a, b, f, o) {a, b, f, o},
static const struct conv convs[] = {CALC_CONVERSIONS};
#undef CALC_CONV

int cc_conv_count(void) { return (int)(sizeof(convs) / sizeof(convs[0])); }

void cc_conv_label(const struct calc_core *c, int index, bool reverse, char *out, size_t size)
{
	if (index < 0) {
		index = c->conv;
		reverse = c->conv_rev;
	}
	if (index >= cc_conv_count()) {
		out[0] = '\0';
		return;
	}
	const struct conv *k = &convs[index];
	size_t a = strlen(reverse ? k->to : k->from), b = strlen(reverse ? k->from : k->to);

	if (a + b + 2 > size) {
		out[0] = '\0';
		return;
	}
	memcpy(out, reverse ? k->to : k->from, a);
	out[a] = '>';
	memcpy(out + a + 1, reverse ? k->from : k->to, b + 1);
}

void cc_conv_next(struct calc_core *c)
{
	c->err = 0;
	c->conv = (c->conv + 1) % cc_conv_count();
}

void cc_conv_rev(struct calc_core *c)
{
	c->err = 0;
	c->conv_rev = !c->conv_rev;
}

bool cc_convert(struct calc_core *c, int index, bool reverse)
{
	double v;
	char s[24];

	if (index < 0) {
		index = c->conv;
		reverse = c->conv_rev;
	} else {
		c->conv = index;
		c->conv_rev = reverse;
	}
	if (index >= cc_conv_count()) {
		return false;
	}
	if (c->sel < 0 && c->n > 0) { /* the line: evaluate it first */
		if (evaluate(c, c->tok, c->n, &v)) {
			c->err = CALC_ERR_SYNTAX;
			return false;
		}
	} else if (!cc_value(c, &v)) {
		return false;
	}
	const struct conv *k = &convs[index];

	v = reverse ? (v - k->offset) / k->factor : v * k->factor + k->offset;
	if (!isfinite(v) || !cc_format(v, s, sizeof(s))) {
		c->err = CALC_ERR_MATH;
		return false;
	}
	c->sel = -1;
	c->n = c->cur = 0; /* the converted number replaces the line */
	return cc_put_number(c, s);
}
