/* host test: cc -std=gnu11 -Wall -Wextra -I src -DCALC_FN_TRIG=1 -DCALC_FN_LOG=1 -DCALC_FN_EXTRA=1 \
 *   -o /tmp/tc tests/test_calc_core.c src/calc_core.c -lm && /tmp/tc */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "calc_core.h"

static int fails, checks;
static struct calc_core C;

static void type(const char *s)
{
	for (; *s; s++) {
		cc_put(&C, (uint8_t)*s);
	}
}

static void show(char *out, size_t n) { cc_expand(C.tok, C.n, C.cur, out, n, NULL); }

#define CHECK(cond, msg) do { checks++; if (!(cond)) { fails++; printf("FAIL %s\n", msg); } } while (0)

static void expect(const char *expr, const char *want)
{
	char b[40], m[96];

	cc_init(&C);
	type(expr);
	bool ok = cc_exe(&C);

	if (ok) {
		cc_format(C.ans, b, sizeof(b));
	} else {
		strcpy(b, C.err == CALC_ERR_MATH ? "Math" : "Syntax");
	}
	snprintf(m, sizeof(m), "%s = %s (got %s)", expr, want, b);
	CHECK(strcmp(b, want) == 0, m);
}

#if CALC_FN_TRIG
static void fx(uint8_t f, const char *arg, const char *want)
{
	char b[40], m[96];

	cc_init(&C);
	cc_put(&C, f);
	type(arg);
	if (cc_exe(&C)) {
		cc_format(C.ans, b, sizeof(b));
	} else {
		strcpy(b, C.err == CALC_ERR_MATH ? "Math" : "Syntax");
	}
	snprintf(m, sizeof(m), "function %02x(%s) = %s (got %s)", f, arg, want, b);
	CHECK(strcmp(b, want) == 0, m);
}
#endif

int main(void)
{
	char b[96];

	/* precedence */
	expect("2+3*4", "14");
	expect("2*3+4", "10");
	expect("10-4-3", "3");
	expect("100/4/5", "5");
	expect("2^3^2", "512");
	expect("1.5+2.25", "3.75");
	expect("5*-2", "-10");
	expect("5--2", "7");
	expect("-2^2", "-4");
	expect("2-", "Syntax");
	expect("1/0", "Math");
	expect("(2+3", "5");
	expect("2+3)", "Syntax");
	expect("0.1+0.2-0.3", "0");
	expect("12.7/2", "6.35");
	expect(".5+.5", "1");
	expect("25.4/2", "12.7");

	/* typing rules */
	cc_init(&C);
	type("007");
	show(b, sizeof(b));
	CHECK(strcmp(b, "7") == 0, "no leading zeros");
	cc_init(&C);
	type("1.2.3");
	show(b, sizeof(b));
	CHECK(strcmp(b, "1.23") == 0, "second point refused");
	cc_init(&C);
	type("1234567890123");
	CHECK(C.n == 12, "number limited to 12 characters");

	/* editing in the middle */
	cc_init(&C);
	type("2+34");
	cc_left(&C);              /* between the 3 and the 4 */
	cc_delete(&C);            /* removes '3' */
	cc_put(&C, '5');
	cc_end(&C);
	cc_exe(&C);
	CHECK(C.ans == 2 + 54, "insert and delete inside the line");

	cc_init(&C);
	type("123");
	cc_home(&C);
	C.insert = false;
	cc_put(&C, '9');
	show(b, sizeof(b));
	CHECK(strcmp(b, "923") == 0, "overwrite mode");
	cc_init(&C);
	cc_left(&C);
	CHECK(C.cur == 0, "left on an empty line");
	type("12");
	cc_home(&C); cc_left(&C);
	CHECK(C.cur == C.n, "left at the start wraps to the end");

	/* Ans, operators on an empty line */
	cc_init(&C);
	type("6*7"); cc_exe(&C);
	type("+8");
	show(b, sizeof(b));
	CHECK(strcmp(b, "Ans+8") == 0, "operator on an empty line starts with Ans");
	cc_exe(&C);
	CHECK(C.ans == 50, "Ans + 8");
	cc_put(&C, CT_PI);

	/* history */
	cc_init(&C);
	for (int i = 1; i <= 12; i++) {
		char t[8];
		snprintf(t, sizeof(t), "%d+0", i);
		type(t);
		cc_exe(&C);
	}
	CHECK(C.hn == CALC_HISTORY, "history keeps the last N");
	CHECK(C.hist[0].value == 12 && C.hist[CALC_HISTORY - 1].value == 12 - CALC_HISTORY + 1, "newest first");
	cc_up(&C); cc_up(&C);
	double v;
	CHECK(cc_value(&C, &v) && v == 11, "up picks the 2nd newest result");
	cc_exe(&C); /* replay */
	show(b, sizeof(b));
	CHECK(strcmp(b, "11+0") == 0 && C.sel == -1, "enter on a picked line puts its expression in the line");
	cc_clear(&C);
	CHECK(C.n == 0 && C.hn == CALC_HISTORY, "clear empties the line only");
	cc_clear(&C);
	CHECK(C.hn == 0 && !C.has_ans, "clear on an empty line empties the history");

	cc_init(&C);
	type("3*3"); cc_exe(&C);
	cc_up(&C);
	cc_put_number(&C, "5"); /* typing leaves the picked line and edits the line */
	CHECK(C.sel == -1, "a key leaves history picking");

	/* numbers pasted at the cursor replace the number there */
	cc_init(&C);
	type("2*5");
	cc_put_number(&C, "12.7");
	show(b, sizeof(b));
	CHECK(strcmp(b, "2*12.7") == 0, "pasted number replaces the number at the cursor");
	cc_init(&C);
	cc_put_number(&C, "-3.5");
	cc_put(&C, '+'); cc_put(&C, '1'); cc_exe(&C);
	CHECK(C.ans == -2.5, "pasted negative number");

	/* formatting */
	cc_format(0.0004, b, sizeof(b));  CHECK(strcmp(b, "4E-4") == 0, "tiny number shown with an exponent");
	cc_format(12345678901.0, b, sizeof(b)); CHECK(strcmp(b, "1.23457E10") == 0, "big number shown with an exponent");
	cc_format(-0.0004, b, sizeof(b)); CHECK(strcmp(b, "-4E-4") == 0, "negative exponent form");
	cc_format(12.7000, b, sizeof(b)); CHECK(strcmp(b, "12.7") == 0, "zeros trimmed");
	cc_format(0.0, b, sizeof(b)); CHECK(strcmp(b, "0") == 0, "zero");
	cc_format(2.0 / 3, b, sizeof(b)); CHECK(strcmp(b, "0.667") == 0, "rounded to 3 decimals");

	/* converters */
	CHECK(cc_conv_count() >= 3, "converter table present");
	cc_init(&C);
	type("2"); cc_exe(&C);
	cc_convert(&C, 0, false);
	show(b, sizeof(b));
	CHECK(strcmp(b, "50.8") == 0, "2 in -> 50.8 mm");
	cc_exe(&C);
	cc_convert(&C, 0, true);
	show(b, sizeof(b));
	CHECK(strcmp(b, "2") == 0, "50.8 mm -> 2 in");
	cc_init(&C);
	type("1500"); cc_exe(&C);
	cc_convert(&C, 2, false);
	show(b, sizeof(b));
	CHECK(strcmp(b, "1.5") == 0, "1500 cm3 -> 1.5 L");
	cc_init(&C);
	type("100"); cc_exe(&C);
	cc_convert(&C, 4, false);
	show(b, sizeof(b));
	CHECK(strcmp(b, "212") == 0, "100 C -> 212 F");
	cc_init(&C);
	type("3+4");                   /* a line that is not evaluated yet is converted as its value */
	cc_convert(&C, 0, false);
	show(b, sizeof(b));
	CHECK(strcmp(b, "177.8") == 0, "the line is evaluated, then converted");
	cc_init(&C);
	CHECK(!cc_convert(&C, 0, false), "nothing to convert on a fresh calculator");
	char lab[16];
	cc_conv_label(&C, 0, false, lab, sizeof(lab));
	CHECK(strcmp(lab, "in>mm") == 0, "label");
	cc_conv_label(&C, 0, true, lab, sizeof(lab));
	CHECK(strcmp(lab, "mm>in") == 0, "reverse label");

#if CALC_FN_TRIG
	fx(CT_SIN, "30", "0.5");
	fx(CT_COS, "60", "0.5");
	fx(CT_TAN, "45", "1");
	fx(CT_SIN, "180", "0");
	fx(CT_TAN, "90", "Math");
	fx(CT_ASIN, "1", "90");
	fx(CT_ASIN, "2", "Math");
	cc_init(&C);
	C.deg = false;
	cc_put(&C, CT_SIN); type("0"); cc_exe(&C);
	CHECK(C.ans == 0, "sin in radians");
#endif
	cc_init(&C);
	cc_put(&C, CT_SQRT); type("16"); cc_exe(&C);
	CHECK(C.ans == 4, "sqrt(16)");
	cc_init(&C);
	cc_put(&C, CT_SQRT); type("-4"); cc_exe(&C);
	CHECK(C.err == CALC_ERR_MATH, "sqrt of a negative number");
	cc_init(&C);
	type("5"); cc_put(&C, CT_SQ); cc_exe(&C);
	CHECK(C.ans == 25, "x squared");
	cc_init(&C);
	type("4"); cc_put(&C, CT_INV); cc_exe(&C);
	CHECK(C.ans == 0.25, "1/x");
	cc_init(&C);
	type("2"); cc_put(&C, CT_PI); cc_exe(&C);
	CHECK(fabs(C.ans - 6.283185307) < 1e-8, "implied multiplication 2pi");
	cc_init(&C);
	type("3(4+1)"); cc_exe(&C);
	CHECK(C.ans == 15, "3(4+1)");
	cc_init(&C);
	type("200*"); type("50"); cc_put(&C, CT_PCT); cc_exe(&C);
	CHECK(C.ans == 100, "200*50%");
#if CALC_FN_LOG
	expect("2^10", "1024");
	cc_init(&C);
	cc_put(&C, CT_LOG); type("1000"); cc_exe(&C);
	CHECK(C.ans == 3, "log(1000)");
	cc_init(&C);
	cc_put(&C, CT_LN); type("0"); cc_exe(&C);
	CHECK(C.err == CALC_ERR_MATH, "ln(0)");
#endif
#if CALC_FN_EXTRA
	cc_init(&C);
	type("5"); cc_put(&C, CT_FACT); cc_exe(&C);
	CHECK(C.ans == 120, "5!");
	cc_init(&C);
	type("1.5"); cc_put(&C, CT_EXPN); type("3"); cc_exe(&C);
	CHECK(C.ans == 1500, "1.5E3");
	cc_init(&C);
	type("17"); cc_put(&C, CT_MOD); type("5"); cc_exe(&C);
	CHECK(C.ans == 2, "17 mod 5");
#else
	cc_init(&C);
	CHECK(!cc_put(&C, CT_FACT), "a disabled function key does nothing");
#endif
	printf("%d checks, %d failed\n", checks, fails);
	return fails != 0;
}
