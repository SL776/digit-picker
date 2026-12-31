idf_component_register(
    SRCS "main.c"
         "digit_app.c"
         "digit_model.c"
    INCLUDE_DIRS "."
    REQUIRES bsp esp_hw_support esp_timer
)
