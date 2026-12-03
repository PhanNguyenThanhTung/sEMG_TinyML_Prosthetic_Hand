/**
 * @file dsp_filters.h
 * @brief Digital Signal Processing (DC Baseline Tracking, 50Hz Notch Filter, Sliding Window)
 */

#ifndef DSP_FILTERS_H_
#define DSP_FILTERS_H_

#include <stdint.h>
#include <stdbool.h>
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief 2nd-order IIR Biquad filter state structure
 */
typedef struct {
    float x1, x2;   /*!< Previous input states */
    float y1, y2;   /*!< Previous output states */
    float b0, b1, b2;
    float a1, a2;
} biquad_filter_t;

/**
 * @brief Initialize DSP filters (Notch 50Hz, DC trackers, and window buffers)
 */
void dsp_filters_init(void);

/**
 * @brief Reset filter states and window buffers
 */
void dsp_filters_reset(void);

/**
 * @brief Process single sample pair: removes DC baseline & filters 50Hz noise
 * @param[in] ch1_raw Channel 1 raw ADC sample (0 - 4095)
 * @param[in] ch2_raw Channel 2 raw ADC sample (0 - 4095)
 * @param[out] ch1_clean Channel 1 zero-centered, filtered signal
 * @param[out] ch2_clean Channel 2 zero-centered, filtered signal
 */
void dsp_filters_process_sample(int16_t ch1_raw, int16_t ch2_raw, float *ch1_clean, float *ch2_clean);

/**
 * @brief Push clean sample pair into sliding window buffer
 * @param[in] ch1_clean Processed sample CH1
 * @param[in] ch2_clean Processed sample CH2
 * @return true if a complete window of 200 samples is ready for feature extraction (every 50 samples)
 */
bool dsp_filters_push_window(float ch1_clean, float ch2_clean);

/**
 * @brief Copy current window buffer (200 samples each) into destination arrays
 * @param[out] ch1_window Destination array for Channel 1 (must be >= CONFIG_WINDOW_SIZE)
 * @param[out] ch2_window Destination array for Channel 2 (must be >= CONFIG_WINDOW_SIZE)
 */
void dsp_filters_get_window(float *ch1_window, float *ch2_window);

#ifdef __cplusplus
}
#endif

#endif /* DSP_FILTERS_H_ */
