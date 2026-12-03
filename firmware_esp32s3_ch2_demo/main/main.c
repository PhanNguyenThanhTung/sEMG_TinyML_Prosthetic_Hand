/**
 * @file main.c
 * @brief sEMG 2-Channel Acquisition & TinyML Gesture Recognition Firmware
 *
 * Target: ESP32-S3 (Dual-core Xtensa LX7 @ 240MHz)
 * Framework: ESP-IDF v5.5 + FreeRTOS
 * Project: sEMG TinyML BioHand (DTYS Project)
 */

#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_chip_info.h"

#include "board_config.h"
#include "adc_sampler.h"
#include "sim_signal.h"
#include "dsp_filters.h"
#include "feature_extractor.h"
#include "gesture_classifier.h"
#include "telemetry.h"

static const char *TAG = "MAIN_APP";

/* Buffers for current processing window */
static float s_ch1_window[CONFIG_WINDOW_SIZE];
static float s_ch2_window[CONFIG_WINDOW_SIZE];

/* -------------------------------------------------------------------------- */
/*                       DSP & TINYML PROCESSING TASK (CORE 1)                */
/* -------------------------------------------------------------------------- */
static void dsp_tinyml_task(void *pvParameters)
{
    ESP_LOGI(TAG, "DSP & TinyML Task started on Core %d", xPortGetCoreID());

    emg_sample_t raw_sample;
    emg_feature_vector_t features;
    gesture_result_t result;

    while (1) {
        // 1. Wait for raw sample from ADC ISR queue (1000 Hz)
        if (adc_sampler_get_sample(&raw_sample, pdMS_TO_TICKS(10))) {
            float ch1_clean = 0.0f;
            float ch2_clean = 0.0f;

            // 2. Preprocessing: Real-time DC baseline removal + 50Hz Notch filter
            dsp_filters_process_sample(raw_sample.ch1_raw, raw_sample.ch2_raw, &ch1_clean, &ch2_clean);

            // Stream 50Hz-Notch-filtered waveform (re-centered on VREF=2048) in RAW 1kHz scope mode
            if (telemetry_get_mode() == TELEMETRY_MODE_RAW) {
                emg_sample_t clean_sample = raw_sample;
                int32_t s1 = (int32_t)CONFIG_ADC_VREF_CENTER + (int32_t)ch1_clean;
                int32_t s2 = (int32_t)CONFIG_ADC_VREF_CENTER + (int32_t)ch2_clean;
                clean_sample.ch1_raw = (int16_t)(s1 < 0 ? 0 : (s1 > 4095 ? 4095 : s1));
                clean_sample.ch2_raw = (int16_t)(s2 < 0 ? 0 : (s2 > 4095 ? 4095 : s2));
                telemetry_send_raw(&clean_sample);
            }

            // 3. Push to sliding window circular buffer
            bool window_ready = dsp_filters_push_window(ch1_clean, ch2_clean);

            // 4. When a complete window (200ms) with step (50ms) is ready
            if (window_ready) {
                // Fetch aligned window data
                dsp_filters_get_window(s_ch1_window, s_ch2_window);

                // Trích xuất trọn bộ 6 đặc trưng thời gian (Extended Hudgins Set)
                feature_extractor_compute(s_ch1_window, s_ch2_window, &features);

                // Suy luận TinyML & Tích phân động học bàn tay tỷ lệ
                gesture_classifier_process(&features, &result);

                // Cập nhật đèn LED chỉ thị cử chỉ D7, D8, D9
                telemetry_update_leds(result.gesture);

                // Stream dữ liệu qua USB-UART lên máy tính (Mô hình 3D / Dashboard)
                if (telemetry_get_mode() != TELEMETRY_MODE_RAW) {
                    telemetry_send_decision(&raw_sample, &features, &result);
                }
            }
        }
    }
}

/* -------------------------------------------------------------------------- */
/*                               MAIN ENTRY POINT                             */
/* -------------------------------------------------------------------------- */
void app_main(void)
{
    printf("\n");
    printf("====================================================================\n");
    printf("   sEMG TinyML BioHand - Dual-Channel Gesture Recognition System   \n");
    printf("   Platform: ESP32-S3 (Xtensa Dual-Core LX7 @ 240MHz) | ESP-IDF 5.5 \n");
    printf("====================================================================\n");

    // Print Chip Hardware Info
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);
    ESP_LOGI(TAG, "ESP32-S3 Cores: %d, Silicon Revision: %d, Features: %s%s",
             chip_info.cores, chip_info.revision,
             (chip_info.features & CHIP_FEATURE_WIFI_BGN) ? "Wi-Fi " : "",
             (chip_info.features & CHIP_FEATURE_BLE) ? "BLE" : "");

    // 1. Initialize UART telemetry and optional status LEDs
    ESP_ERROR_CHECK(telemetry_init());

    // 2. Initialize DSP Filters and Buffers
    dsp_filters_init();

    // 3. Initialize Feature Extractor
    feature_extractor_init();

    // 4. Initialize TinyML Inference Engine & Kinematic Controller
    gesture_classifier_init();

    // 5. Initialize Simulated sEMG Generator (if enabled) and Dual-Channel ADC Sampler
    sim_signal_init(CONFIG_SIM_DEFAULT_ENABLED, SIM_MODE_AUTO);
    ESP_ERROR_CHECK(adc_sampler_init());

    // 6. Spawn DSP & TinyML Task pinned to Core 1
    xTaskCreatePinnedToCore(
        dsp_tinyml_task,
        "dsp_tinyml_task",
        TASK_DSP_STACK_SIZE,
        NULL,
        TASK_DSP_PRIO,
        NULL,
        TASK_DSP_CORE
    );

    // 7. Start periodic ADC sampling at 1000 Hz
    ESP_ERROR_CHECK(adc_sampler_start());

    ESP_LOGI(TAG, "System operational! Input source: %s (%s). Send HELP over UART for commands.",
             sim_signal_is_enabled() ? "SIM" : "ADC",
             sim_signal_is_enabled() ? sim_signal_get_mode_name() : "HW_GPIO4_GPIO5");

    // Diagnostic Heartbeat & UART command loop on Core 0
    adc_sampler_stats_t stats;
    int diag_ticks = 0;
    while (1) {
        vTaskDelay(pdMS_TO_TICKS(50));
        telemetry_poll_commands();
        if (++diag_ticks >= 100) {
            diag_ticks = 0;
            if (telemetry_get_mode() != TELEMETRY_MODE_RAW) {
                adc_sampler_get_stats(&stats);
                ESP_LOGI(TAG, "[Diagnostics] Mode: %s (%s), Free Heap: %lu B, Total Acquired: %lu, Dropped: %lu",
                         sim_signal_is_enabled() ? "SIM" : "ADC",
                         sim_signal_is_enabled() ? sim_signal_get_mode_name() : "HW",
                         (unsigned long)esp_get_free_heap_size(),
                         (unsigned long)stats.total_samples_acquired,
                         (unsigned long)stats.dropped_samples);
            }
        }
    }
}
