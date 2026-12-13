/* korz-calc public interface: state for displays and lights, commands for behaviors */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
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
	/* the editor (what a full-screen display draws) */
	char line[96];  /* the line being edited, as text */
	int cursor_col; /* character column of the cursor in line */
	bool insert;    /* false = overwrite */
	bool deg;       /* sin cos tan in degrees (false = radians) */
	bool second;    /* the 2nd key is waiting */
	uint8_t err;    /* 0, 1 = syntax error, 2 = math error */
	int hist_n;     /* history lines kept, newest = 0 */
	int sel;        /* history line picked with up/down, -1 = none */
	/* the converter window */
	bool conv_open;
	bool conv_list;        /* the drop-down list of groups or units is open */
	int conv_list_sel;     /* its centre entry */
	int conv_list_n;       /* entries in it */
	uint8_t conv_focus;    /* 0 group, 1 upper value, 2 upper unit, 3 lower value, 4 lower unit */
	int conv_group, conv_groups; /* page x of y */
	char conv_group_name[16];
	char conv_unit[2][10];
	char conv_txt[2][16];
};

void korz_calc_get_view(struct korz_calc_view *view);
/* history line i (0 = newest): the expression and its result as text; false = no such line */
bool korz_calc_get_hist(int i, char *expr, size_t expr_size, char *value, size_t value_size);
/* entry i of the open converter list: its name; blocked = the other line uses that unit */
bool korz_calc_get_conv_item(int i, char *name, size_t size, bool *blocked);
bool korz_calc_is_active(void);

/* commands (also &calc parameters, see dt-bindings/korz/calc.h) */
void korz_calc_command(int cmd);
