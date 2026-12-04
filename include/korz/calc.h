/* korz-calc public interface: state for displays and lights, commands for behaviors */
#pragma once

#include <stdbool.h>
#include <zmk/event_manager.h>

/* raised whenever anything the display shows changes */
struct korz_calc_changed {
	bool active;
};

ZMK_EVENT_DECLARE(korz_calc_changed);

struct korz_calc_view {
	bool active;    /* calculator mode on */
	bool pass;      /* caliper readings go to the computer, not the calculator */
	bool error;     /* division by zero etc.: value shows "Error" */
	bool has_mem;   /* M holds a number */
	bool has_cal;   /* a caliper reading has arrived */
	char expr[48];  /* the line above the value, e.g. "25.4 / 2 =" */
	char value[20]; /* the number being typed, or the result */
	char mem[16];   /* M */
	char cal[16];   /* last caliper reading */
};

void korz_calc_get_view(struct korz_calc_view *view);
bool korz_calc_is_active(void);

/* commands (also &calc parameters, see dt-bindings/korz/calc.h) */
void korz_calc_command(int cmd);
