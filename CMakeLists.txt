zephyr_include_directories(include)

if(CONFIG_KORZ_CALC)
  # Added to the app target (not a module library): the key listener has to come before ZMK's
  # HID listener to keep calculator keys away from the computer, and that order is link order.
  target_sources(app PRIVATE src/calc.c src/calc_core.c src/calc_conv.c)
  target_include_directories(app PRIVATE src)
  if(CONFIG_KORZ_CALC_BEHAVIOR)
    target_sources(app PRIVATE src/behavior_calc.c)
  endif()
  # config/calc_config.h lives in the ZMK config folder
  target_include_directories(app PRIVATE ${ZMK_CONFIG})
endif()
