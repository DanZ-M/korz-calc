/*
 * korz-calc: a scientific calculator inside the keyboard.
 *
 *  - core (calc_core.c, plain C): the edit line with a cursor, the evaluator (operator precedence,
 *    brackets, functions), the history of the last results and the unit converters
 *  - keys: while calculator mode is on, a keycode listener (linked before ZMK's HID listener)
 *    takes digits, . + - * / ( ) ^ % = Enter Backspace Escape; other keys reach the computer
 *  - &calc commands: cursor, history, functions, converters, memory (dt-bindings/korz/calc.h)
 *  - caliper: with korz-caliper, readings arrive as numbers (korz_caliper_set_reading_handler)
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
#include "calc_conv.h"
#include "calc_core.h" /* also reads config/calc_config.h and fills in the defaults */

#if IS_ENABLED(CONFIG_KORZ_CALIPER)
#include <korz/caliper.h>
#endif

LOG_MODULE_REGISTER(korz_calc, CONFIG_KORZ_CALC_LOG_LEVEL);

ZMK_EVENT_IMPL(korz_calc_changed);

/* ---------------------------------------------------------------------------------------------
 * State
 * ------------------------------------------------------------------------------------------- */

static K_MUTEX_DEFINE(lock);

static struct calc_core core;
static struct calc_conv cv; /* the converter window */
static struct {
	bool active;
	bool pass;
	bool has_mem, has_cal;
	double mem;
	char cal_text[16];
	bool init;
} c = {.pass = CALC_PASS_AT_START};

static void ensure_init(void)
{
	if (!c.init) {
		cc_init(&core);
		c.init = true;
	}
}

static void changed(void)
{
	raise_korz_calc_changed((struct korz_calc_changed){.active = c.active});
}

/* the value of the line (evaluated into the history first) or of the picked history line */
static bool shown_value(double *v)
{
	if (core.sel < 0 && core.n > 0 && !cc_exe(&core)) {
		return false;
	}
	return cc_value(&core, v);
}

/* ---------------------------------------------------------------------------------------------
 * Typing the result into the computer
 * ------------------------------------------------------------------------------------------- */

static uint32_t send_keys[28];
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
		} else if (*s == 'E') {
			k = E;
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
	char s[24];
	double v;

	if (send_n != 0) {
		return; /* still typing the previous one */
	}
	if (!shown_value(&v) || !cc_format(v, s, sizeof(s))) {
		return;
	}
	LOG_INF("calc: send %s", s);
	queue_text(s);
	if (CALC_CLEAR_AFTER_SEND) {
		core.n = core.cur = 0;
	}
}

/* ---------------------------------------------------------------------------------------------
 * Caliper readings
 * ------------------------------------------------------------------------------------------- */

#if IS_ENABLED(CONFIG_KORZ_CALIPER)
static void on_reading(const char *text)
{
	k_mutex_lock(&lock, K_FOREVER);
	ensure_init();
	c.has_cal = true;
	strncpy(c.cal_text, text, sizeof(c.cal_text) - 1);
	c.cal_text[sizeof(c.cal_text) - 1] = '\0';
	cc_put_number(&core, text);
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

/* the 2nd key turns the next function key into its inverse */
static uint8_t second_of(uint8_t t)
{
	switch (t) {
	case CT_SIN: return CT_ASIN;
	case CT_COS: return CT_ACOS;
	case CT_TAN: return CT_ATAN;
	case CT_LN: return CT_EXPE;
	case CT_LOG: return CT_TENX;
	case CT_SQ: return CT_SQRT;
	default: return t;
	}
}

static uint8_t token_of(int cmd)
{
	switch (cmd) {
	case CALC_ANS: return CT_ANS;
	case CALC_LPAR: return '(';
	case CALC_RPAR: return ')';
	case CALC_SQ: return CT_SQ;
	case CALC_SQRT: return CT_SQRT;
	case CALC_POW: return '^';
	case CALC_INV: return CT_INV;
	case CALC_NEG: return CT_NEG;
	case CALC_PI: return CT_PI;
	case CALC_PCT: return CT_PCT;
	case CALC_SIN: return CT_SIN;
	case CALC_COS: return CT_COS;
	case CALC_TAN: return CT_TAN;
	case CALC_ASIN: return CT_ASIN;
	case CALC_ACOS: return CT_ACOS;
	case CALC_ATAN: return CT_ATAN;
	case CALC_LN: return CT_LN;
	case CALC_LOG: return CT_LOG;
	case CALC_EXPE: return CT_EXPE;
	case CALC_TENX: return CT_TENX;
	case CALC_E: return CT_E;
	case CALC_EXPN: return CT_EXPN;
	case CALC_MOD: return CT_MOD;
	case CALC_FACT: return CT_FACT;
	case CALC_ABS: return CT_ABS;
	default: return 0;
	}
}

/* the converter window takes the keys while it is open; true = the command was used */
static bool conv_command(int cmd)
{
	int l;

	switch (cmd) {
	case CALC_LEFT: cv_left(&cv); break;
	case CALC_RIGHT: cv_right(&cv); break;
	case CALC_UP: cv_up(&cv); break;
	case CALC_DOWN: cv_down(&cv); break;
	case CALC_DEL: cv_delete(&cv); break;
	case CALC_CLEAR: cv_clear(&cv); break;
	case CALC_NEG: cv_neg(&cv); break;
	case CALC_CONV_SWAP: cv_swap(&cv); break;
	case CALC_CONV_OPEN: /* an open list is cancelled first, then the window closes */
		if (cv.list) {
			cv_list_cancel(&cv);
		} else {
			cv_close(&cv);
		}
		break;
	case CALC_EXE: /* the number goes into the calculator line; in a list: take the entry */
		if (cv.list) {
			cv_left(&cv);
			break;
		}
		l = cv_result_line(&cv);
		if (strcmp(cv.txt[l], "ERR") != 0) {
			cc_put_number(&core, cv.txt[l]);
		}
		cv_close(&cv);
		break;
	case CALC_SEND:
		if (cv.list) {
			break;
		}
		if (send_n == 0 && strcmp(cv.txt[cv_result_line(&cv)], "ERR") != 0) {
			LOG_INF("calc: send %s", cv.txt[cv_result_line(&cv)]);
			queue_text(cv.txt[cv_result_line(&cv)]);
		}
		cv_close(&cv);
		break;
	default:
		return false;
	}
	return true;
}

void korz_calc_command(int cmd)
{
	char s[24];
	double v;
	uint8_t t;

	k_mutex_lock(&lock, K_FOREVER);
	ensure_init();
	switch (cmd) {
	case CALC_MODE:
	case CALC_ON:
	case CALC_OFF: {
		bool on = cmd == CALC_ON ? true : cmd == CALC_OFF ? false : !c.active;

		if (on != c.active) {
			c.active = on;
			if (!CALC_KEEP_STATE) {
				cc_init(&core);
			}
			LOG_INF("calc: mode %s%s", on ? "on" : "off",
				CALC_KEEP_STATE ? " (calculation kept)" : "");
		}
		goto done;
	}
	case CALC_PASS:
		c.pass = !c.pass;
		LOG_INF("calc: caliper readings to the %s", c.pass ? "computer" : "calculator");
		goto done;
	}
	if (!c.active) {
		k_mutex_unlock(&lock);
		return; /* the other commands only work in calculator mode */
	}

	if (cv.open && conv_command(cmd)) {
		goto done;
	}
	if (cv.open && cmd != CALC_CONV_OPEN) {
		goto done; /* nothing else works while the window is open */
	}
	switch (cmd) {
	case CALC_SEND:
		cmd_send();
		if (CALC_EXIT_AFTER_SEND) {
			c.active = false;
		}
		break;
	case CALC_MS:
		if (shown_value(&v)) {
			c.mem = v;
			c.has_mem = true;
		}
		break;
	case CALC_MR:
		if (c.has_mem && cc_format(c.mem, s, sizeof(s))) {
			cc_put_number(&core, s);
		}
		break;
	case CALC_MSC:
		if (c.has_cal) {
			c.mem = cc_parse(c.cal_text);
			c.has_mem = true;
		}
		break;
	case CALC_CR:
		if (c.has_cal) {
			cc_put_number(&core, c.cal_text);
		}
		break;
	case CALC_CLEAR: cc_clear(&core); break;
	case CALC_EXE: cc_exe(&core); break;
	case CALC_LEFT: cc_left(&core); break;
	case CALC_RIGHT: cc_right(&core); break;
	case CALC_UP: cc_up(&core); break;
	case CALC_DOWN: cc_down(&core); break;
	case CALC_HOME: cc_home(&core); break;
	case CALC_END: cc_end(&core); break;
	case CALC_DEL: cc_delete(&core); break;
	case CALC_INS: cc_toggle_insert(&core); break;
	case CALC_DEGRAD: cc_toggle_deg(&core); break;
	case CALC_SECOND: core.second = !core.second; break;
	case CALC_PASTE: /* the picked result (else the last one) becomes a number in the line */
		if (cc_value(&core, &v) && cc_format(v, s, sizeof(s))) {
			cc_put_number(&core, s);
		}
		break;
	case CALC_CONV_OPEN:
		cc_current(&core, &v); /* the line, the picked result or the last result */
		{
			bool has = core.err == 0 && (core.sel >= 0 || core.n > 0 || core.has_ans);

			core.err = 0;
			cv_open(&cv, has, v);
		}
		break;
	default:
		if ((t = token_of(cmd)) != 0) {
			bool was2 = core.second;

			cc_put(&core, was2 ? second_of(t) : t);
		}
		break;
	}
	if (cmd != CALC_SECOND && cmd != CALC_DEGRAD && cmd != CALC_INS) {
		core.second = false;
	}
done:
	update_caliper_route();
	k_mutex_unlock(&lock);
	changed();
}

/* ---------------------------------------------------------------------------------------------
 * Keys from the keyboard
 * ------------------------------------------------------------------------------------------- */

static uint32_t taken[256 / 32]; /* usages whose press we took: their release is ours too */

#define DIGIT_ID(n) (HID_USAGE_KEY_KEYBOARD_1_AND_EXCLAMATION + (n) - 1)

/* the calculator meaning of a key, 0 = not a calculator key */
static char calc_key(uint32_t id, bool shift)
{
	if (id >= HID_USAGE_KEY_KEYBOARD_1_AND_EXCLAMATION &&
	    id <= HID_USAGE_KEY_KEYBOARD_0_AND_RIGHT_PARENTHESIS) {
		if (shift) {
			return id == DIGIT_ID(8) ? '*' : id == DIGIT_ID(9) ? '(' :
			       id == DIGIT_ID(10) ? ')' : id == DIGIT_ID(6) ? '^' :
			       id == DIGIT_ID(5) ? '%' : 0;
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
	ensure_init();
	if (cv.open) { /* the converter window: numbers, delete, clear, enter */
		switch (k) {
		case '=': conv_command(CALC_EXE); break;
		case 'b': cv_delete(&cv); break;
		case 'c': cv_clear(&cv); break;
		case '-': cv_neg(&cv); break;
		default:
			if ((k >= '0' && k <= '9') || k == '.') {
				cv_digit(&cv, k);
			}
			break; /* + * / ( ) ^ % do nothing here */
		}
		k_mutex_unlock(&lock);
		changed();
		return ZMK_EV_EVENT_HANDLED;
	}
	switch (k) {
	case '=': cc_exe(&core); break;
	case 'b': cc_delete(&core); break;
	case 'c': cc_clear(&core); break;
	case '%': cc_put(&core, CT_PCT); break;
	default: cc_put(&core, (uint8_t)k); break; /* digits . + - * / ^ ( ) */
	}
	core.second = false;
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

static void copy(char *to, size_t size, const char *from)
{
	strncpy(to, from, size - 1);
	to[size - 1] = '\0';
}

void korz_calc_get_view(struct korz_calc_view *v)
{
	char s[24];

	k_mutex_lock(&lock, K_FOREVER);
	ensure_init();
	memset(v, 0, sizeof(*v));
	v->active = c.active;
	v->pass = c.pass;
	v->error = core.err != 0;
	v->has_mem = c.has_mem;
	v->has_cal = c.has_cal;
	v->insert = core.insert;
	v->deg = core.deg;
	v->second = core.second;
	v->hist_n = core.hn;
	v->sel = core.sel;
	v->err = core.err;
	cc_expand(core.tok, core.n, core.cur, v->line, sizeof(v->line), &v->cursor_col);
	v->conv_open = cv.open;
	if (cv.open) {
		v->conv_focus = cv.focus;
		v->conv_list = cv.list;
		v->conv_list_sel = cv.list_i;
		v->conv_list_n = cv.list ? cv_list_count(&cv) : 0;
		v->conv_group = cv.group;
		v->conv_groups = cv_group_count();
		copy(v->conv_group_name, sizeof(v->conv_group_name), cv_group_name(cv.group));
		for (int i = 0; i < 2; i++) {
			copy(v->conv_unit[i], sizeof(v->conv_unit[i]), cv_unit_name(cv.group, cv.unit[i]));
			copy(v->conv_txt[i], sizeof(v->conv_txt[i]), cv.txt[i]);
		}
	}
	/* the old two-line panel: the line above (last calculation) and the value */
	if (core.hn > 0) {
		char e[40];

		cc_expand(core.hist[0].tok, core.hist[0].n, -1, e, sizeof(e), NULL);
		snprintf(v->expr, sizeof(v->expr), "%s =", e);
	}
	if (core.err) {
		copy(v->value, sizeof(v->value), core.err == CALC_ERR_MATH ? "Math ERROR" : "Syntax ERROR");
	} else if (core.sel >= 0) {
		cc_format(core.hist[core.sel].value, v->value, sizeof(v->value));
	} else if (core.n > 0) {
		size_t len = strlen(v->line);

		copy(v->value, sizeof(v->value), len > sizeof(v->value) - 1 ? v->line + len - (sizeof(v->value) - 1) : v->line);
	} else if (core.has_ans) {
		cc_format(core.ans, v->value, sizeof(v->value));
	} else {
		copy(v->value, sizeof(v->value), "0");
	}
	if (c.has_mem && cc_format(c.mem, s, sizeof(s))) {
		copy(v->mem, sizeof(v->mem), s);
	}
	if (c.has_cal) {
		copy(v->cal, sizeof(v->cal), c.cal_text);
	}
	k_mutex_unlock(&lock);
}

/* history line i (0 = newest): the expression and its result as text */
bool korz_calc_get_hist(int i, char *expr, size_t expr_size, char *value, size_t value_size)
{
	bool ok = false;

	k_mutex_lock(&lock, K_FOREVER);
	ensure_init();
	if (i >= 0 && i < core.hn) {
		cc_expand(core.hist[i].tok, core.hist[i].n, -1, expr, expr_size, NULL);
		ok = cc_format(core.hist[i].value, value, value_size);
	}
	k_mutex_unlock(&lock);
	return ok;
}

/* entry i of the open converter list (a group or a unit): its name, and whether the other line
 * uses it (shown, but it cannot be picked) */
bool korz_calc_get_conv_item(int i, char *name, size_t size, bool *blocked)
{
	bool ok = false;

	k_mutex_lock(&lock, K_FOREVER);
	ensure_init();
	if (cv.open && cv.list && i >= 0 && i < cv_list_count(&cv)) {
		copy(name, size, cv_list_name(&cv, i));
		*blocked = cv_list_blocked(&cv, i);
		ok = true;
	}
	k_mutex_unlock(&lock);
	return ok;
}
