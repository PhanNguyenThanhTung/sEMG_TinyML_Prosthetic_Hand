idf_component_register(
    SRCS
        "main.c"
        "adc_sampler.c"
        "dsp_filters.c"
        "feature_extractor.c"
        "gesture_classifier.c"
        "sim_signal.c"
        "telemetry.c"
    INCLUDE_DIRS "."
    REQUIRES
        esp_adc
        esp_timer
        driver
        freertos
        log
)
