idf_component_register(SRCS "cam.c" "cam_cmd.c"
                       INCLUDE_DIRS "include"
                       REQUIRES board esp_timer console shell esp_driver_ledc esp_driver_i2c esp_driver_gpio)
