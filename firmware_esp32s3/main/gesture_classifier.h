/**
 * @file gesture_classifier.h
 * @brief TinyML Inference Engine & Proportional BioHand Activation Controller
 */

#ifndef GESTURE_CLASSIFIER_H_
#define GESTURE_CLASSIFIER_H_

#include <stdint.h>
#include <stdbool.h>
#include "board_config.h"
#include "feature_extractor.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Gesture classification and proportional control result
 */
typedef struct {
    gesture_class_t gesture;            /*!< Filtered final gesture (REST, CLOSE, OPEN) */
    gesture_class_t raw_gesture;        /*!< Unfiltered single-frame decision */
    float           confidence;         /*!< Model confidence score (0.0 to 1.0) */
    float           probabilities[3];   /*!< Softmax / vote probabilities for [REST, CLOSE, OPEN] */
    float           activation_ch1;     /*!< Relative muscular activation level CH1 (0.0 to 1.0) */
    float           activation_ch2;     /*!< Relative muscular activation level CH2 (0.0 to 1.0) */
    float           hand_position;      /*!< Continuous virtual hand position (0.0% = OPEN, 100.0% = CLOSED) */
    uint32_t        inference_time_us;  /*!< Execution time on Xtensa LX7 (microseconds) */
} gesture_result_t;

/**
 * @brief Initialize gesture classifier and proportional controller
 */
void gesture_classifier_init(void);

/**
 * @brief Execute TinyML inference and proportional motion integration
 * @param[in] features Input feature vector
 * @param[out] result Complete classification and kinematics result
 */
void gesture_classifier_process(const emg_feature_vector_t *features, gesture_result_t *result);

/**
 * @brief Set muscle activation scaling thresholds for proportional control
 * @param[in] ch1_max_rms Maximum expected RMS for CH1 during full fist
 * @param[in] ch2_max_rms Maximum expected RMS for CH2 during full open
 */
void gesture_classifier_set_activation_limits(float ch1_max_rms, float ch2_max_rms);

#ifdef __cplusplus
}
#endif

#endif /* GESTURE_CLASSIFIER_H_ */
