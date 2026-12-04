/* korz-calc: &calc <command>, see include/dt-bindings/korz/calc.h */
#define DT_DRV_COMPAT korz_behavior_calc

#include <zephyr/device.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <korz/calc.h>

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static int on_calc_pressed(struct zmk_behavior_binding *binding,
                           struct zmk_behavior_binding_event event) {
    korz_calc_command(binding->param1);
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_calc_released(struct zmk_behavior_binding *binding,
                            struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_calc_driver_api = {
    .binding_pressed = on_calc_pressed,
    .binding_released = on_calc_released,
};

#define CALC_INST(n)                                                                               \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, NULL, POST_KERNEL,                                \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &behavior_calc_driver_api);

DT_INST_FOREACH_STATUS_OKAY(CALC_INST)

#endif
