/* host test of the converter window: sh tests/run.sh */
#include <stdio.h>
#include <string.h>

#include "calc_conv.h"

static int fails, checks;
#define CHECK(c, msg) do { checks++; if (!(c)) { fails++; printf("FAIL: %s (line %d)\n", msg, __LINE__); } } while (0)

static struct calc_conv V;

static int group_of(const char *name)
{
	for (int g = 0; g < cv_group_count(); g++) {
		if (!strcmp(cv_group_name(g), name)) return g;
	}
	return -1;
}
static int unit_of(int g, const char *name)
{
	for (int u = 0; u < cv_unit_count(g); u++) {
		if (!strcmp(cv_unit_name(g, u), name)) return u;
	}
	return -1;
}
static void setup(const char *group, const char *a, const char *b)
{
	cv_open(&V, false, 0);
	V.group = group_of(group);
	V.unit[0] = unit_of(V.group, a);
	V.unit[1] = unit_of(V.group, b);
	CHECK(V.group >= 0 && V.unit[0] < cv_unit_count(V.group) && V.unit[1] < cv_unit_count(V.group), "unit exists");
	V.focus = CVF_VAL0; V.src = 0; V.fresh[0] = true; strcpy(V.txt[0], "1");
}
static void typ(const char *s) { for (; *s; s++) cv_digit(&V, *s); }
static int eq(int line, const char *s) { return !strcmp(V.txt[line], s); }

int main(void)
{
	char b[24];

	CHECK(cv_group_count() >= 8, "groups present");
	cv_format(0.0393700787, b, sizeof(b)); CHECK(!strcmp(b, "0.03937008"), "7 significant digits");
	cv_format(25.4, b, sizeof(b));         CHECK(!strcmp(b, "25.4"), "trimmed");
	cv_format(1234567.891, b, sizeof(b));  CHECK(!strcmp(b, "1234568"), "big numbers lose the decimals");
	cv_format(-0.5, b, sizeof(b));         CHECK(!strcmp(b, "-0.5"), "negative");
	cv_format(2.5e-8, b, sizeof(b));       CHECK(!strcmp(b, "2.5E-8"), "tiny");
	cv_format(1.5e12, b, sizeof(b));       CHECK(!strcmp(b, "1.5E12"), "huge");
	cv_format(0, b, sizeof(b));            CHECK(!strcmp(b, "0"), "zero");

	/* opening: the value comes in on the upper line, the lower one follows */
	cv_open(&V, true, 2);
	V.group = group_of("Length"); V.unit[0] = unit_of(V.group, "in"); V.unit[1] = unit_of(V.group, "mm");
	typ("2");
	CHECK(eq(0, "2") && eq(1, "50.8"), "2 in = 50.8 mm");

	/* typing in the lower line changes the upper one */
	V.focus = CVF_VAL1; V.src = 1; V.fresh[1] = true;
	typ("254");
	CHECK(eq(1, "254") && eq(0, "10"), "typing below: 254 mm = 10 in");
	cv_delete(&V);
	CHECK(eq(1, "25") && eq(0, "0.984252"), "delete below: 25 mm");
	cv_clear(&V);
	CHECK(eq(1, "0") && eq(0, "0"), "clear");

	/* moving the focus up makes the upper line the source again */
	setup("Length", "in", "mm");
	typ("3");
	cv_down(&V);                 /* the unit of the upper line */
	cv_down(&V);                 /* the lower value */
	typ("100");
	CHECK(eq(1, "100") && eq(0, "3.937008"), "lower line edited");
	cv_up(&V); cv_up(&V);        /* back to the upper value: it is the source, lower follows it */
	CHECK(V.focus == CVF_VAL0 && V.src == 0 && eq(1, "100"), "moving up keeps the lower consistent");
	cv_digit(&V, '5');           /* the text was computed: replaced */
	CHECK(eq(0, "5") && eq(1, "127"), "typing on the computed upper line starts anew");

	/* units: the drop-down list of the focused unit */
	setup("Length", "in", "mm");
	typ("5");                      /* 5 in = 127 mm */
	cv_down(&V);                   /* unit0 */
	CHECK(V.focus == CVF_UNIT0, "unit focus");
	cv_right(&V);                  /* opens the list on the current unit */
	CHECK(V.list && !strcmp(cv_list_name(&V, V.list_i), "in"), "list opens on the current unit");
	CHECK(cv_list_count(&V) == cv_unit_count(V.group), "list has every unit of the group");
	CHECK(cv_list_blocked(&V, unit_of(V.group, "mm")) && !cv_list_blocked(&V, unit_of(V.group, "in")), "the unit of the other line is blocked");
	cv_down(&V);                   /* the next one after in is ft */
	CHECK(!strcmp(cv_list_name(&V, V.list_i), "ft"), "down moves the list");
	CHECK(eq(0, "5") && eq(1, "127"), "nothing changes until the list is closed");
	cv_left(&V);
	CHECK(!V.list && !strcmp(cv_unit_name(V.group, V.unit[0]), "ft") && eq(0, "5") && eq(1, "1524"), "upper unit changes: 5 ft = 1524 mm");
	cv_down(&V); cv_down(&V);      /* unit1 */
	CHECK(V.focus == CVF_UNIT1 && V.src == 1, "lower unit focus takes the lower line");
	cv_right(&V);                  /* mm: up goes to um, down goes to cm */
	cv_down(&V);
	CHECK(!strcmp(cv_list_name(&V, V.list_i), "cm"), "down in the lower list");
	cv_left(&V);
	CHECK(!strcmp(cv_unit_name(V.group, V.unit[1]), "cm") && eq(1, "1524") && eq(0, "50"), "lower unit changes: 1524 cm = 50 ft");
	cv_digit(&V, '1');             /* typing on a unit row edits its value */
	CHECK(eq(1, "1") && V.src == 1, "digit on a unit goes to its line");

	/* the list skips the blocked unit and stops at the ends */
	setup("Length", "in", "ft");
	typ("1");
	cv_down(&V); cv_right(&V);     /* upper unit list on "in", ft is blocked */
	int ft = unit_of(V.group, "ft");
	V.list_i = ft - 1;
	cv_down(&V);
	CHECK(V.list_i == ft + 1, "the blocked unit is skipped going down");
	cv_up(&V);
	CHECK(V.list_i == ft - 1, "and going up");
	V.list_i = 0; cv_up(&V);
	CHECK(V.list_i == 0, "no wrap at the top");
	cv_list_cancel(&V);
	CHECK(!V.list && !strcmp(cv_unit_name(V.group, V.unit[0]), "in"), "cancel keeps the unit");
	cv_right(&V); cv_digit(&V, '7');
	CHECK(eq(0, "1"), "digits are ignored while the list is open");
	cv_list_cancel(&V);

	/* groups: a list as well, a new group starts with its first two units */
	setup("Length", "in", "mm");
	typ("1");
	cv_up(&V); cv_up(&V);
	CHECK(V.focus == CVF_GROUP, "group focus");
	cv_right(&V);
	CHECK(V.list && V.list_i == group_of("Length") && cv_list_count(&V) == cv_group_count(), "group list opens on the current group");
	cv_down(&V);
	cv_left(&V);
	CHECK(V.group == group_of("Length") + 1 && V.unit[0] == 0 && V.unit[1] == 1, "next group");
	cv_up(&V);
	CHECK(V.focus == CVF_GROUP, "can't go above the group");
	cv_left(&V);                   /* no list open: nothing */
	CHECK(V.group == group_of("Length") + 1, "left does nothing without a list");

	/* the last group and units are kept when the window is reopened */
	cv_close(&V);
	cv_open(&V, true, 10);
	CHECK(V.group == group_of("Length") + 1 && V.unit[1] == 1 && V.open && !V.list, "reopen keeps the group and units");

	/* temperature offsets */
	setup("Temperature", "C", "F");
	typ("100");
	CHECK(eq(1, "212"), "100 C = 212 F");
	V.focus = CVF_VAL1; V.src = 1; V.fresh[1] = true;
	typ("32");
	CHECK(eq(0, "0"), "32 F = 0 C");
	setup("Temperature", "C", "K");
	typ("25");
	CHECK(eq(1, "298.15"), "25 C = 298.15 K");
	cv_neg(&V);
	CHECK(eq(0, "-25") && eq(1, "248.15"), "negative");
	setup("Temperature", "F", "C");
	typ("40"); cv_neg(&V);
	CHECK(eq(0, "-40") && eq(1, "-40"), "-40 F = -40 C");

	/* the common ones */
	setup("Volume", "cm3", "L");
	typ("1500"); CHECK(eq(1, "1.5"), "1500 cm3 = 1.5 L");
	setup("Pressure", "bar", "psi");
	typ("1"); CHECK(eq(1, "14.50377"), "1 bar = 14.50377 psi");
	setup("Mass", "kg", "lb");
	typ("1"); CHECK(eq(1, "2.204623"), "1 kg = 2.204623 lb");
	setup("Flow rate", "L/min", "gal/min");
	typ("10"); CHECK(eq(1, "2.641721"), "10 L/min = 2.641721 gal/min");
	setup("Angle", "deg", "rad");
	typ("180"); CHECK(eq(1, "3.141593"), "180 deg = pi rad");

	/* entry rules */
	setup("Length", "in", "mm");
	typ(".5");
	CHECK(eq(0, "0.5"), ".5 becomes 0.5");
	CHECK(!cv_digit(&V, '.'), "one point only");
	typ("0"); typ("0");
	CHECK(eq(0, "0.500"), "zeros after the point stay");
	setup("Length", "in", "mm");
	typ("007");
	CHECK(eq(0, "7"), "no leading zeros");
	setup("Length", "in", "mm");
	typ("1234567890123456789");
	CHECK(strlen(V.txt[0]) < CV_TXT, "text length is bounded");

	/* swap */
	setup("Length", "in", "mm");
	typ("2");
	cv_swap(&V);
	CHECK(eq(0, "50.8") && eq(1, "2") && !strcmp(cv_unit_name(V.group, V.unit[0]), "mm"), "swap");
	CHECK(cv_number(&V, 1) == 2, "number of line 1");
	CHECK(cv_result_line(&V) == 0, "result line is the focused one");

	printf("%d checks, %d failed\n", checks, fails);
	return fails != 0;
}
