#!/bin/sh
# Host test of the calculator core (no Zephyr): sh tests/run.sh   (from the module folder)
cd "$(dirname "$0")/.." || exit 1
fail=0
for flags in "" "-DCALC_FN_TRIG=1 -DCALC_FN_LOG=1 -DCALC_FN_EXTRA=1 -fsanitize=address,undefined"; do
  cc -std=gnu11 -Wall -Wextra -I src $flags -o /tmp/korz_calc_test tests/test_calc_core.c src/calc_core.c -lm || exit 1
  /tmp/korz_calc_test || fail=1
done
cc -std=gnu11 -Wall -Wextra -fsanitize=address,undefined -I src -o /tmp/korz_conv_test tests/test_calc_conv.c src/calc_conv.c -lm || exit 1
/tmp/korz_conv_test || fail=1
exit $fail
