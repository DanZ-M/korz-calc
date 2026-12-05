/*
 * korz-calc: a pocket calculator inside the keyboard.
 *
 *  - engine: left to right, like a pocket calculator (acc <op> entry), memory M, caliper C
 *  - keys: while calculator mode is on, a keycode listener (linked before ZMK's HID listener)
 *    takes digits, . + - * / = Enter Backspace Escape; other keys reach the computer as usual
 *  - caliper: with korz-caliper, readings arrive as whole numbers (korz_caliper_set_reading_handler)
 *  - send: the result is typed as normal key events, then CALC_SEND_SUFFIX
 *  - display: korz_calc_changed + korz_calc_get_view() (korz-epaper draws it)
 */
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <string.h>
#include <stdlib.h>

#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/layer_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/hid.h>
#include <dt-bindings/zmk/keys.h>
#include <dt-bindings/zmk/hid_usage.h>
#include <dt-bindings/zmk/hid_usage_pages.h>
#include <dt-bindings/zmk/modifiers.h>

#include <korz/calc.h>
#include <dt-bindings/korz/calc.h>

#if IS_ENABLED(CONFIG_KORZ_CALIPER)
#include <korz/caliper.h>
#endif

LOG_MODULE_REGISTER(korz_calc, CONFIG_KORZ_CALC_LOG_LEVEL);

/* ---- settings (config/calc_config.h) ---- */

#define CALC_NONE 0

#if __has_include("calc_config.h")
#include "calc_config.h"
#endif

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
#ifndef CALC_PASS_AT_START
#define CALC_PASS_AT_START 0
#endif
#ifndef CALC_KEEP_STATE
#define CALC_KEEP_STATE 1
#endif
#ifndef CALC_LAYER
#define CALC_LAYER -1
#endif
#ifndef CALC_OFF_WITH_LAYER
#define CALC_OFF_WITH_LAYER 1
#endif
#ifndef CALC_ON_WITH_LAYER
#define CALC_ON_WITH_LAYER 0
#endif

#if CALC_DECIMALS < 0 || CALC_DECIMALS > 6
#error "calc_config.h: CALC_DECIMALS must be 0..6"
#endif

ZMK_EVENT_IMPL(korz_calc_changed);

/* ---------------------------------------------------------------------------------------------
 * Numbers <-> text (no printf floating point needed)
 * ------------------------------------------------------------------------------------------- */

#define MAX_ABS 1e12 /* beyond this the display (and the typing) would not fit */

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
		}
	}
	return neg ? -v : v;
}

/* v rounded to CALC_DECIMALS; returns false if it does not fit */
static bool format(double v, char *out, size_t size)
{
	int64_t p = 1;

	for (int i = 0; i < CALC_DECIMALS; i++) {
		p *= 10;
	}
	if (v != v || v > MAX_ABS || v < -MAX_ABS) {
		return false; /* NaN or too big */
	}
	bool neg = v < 0;
	int64_t scaled = (int64_t)((neg ? -v : v) * (double)p + 0.5);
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

/* ---------------------------------------------------------------------------------------------
 * The calculator
 * ------------------------------------------------------------------------------------------- */

static K_MUTEX_DEFINE(lock);

static struct {
	bool active;
	bool pass;
	bool error;
	double acc;        /* left operand / last result */
	char op;           /* pending operator, 0 = none */
	char entry[16];    /* number being typed */
	bool typing;       /* entry holds a number */
	bool result;       /* acc is a finished result (after = ) */
	char expr[48];
	bool has_mem, has_cal;
	double mem, cal;
	char cal_text[16];
} c = {.pass = CALC_PASS_AT_START};

static void changed(void)
{
	raise_korz_calc_changed((struct korz_calc_changed){.active = c.active});
}

static double shown_value(void)
{
	return c.typing ? parse(c.entry) : c.acc;
}

static void clear_all(void)
{
	c.acc = 0;
	c.op = 0;
	c.typing = false;
	c.result = false;
	c.error = false;
	c.entry[0] = '\0';
	c.expr[0] = '\0';
}

static void set_error(void)
{
	clear_all();
	c.error = true;
}

static bool apply(double a, char op, double b, double *out)
{
	switch (op) {
	case '+': *out = a + b; break;
	case '-': *out = a - b; break;
	case '*': *out = a * b; break;
	case '/':
		if (b == 0) {
			return false;
		}
		*out = a / b;
		break;
	default: *out = b; break;
	}
	return *out <= MAX_ABS && *out >= -MAX_ABS;
}

/* a new number starts: after a finished result with no operator, the result is dropped */
static void start_number(void)
{
	if (c.error) {
		clear_all();
	}
	if (c.result && c.op == 0) {
		c.expr[0] = '\0';
	}
	c.result = false;
}

static void set_entry(const char *text)
{
	start_number();
	strncpy(c.entry, text, sizeof(c.entry) - 1);
	c.entry[sizeof(c.entry) - 1] = '\0';
	c.typing = true;
}

static void set_entry_value(double v)
{
	char s[20];

	if (format(v, s, sizeof(s))) {
		set_entry(s);
	}
}

static void key_digit(char d)
{
	start_number();
	if (!c.typing) {
		c.entry[0] = '\0';
		c.typing = true;
	}
	size_t n = strlen(c.entry);

	if (n >= 12) {
		return;
	}
	if (d == '.') {
		if (strchr(c.entry, '.')) {
			return;
		}
		if (n == 0) {
			c.entry[n++] = '0';
		}
	} else if (n == 1 && c.entry[0] == '0') {
		n = 0; /* no leading zeros */
	}
	c.entry[n++] = d;
	c.entry[n] = '\0';
}

static void key_op(char op)
{
	char a[20];

	if (c.error) {
		return;
	}
	if (c.typing) {
		double v = parse(c.entry);

		if (c.op) {
			if (!apply(c.acc, c.op, v, &c.acc)) {
				set_error();
				return;
			}
		} else {
			c.acc = v;
		}
		c.typing = false;
	}
	/* with nothing typed, the operator works on the last result (or 0) */
	c.op = op;
	c.result = false;
	if (format(c.acc, a, sizeof(a))) {
		snprintf(c.expr, sizeof(c.expr), "%s %c", a, op);
	}
}

static void key_equals(void)
{
	char a[20], b[20];

	if (c.error || c.op == 0) {
		if (c.typing) { /* "25.4 =" : the number becomes the result */
			c.acc = parse(c.entry);
			c.typing = false;
			c.result = true;
		}
		return;
	}
	double v = c.typing ? parse(c.entry) : c.acc;

	format(c.acc, a, sizeof(a));
	format(v, b, sizeof(b));
	if (!apply(c.acc, c.op, v, &c.acc)) {
		set_error();
		return;
	}
	snprintf(c.expr, sizeof(c.expr), "%s %c %s =", a, c.op, b);
	c.op = 0;
	c.typing = false;
	c.result = true;
}

static void key_backspace(void)
{
	if (c.error) {
		clear_all();
		return;
	}
	if (c.typing) {
		size_t n = strlen(c.entry);

		if (n > 0) {
			c.entry[n - 1] = '\0';
		}
		if (n <= 1 || strcmp(c.entry, "-") == 0) {
			c.typing = false;
			c.entry[0] = '\0';
		}
	}
}

static void key_clear(void)
{
	if (c.typing && !c.error) {
		c.typing = false; /* clear entry */
		c.entry[0] = '\0';
	} else {
		clear_all(); /* clear all; M and C stay */
	}
}

/* ---------------------------------------------------------------------------------------------
 * Typing the result into the computer
 * ------------------------------------------------------------------------------------------- */

static uint32_t send_keys[24];
static uint8_t send_n, send_i;
static bool send_down;
static bool sending; /* our own key events must not be taken by our listener */

static void send_fn(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(send_work, send_fn);

static void send_fn(struct k_work *work)
{
	if (send_i >= send_n) {
		send_n = 0;
		return;
	}
	sending = true;
	raise_zmk_keycode_state_changed_from_encoded(send_keys[send_i], !send_down, k_uptime_get());
	sending = false;
	if (send_down) {
		send_i++;
	}
	send_down = !send_down;
	k_work_reschedule(&send_work, K_MSEC(CALC_KEY_MS));
}

static bool queue_text(const char *s)
{
	send_n = send_i = 0;
	send_down = false;
	for (; *s && send_n < ARRAY_SIZE(send_keys) - 1; s++) {
		uint32_t k = 0;

		if (*s >= '1' && *s <= '9') {
			uint32_t id = HID_USAGE_KEY_KEYBOARD_1_AND_EXCLAMATION + (*s - '1');

			k = ZMK_HID_USAGE(HID_USAGE_KEY, id);
		} else if (*s == '0') {
			k = ZMK_HID_USAGE(HID_USAGE_KEY, HID_USAGE_KEY_KEYBOARD_0_AND_RIGHT_PARENTHESIS);
		} else if (*s == '.') {
			k = CALC_DECIMAL_KEY;
		} else if (*s == '-') {
			k = MINUS;
		}
		if (k) {
			send_keys[send_n++] = k;
		}
	}
	if (CALC_SEND_SUFFIX != CALC_NONE) {
		send_keys[send_n++] = CALC_SEND_SUFFIX;
	}
	k_work_reschedule(&send_work, K_NO_WAIT);
	return true;
}

static void cmd_send(void)
{
	char s[20];

	if (send_n != 0) {
		return; /* still typing the previous one */
	}
	if (c.op && c.typing) {
		key_equals();
	}
	if (c.error || !format(shown_value(), s, sizeof(s))) {
		return;
	}
	LOG_INF("calc: send %s", s);
	queue_text(s);
	if (CALC_CLEAR_AFTER_SEND) {
		clear_all();
	}
}

/* ---------------------------------------------------------------------------------------------
 * Caliper readings
 * ------------------------------------------------------------------------------------------- */

#if IS_ENABLED(CONFIG_KORZ_CALIPER)
static void on_reading(const char *text)
{
	k_mutex_lock(&lock, K_FOREVER);
	c.cal = parse(text);
	c.has_cal = true;
	strncpy(c.cal_text, text, sizeof(c.cal_text) - 1);
	set_entry(text);
	LOG_INF("calc: caliper %s", text);
	k_mutex_unlock(&lock);
	changed();
}

static void update_caliper_route(void)
{
	korz_caliper_set_reading_handler(c.active && !c.pass ? on_reading : NULL);
}
#else
static void update_caliper_route(void) {}
#endif

/* ---------------------------------------------------------------------------------------------
 * Commands (&calc)
 * ------------------------------------------------------------------------------------------- */

void korz_calc_command(int cmd)
{
	k_mutex_lock(&lock, K_FOREVER);
	switch (cmd) {
	case CALC_MODE:
	case CALC_ON:
	case CALC_OFF: {
		bool on = cmd == CALC_ON ? true : cmd == CALC_OFF ? false : !c.active;

		if (on != c.active) {
			c.active = on;
			if (!CALC_KEEP_STATE) {
				clear_all();
			}
			LOG_INF("calc: mode %s%s", on ? "on" : "off",
				CALC_KEEP_STATE ? " (calculation kept)" : "");
		}
		break;
	}
	case CALC_PASS:
		c.pass = !c.pass;
		LOG_INF("calc: caliper readings to the %s", c.pass ? "computer" : "calculator");
		break;
	default:
		if (!c.active) {
			k_mutex_unlock(&lock);
			return; /* the other commands only work in calculator mode */
		}
		break;
	}

	switch (cmd) {
	case CALC_SEND:
		cmd_send();
		if (CALC_EXIT_AFTER_SEND) {
			c.active = false;
		}
		break;
	case CALC_MS:
		if (!c.error) {
			c.mem = shown_value();
			c.has_mem = true;
		}
		break;
	case CALC_MR:
		if (c.has_mem) {
			set_entry_value(c.mem);
		}
		break;
	case CALC_MSC:
		if (c.has_cal) {
			c.mem = c.cal;
			c.has_mem = true;
		}
		break;
	case CALC_CR:
		if (c.has_cal) {
			set_entry(c.cal_text);
		}
		break;
	case CALC_CLEAR:
		key_clear();
		break;
	default:
		break;
	}
	update_caliper_route();
	k_mutex_unlock(&lock);
	changed();
}

/* ---------------------------------------------------------------------------------------------
 * Keys from the keyboard
 * ------------------------------------------------------------------------------------------- */

static uint32_t taken[256 / 32]; /* usages whose press we took: their release is ours too */

/* the calculator meaning of a key, 0 = not a calculator key */
static char calc_key(uint32_t id, bool shift)
{
	if (id >= HID_USAGE_KEY_KEYBOARD_1_AND_EXCLAMATION &&
	    id <= HID_USAGE_KEY_KEYBOARD_0_AND_RIGHT_PARENTHESIS) {
		if (shift) {
			return id == HID_USAGE_KEY_KEYBOARD_8_AND_ASTERISK ? '*' : 0;
		}
		return id == HID_USAGE_KEY_KEYBOARD_0_AND_RIGHT_PARENTHESIS
			       ? '0'
			       : '1' + (id - HID_USAGE_KEY_KEYBOARD_1_AND_EXCLAMATION);
	}
	if (id >= HID_USAGE_KEY_KEYPAD_1_AND_END && id <= HID_USAGE_KEY_KEYPAD_9_AND_PAGEUP) {
		return '1' + (id - HID_USAGE_KEY_KEYPAD_1_AND_END);
	}
	switch (id) {
	case HID_USAGE_KEY_KEYPAD_0_AND_INSERT: return '0';
	case HID_USAGE_KEY_KEYPAD_PERIOD_AND_DELETE:
	case HID_USAGE_KEY_KEYBOARD_PERIOD_AND_GREATER_THAN:
	case HID_USAGE_KEY_KEYBOARD_COMMA_AND_LESS_THAN: return shift ? 0 : '.';
	case HID_USAGE_KEY_KEYPAD_PLUS: return '+';
	case HID_USAGE_KEY_KEYPAD_MINUS:
	case HID_USAGE_KEY_KEYBOARD_MINUS_AND_UNDERSCORE: return '-';
	case HID_USAGE_KEY_KEYPAD_ASTERISK: return '*';
	case HID_USAGE_KEY_KEYPAD_SLASH:
	case HID_USAGE_KEY_KEYBOARD_SLASH_AND_QUESTION_MARK: return shift ? 0 : '/';
	case HID_USAGE_KEY_KEYBOARD_EQUAL_AND_PLUS: return shift ? '+' : '=';
	case HID_USAGE_KEY_KEYPAD_EQUAL:
	case HID_USAGE_KEY_KEYPAD_ENTER:
	case HID_USAGE_KEY_KEYBOARD_RETURN_ENTER: return '=';
	case HID_USAGE_KEY_KEYBOARD_DELETE_BACKSPACE: return 'b';
	case HID_USAGE_KEY_KEYBOARD_ESCAPE:
	case HID_USAGE_KEY_KEYBOARD_DELETE_FORWARD: return 'c';
	default: return 0;
	}
}

static int on_keycode(const zmk_event_t *eh)
{
	const struct zmk_keycode_state_changed *ev = as_zmk_keycode_state_changed(eh);

	if (ev == NULL || sending || ev->usage_page != HID_USAGE_KEY || ev->keycode > 0xFF) {
		return ZMK_EV_EVENT_BUBBLE;
	}
	uint32_t id = ev->keycode;
	uint32_t bit = BIT(id % 32);

	if (!ev->state) {
		if (taken[id / 32] & bit) {
			taken[id / 32] &= ~bit;
			return ZMK_EV_EVENT_HANDLED;
		}
		return ZMK_EV_EVENT_BUBBLE;
	}
	if (!c.active) {
		return ZMK_EV_EVENT_BUBBLE;
	}

	bool shift = ((ev->implicit_modifiers | zmk_hid_get_explicit_mods()) &
		      (MOD_LSFT | MOD_RSFT)) != 0;
	char k = calc_key(id, shift);

	if (k == 0) {
		return ZMK_EV_EVENT_BUBBLE; /* arrows, letters, Tab ... go to the computer */
	}
	taken[id / 32] |= bit;

	k_mutex_lock(&lock, K_FOREVER);
	switch (k) {
	case '-':
		/* minus right after an operator starts a negative number: 5 * -2 */
		if (!c.typing && c.op && !c.error) {
			set_entry("-");
			break;
		}
		__fallthrough;
	case '+':
	case '*':
	case '/':
		key_op(k);
		break;
	case '=': key_equals(); break;
	case 'b': key_backspace(); break;
	case 'c': key_clear(); break;
	default: key_digit(k); break;
	}
	k_mutex_unlock(&lock);
	changed();
	return ZMK_EV_EVENT_HANDLED;
}

ZMK_LISTENER(korz_calc, on_keycode);
ZMK_SUBSCRIPTION(korz_calc, zmk_keycode_state_changed);

/* ---------------------------------------------------------------------------------------------
 * Following a layer (CALC_LAYER, CALC_OFF_WITH_LAYER, CALC_ON_WITH_LAYER)
 * ------------------------------------------------------------------------------------------- */

#if CALC_LAYER >= 0 && (CALC_OFF_WITH_LAYER || CALC_ON_WITH_LAYER)
static bool layer_was_on;

static int on_layer(const zmk_event_t *eh)
{
	bool on = zmk_keymap_layer_active(zmk_keymap_layer_index_to_id(CALC_LAYER));

	if (on == layer_was_on) {
		return ZMK_EV_EVENT_BUBBLE;
	}
	layer_was_on = on;
	if (!on && CALC_OFF_WITH_LAYER && c.active) {
		LOG_INF("calc: layer %d left, mode off", CALC_LAYER);
		korz_calc_command(CALC_OFF);
	} else if (on && CALC_ON_WITH_LAYER && !c.active) {
		LOG_INF("calc: layer %d entered, mode on", CALC_LAYER);
		korz_calc_command(CALC_ON);
	}
	return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(korz_calc_layer, on_layer);
ZMK_SUBSCRIPTION(korz_calc_layer, zmk_layer_state_changed);
#endif

/* ---------------------------------------------------------------------------------------------
 * State for displays
 * ------------------------------------------------------------------------------------------- */

bool korz_calc_is_active(void) { return c.active; }

void korz_calc_get_view(struct korz_calc_view *v)
{
	k_mutex_lock(&lock, K_FOREVER);
	memset(v, 0, sizeof(*v));
	v->active = c.active;
	v->pass = c.pass;
	v->error = c.error;
	v->has_mem = c.has_mem;
	v->has_cal = c.has_cal;
	strncpy(v->expr, c.expr, sizeof(v->expr) - 1);
	if (c.error) {
		strcpy(v->value, "Error");
	} else if (c.typing) {
		strncpy(v->value, c.entry, sizeof(v->value) - 1);
	} else if (!format(c.acc, v->value, sizeof(v->value))) {
		strcpy(v->value, "Error");
	}
	if (c.has_mem) {
		format(c.mem, v->mem, sizeof(v->mem));
	}
	if (c.has_cal) {
		strncpy(v->cal, c.cal_text, sizeof(v->cal) - 1);
	}
	k_mutex_unlock(&lock);
}
