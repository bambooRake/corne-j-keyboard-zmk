if(CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
  target_sources(app PRIVATE src/behavior_delayed_modifier.c)
  target_sources(app PRIVATE src/input_processor_joystick_stillness.c)
endif()
