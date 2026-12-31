idf_component_register(
    SRCS "main.c"
         "digit_app.c"
         "digit_model.c"
         "digit_proto.c"
         "digit_link.c"
         "radio_prep.c"
    INCLUDE_DIRS "."
    REQUIRES bsp esp_event esp_hw_support esp_netif esp_timer esp_wifi nvs_flash lwip
)
