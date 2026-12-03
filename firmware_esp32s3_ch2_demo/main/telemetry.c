/**
 * @file telemetry.c
 * @brief High-Speed USB-UART Telemetry & LED Controller Implementation
 */

#include "telemetry.h"
#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "driver/gpio.h"
#include "driver/uart.h"

static const char *TAG = "TELEMETRY";

static telemetry_mode_t s_mode = TELEMETRY_MODE_CMD;
#define RAW_BATCH_SIZE 10
static emg_sample_t s_raw_batch[RAW_BATCH_SIZE];
static int s_raw_batch_idx = 0;

static const char *GESTURE_NAMES[GESTURE_COUNT] = {
    "REST",
    "CLOSE",
    "OPEN"
};

esp_err_t telemetry_init(void)
{
    ESP_LOGI(TAG, "Initializing UART telemetry...");

#if CONFIG_STATUS_LEDS_ENABLED
    // Configure optional LED GPIOs as push-pull outputs.
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << CONFIG_LED_REST_GPIO) |
                        (1ULL << CONFIG_LED_OPEN_GPIO) |
                        (1ULL << CONFIG_LED_CLOSE_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    esp_err_t ret = gpio_config(&io_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure LED GPIOs: %s", esp_err_to_name(ret));
        return ret;
    }

    gpio_set_level(CONFIG_LED_REST_GPIO, 0);
    gpio_set_level(CONFIG_LED_OPEN_GPIO, 0);
    gpio_set_level(CONFIG_LED_CLOSE_GPIO, 0);
#endif

    // Configure UART driver if not using standard console.
    // In ESP-IDF, UART0 is already initialized for stdout/printf. We set baud rate to match CONFIG_UART_BAUD_RATE
    uart_set_baudrate(CONFIG_UART_PORT_NUM, CONFIG_UART_BAUD_RATE);
    if (!uart_is_driver_installed(CONFIG_UART_PORT_NUM)) {
        uart_driver_install(CONFIG_UART_PORT_NUM, 512, 0, 0, NULL, 0);
    }

#if CONFIG_STATUS_LEDS_ENABLED
    ESP_LOGI(TAG, "LEDs configured: REST GPIO %d, OPEN GPIO %d, CLOSE GPIO %d",
             CONFIG_LED_REST_GPIO, CONFIG_LED_OPEN_GPIO, CONFIG_LED_CLOSE_GPIO);
#else
    ESP_LOGI(TAG, "Status LEDs disabled: current PCB leaves GPIO15/16/17 unconnected");
#endif
    ESP_LOGI(TAG, "UART Telemetry ready @ %d baud", CONFIG_UART_BAUD_RATE);
    return ESP_OK;
}

#include <string.h>
#include "sim_signal.h"

static void handle_uart_command(char *cmd)
{
    size_t len = strlen(cmd);
    while (len > 0 && (cmd[len - 1] == '\r' || cmd[len - 1] == '\n' || cmd[len - 1] == ' ' || cmd[len - 1] == '\t')) {
        cmd[--len] = '\0';
    }
    while (*cmd == ' ' || *cmd == '\t') {
        cmd++;
    }
    if (*cmd == '\0') {
        return;
    }
    for (char *p = cmd; *p; ++p) {
        if (*p >= 'a' && *p <= 'z') {
            *p = (char)(*p - 'a' + 'A');
        }
    }

    if (strcmp(cmd, "MODE,SIM") == 0) {
        sim_signal_set_enabled(true);
        ESP_LOGI(TAG, "Input source switched to SIM (%s)", sim_signal_get_mode_name());
    } else if (strcmp(cmd, "MODE,ADC") == 0) {
        sim_signal_set_enabled(false);
        ESP_LOGI(TAG, "Input source switched to ADC hardware (GPIO%d/GPIO%d)", CONFIG_EMG_CH1_GPIO, CONFIG_EMG_CH2_GPIO);
    } else if (strcmp(cmd, "SIM,AUTO") == 0) {
        sim_signal_set_enabled(true);
        sim_signal_set_mode(SIM_MODE_AUTO);
        ESP_LOGI(TAG, "SIM waveform mode: AUTO");
    } else if (strcmp(cmd, "SIM,REST") == 0) {
        sim_signal_set_enabled(true);
        sim_signal_set_mode(SIM_MODE_REST);
        ESP_LOGI(TAG, "SIM waveform mode: REST");
    } else if (strcmp(cmd, "SIM,CLOSE") == 0) {
        sim_signal_set_enabled(true);
        sim_signal_set_mode(SIM_MODE_CLOSE);
        ESP_LOGI(TAG, "SIM waveform mode: CLOSE");
    } else if (strcmp(cmd, "SIM,OPEN") == 0) {
        sim_signal_set_enabled(true);
        sim_signal_set_mode(SIM_MODE_OPEN);
        ESP_LOGI(TAG, "SIM waveform mode: OPEN");
    } else if (strcmp(cmd, "FMT,CMD") == 0) {
        telemetry_set_mode(TELEMETRY_MODE_CMD);
        ESP_LOGI(TAG, "Telemetry format: CMD");
    } else if (strcmp(cmd, "FMT,JSON") == 0) {
        telemetry_set_mode(TELEMETRY_MODE_JSON);
        ESP_LOGI(TAG, "Telemetry format: JSON");
    } else if (strcmp(cmd, "FMT,RAW") == 0) {
        telemetry_set_mode(TELEMETRY_MODE_RAW);
        ESP_LOGI(TAG, "Telemetry format: RAW (1000Hz batched)");
    } else if (strcmp(cmd, "CH2,TINYML") == 0) {
        gesture_classifier_set_ch2_mode(CH2_CTRL_TINYML);
        ESP_LOGI(TAG, "CH2 control mode: TINYML (trained 15-tree CH2-only model)");
    } else if (strcmp(cmd, "CH2,LEVEL") == 0) {
        gesture_classifier_set_ch2_mode(CH2_CTRL_LEVEL);
        ESP_LOGI(TAG, "CH2 control mode: LEVEL (Rest->REST, Medium->CLOSE, Strong->OPEN)");
    } else if (strcmp(cmd, "CH2,TOGGLE") == 0) {
        gesture_classifier_set_ch2_mode(CH2_CTRL_TOGGLE);
        ESP_LOGI(TAG, "CH2 control mode: TOGGLE (alternating CLOSE/OPEN per contraction)");
    } else if (strcmp(cmd, "CH2,CAL") == 0) {
        gesture_classifier_calibrate_ch2_rest();
        float lo = 0.0f, hi = 0.0f;
        gesture_classifier_get_ch2_thresholds(&lo, &hi);
        ESP_LOGI(TAG, "CH2 rest calibrated -> T_LOW=%.1f, T_HIGH=%.1f", lo, hi);
    } else if (strncmp(cmd, "CH2,TH,", 7) == 0) {
        float lo = 0.0f, hi = 0.0f;
        if (sscanf(cmd + 7, "%f,%f", &lo, &hi) == 2) {
            gesture_classifier_set_ch2_thresholds(lo, hi);
            gesture_classifier_get_ch2_thresholds(&lo, &hi);
            ESP_LOGI(TAG, "CH2 thresholds updated -> T_LOW=%.1f, T_HIGH=%.1f", lo, hi);
        } else {
            ESP_LOGW(TAG, "Usage: CH2,TH,<low_rms>,<high_rms> (e.g. CH2,TH,12,30)");
        }
    } else if (strcmp(cmd, "HELP") == 0) {
        ESP_LOGI(TAG, "Commands: MODE,SIM | MODE,ADC | SIM,AUTO|REST|CLOSE|OPEN | FMT,CMD|JSON|RAW | CH2,TINYML|LEVEL|TOGGLE|CAL | CH2,TH,<lo>,<hi>");
    } else {
        ESP_LOGW(TAG, "Unknown UART command: %s (send HELP for list)", cmd);
    }
}

void telemetry_poll_commands(void)
{
    static char rx_line[64];
    static size_t rx_len = 0;

    if (!uart_is_driver_installed(CONFIG_UART_PORT_NUM)) {
        uart_driver_install(CONFIG_UART_PORT_NUM, 512, 0, 0, NULL, 0);
    }

    uint8_t byte = 0;
    while (uart_read_bytes(CONFIG_UART_PORT_NUM, &byte, 1, 0) > 0) {
        if (byte == '\n' || byte == '\r') {
            if (rx_len > 0) {
                rx_line[rx_len] = '\0';
                handle_uart_command(rx_line);
                rx_len = 0;
            }
        } else if (rx_len + 1 < sizeof(rx_line)) {
            rx_line[rx_len++] = (char)byte;
        } else {
            rx_len = 0;
        }
    }
}

void telemetry_set_mode(telemetry_mode_t mode)
{
    s_mode = mode;
    s_raw_batch_idx = 0;
}

telemetry_mode_t telemetry_get_mode(void)
{
    return s_mode;
}

void telemetry_update_leds(gesture_class_t gesture)
{
#if CONFIG_STATUS_LEDS_ENABLED
    switch (gesture) {
        case GESTURE_REST:
            gpio_set_level(CONFIG_LED_REST_GPIO, 1);
            gpio_set_level(CONFIG_LED_OPEN_GPIO, 0);
            gpio_set_level(CONFIG_LED_CLOSE_GPIO, 0);
            break;
        case GESTURE_OPEN:
            gpio_set_level(CONFIG_LED_REST_GPIO, 0);
            gpio_set_level(CONFIG_LED_OPEN_GPIO, 1);
            gpio_set_level(CONFIG_LED_CLOSE_GPIO, 0);
            break;
        case GESTURE_CLOSE:
            gpio_set_level(CONFIG_LED_REST_GPIO, 0);
            gpio_set_level(CONFIG_LED_OPEN_GPIO, 0);
            gpio_set_level(CONFIG_LED_CLOSE_GPIO, 1);
            break;
        default:
            gpio_set_level(CONFIG_LED_REST_GPIO, 0);
            gpio_set_level(CONFIG_LED_OPEN_GPIO, 0);
            gpio_set_level(CONFIG_LED_CLOSE_GPIO, 0);
            break;
    }
#else
    (void)gesture;
#endif
}

void telemetry_send_decision(const emg_sample_t *sample, const emg_feature_vector_t *features, const gesture_result_t *result)
{
    if (result == NULL) {
        return;
    }

    const char *name = (result->gesture < GESTURE_COUNT) ? GESTURE_NAMES[result->gesture] : "UNKNOWN";

    if (s_mode == TELEMETRY_MODE_CMD) {
        // Streamline protocol for 3D simulation + dual-channel RMS monitor:
        // CMD,<GESTURE>,<CONFIDENCE>,<HAND_POSITION>,<ACT1>,<ACT2>,<RMS1>,<RMS2>,ACCEPT\n
        float rms1 = features ? features->ch1.rms : 0.0f;
        float rms2 = features ? features->ch2.rms : 0.0f;
        printf("CMD,%s,%.2f,%.1f,%.2f,%.2f,%.1f,%.1f,ACCEPT\n",
               name,
               result->confidence,
               result->hand_position,
               result->activation_ch1,
               result->activation_ch2,
               rms1,
               rms2);
    } else {
        // Detailed JSON Lines for Python logging & visualization
        uint32_t ts = sample ? sample->timestamp_ms : 0;
        int16_t ch1 = sample ? sample->ch1_raw : 0;
        int16_t ch2 = sample ? sample->ch2_raw : 0;
        float rms1 = features ? features->ch1.rms : 0.0f;
        float rms2 = features ? features->ch2.rms : 0.0f;

        printf("{\"type\":\"telemetry\",\"ts\":%lu,\"ch1\":%d,\"ch2\":%d,\"rms1\":%.1f,\"rms2\":%.1f,\"intent\":\"%s\",\"conf\":%.2f,\"pos\":%.1f,\"lat_us\":%lu}\n",
               (unsigned long)ts,
               (int)ch1,
               (int)ch2,
               rms1,
               rms2,
               name,
               result->confidence,
               result->hand_position,
               (unsigned long)result->inference_time_us);
    }
}

void telemetry_send_raw(const emg_sample_t *sample)
{
    if (sample == NULL) {
        return;
    }

    s_raw_batch[s_raw_batch_idx++] = *sample;
    if (s_raw_batch_idx < RAW_BATCH_SIZE) {
        return;
    }

    char hex_buf[RAW_BATCH_SIZE * 6 + 1];
    static const char HEX_CHARS[] = "0123456789ABCDEF";
    for (int i = 0; i < RAW_BATCH_SIZE; i++) {
        int32_t v1 = s_raw_batch[i].ch1_raw;
        int32_t v2 = s_raw_batch[i].ch2_raw;
        uint16_t c1 = (v1 < 0) ? 0U : (v1 > 4095 ? 4095U : (uint16_t)v1);
        uint16_t c2 = (v2 < 0) ? 0U : (v2 > 4095 ? 4095U : (uint16_t)v2);
        int pos = i * 6;
        hex_buf[pos + 0] = HEX_CHARS[(c1 >> 8) & 0x0F];
        hex_buf[pos + 1] = HEX_CHARS[(c1 >> 4) & 0x0F];
        hex_buf[pos + 2] = HEX_CHARS[c1 & 0x0F];
        hex_buf[pos + 3] = HEX_CHARS[(c2 >> 8) & 0x0F];
        hex_buf[pos + 4] = HEX_CHARS[(c2 >> 4) & 0x0F];
        hex_buf[pos + 5] = HEX_CHARS[c2 & 0x0F];
    }
    hex_buf[RAW_BATCH_SIZE * 6] = '\0';

    printf("RAWB,%lu,%s\n", (unsigned long)s_raw_batch[0].timestamp_ms, hex_buf);
    s_raw_batch_idx = 0;
}
