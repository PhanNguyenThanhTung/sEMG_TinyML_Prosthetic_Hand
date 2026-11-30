/**
 * @file adc_sampler.h
 * @brief High-Precision Dual-Channel sEMG ADC Acquisition Driver for ESP32-S3
 */

#ifndef ADC_SAMPLER_H_
#define ADC_SAMPLER_H_

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Raw sEMG sample structure containing 2-channel data
 */
typedef struct {
    uint32_t timestamp_ms;  /*!< Millisecond timestamp since boot */
    int16_t  ch1_raw;       /*!< Channel 1 raw ADC value (0 - 4095) */
    int16_t  ch2_raw;       /*!< Channel 2 raw ADC value (0 - 4095) */
} emg_sample_t;

/**
 * @brief Statistics structure for diagnostic tracking
 */
typedef struct {
    uint32_t total_samples_acquired;
    uint32_t dropped_samples;
    uint32_t sampling_jitter_us;
} adc_sampler_stats_t;

/**
 * @brief Initialize ADC hardware and calibration for 2 sEMG channels
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t adc_sampler_init(void);

/**
 * @brief Start continuous periodic sampling at CONFIG_SAMPLING_RATE_HZ (1000 Hz)
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t adc_sampler_start(void);

/**
 * @brief Stop sampling timer
 * @return ESP_OK on success, error code otherwise
 */
esp_err_t adc_sampler_stop(void);

/**
 * @brief Read a sample from the internal acquisition queue (blocking or with timeout)
 * @param[out] sample Pointer to emg_sample_t buffer
 * @param[in] timeout_ticks FreeRTOS tick wait timeout
 * @return true if sample was received, false on timeout
 */
bool adc_sampler_get_sample(emg_sample_t *sample, TickType_t timeout_ticks);

/**
 * @brief Get sampler diagnostics
 * @param[out] stats Pointer to stats structure
 */
void adc_sampler_get_stats(adc_sampler_stats_t *stats);

#ifdef __cplusplus
}
#endif

#endif /* ADC_SAMPLER_H_ */
