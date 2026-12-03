/**
 * @file telemetry.h
 * @brief High-Speed USB-UART Telemetry & LED Indicator Controller
 */

#ifndef TELEMETRY_H_
#define TELEMETRY_H_

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "board_config.h"
#include "gesture_classifier.h"
#include "adc_sampler.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize UART port and optional status LED GPIOs
 * @return ESP_OK on success
 */
esp_err_t telemetry_init(void);

/**
 * @brief Set telemetry streaming mode (CMD format or JSON Lines)
 * @param[in] mode Telemetry mode enum
 */
void telemetry_set_mode(telemetry_mode_t mode);

/**
 * @brief Get current telemetry streaming mode
 * @return Telemetry mode
 */
telemetry_mode_t telemetry_get_mode(void);

/**
 * @brief Update optional GPIO LEDs based on classified gesture
 * @param[in] gesture Decided gesture (REST, OPEN, CLOSE)
 */
void telemetry_update_leds(gesture_class_t gesture);

/**
 * @brief Stream inference result to PC via USB-UART
 * @param[in] sample Latest raw sample for logging
 * @param[in] features Feature vector (RMS, MAV, etc.)
 * @param[in] result Gesture classification and kinematics result
 */
void telemetry_send_decision(const emg_sample_t *sample, const emg_feature_vector_t *features, const gesture_result_t *result);

/**
 * @brief Stream periodic high-rate raw sample telemetry
 * @param[in] sample Raw sEMG sample
 */
void telemetry_send_raw(const emg_sample_t *sample);

/**
 * @brief Non-blocking poll of UART0 for runtime SIM/ADC/telemetry commands
 */
void telemetry_poll_commands(void);

#ifdef __cplusplus
}
#endif

#endif /* TELEMETRY_H_ */
