/**
 * @file feature_extractor.h
 * @brief Extended Hudgins Time-Domain Feature Extraction for sEMG BioHand
 */

#ifndef FEATURE_EXTRACTOR_H_
#define FEATURE_EXTRACTOR_H_

#include <stdint.h>
#include <stdbool.h>
#include "board_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Extracted Hudgins 6-feature structure for a single sEMG channel
 */
typedef struct {
    float rms;      /*!< Root Mean Square: Signal energy & muscular contraction power */
    float mav;      /*!< Mean Absolute Value: Mean contraction amplitude (Envelope) */
    float wl;       /*!< Waveform Length: Wave complexity & excursion */
    float zc;       /*!< Zero Crossing count: Frequency content & Motor Unit firing rate */
    float ssc;      /*!< Slope Sign Changes: Frequency inflection density */
    float wamp;     /*!< Willison Amplitude: Motor unit recruitment count */
} hudgins_features_t;

/**
 * @brief Complete dual-channel feature vector structure
 */
typedef struct {
    hudgins_features_t ch1;             /*!< Channel 1 features (Flexor / Cơ gấp) */
    hudgins_features_t ch2;             /*!< Channel 2 features (Extensor / Cơ duỗi) */
    float raw_vector[CONFIG_TOTAL_FEATURES]; /*!< Flat 12-element vector */
    int16_t scaled_int_vector[8];       /*!< Rounded z-scores in exported model feature order */
} emg_feature_vector_t;

/**
 * @brief Adaptive normalization parameters structure
 */
typedef struct {
    float mean[CONFIG_TOTAL_FEATURES];
    float std[CONFIG_TOTAL_FEATURES];
    bool  is_calibrated;
} feature_norm_params_t;

/**
 * @brief Initialize feature extractor
 */
void feature_extractor_init(void);

/**
 * @brief Extract full Extended Hudgins features from 2-channel window buffer
 * @param[in] ch1_window Array of CONFIG_WINDOW_SIZE samples for Channel 1
 * @param[in] ch2_window Array of CONFIG_WINDOW_SIZE samples for Channel 2
 * @param[out] out_features Extracted feature structure
 */
void feature_extractor_compute(const float *ch1_window, const float *ch2_window, emg_feature_vector_t *out_features);

/**
 * @brief Set normalization statistics (mean and standard deviation)
 * @param[in] mean Array of 12 mean values in raw_vector order
 * @param[in] std Array of 12 standard deviation values in raw_vector order
 */
void feature_extractor_set_normalization(const float *mean, const float *std);

/**
 * @brief Get current normalization parameters
 * @param[out] params Pointer to receive current parameters
 */
void feature_extractor_get_normalization(feature_norm_params_t *params);

#ifdef __cplusplus
}
#endif

#endif /* FEATURE_EXTRACTOR_H_ */
