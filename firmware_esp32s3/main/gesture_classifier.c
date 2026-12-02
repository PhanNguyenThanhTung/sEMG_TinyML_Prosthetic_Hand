/**
 * @file gesture_classifier.c
 * @brief TinyML Inference Engine & Kinematic Proportional Controller Implementation
 */

#include "gesture_classifier.h"
#include <string.h>
#include <math.h>
#include "esp_timer.h"
#include "esp_log.h"
#include "semg_model_universal.h"

#if defined(SEMG_MODEL_FEATURE_COUNT) && SEMG_MODEL_FEATURE_COUNT != 8
#error "Classifier input size differs from exported model contract"
#endif
#if defined(SEMG_MODEL_CLASS_COUNT) && SEMG_MODEL_CLASS_COUNT != 3
#error "Classifier class count differs from exported model contract"
#endif

static const char *TAG = "GESTURE_AI";

#define HISTORY_SIZE            5       /*!< 5-window temporal majority voting (250 ms span) */
#define HISTORY_QUORUM          3       /*!< Require >= 3/5 windows to commit state change */
#define PROB_EMA_ALPHA          0.45f   /*!< Exponential smoothing on class probability vector */
#define CONF_ENTER_THRESH       0.62f   /*!< Min smoothed confidence to switch to a new gesture */
#define MARGIN_ENTER_THRESH     0.18f   /*!< Min lead over runner-up class to prevent boundary chatter */
#define DEFAULT_MAX_RMS_CH1     79.3f
#define DEFAULT_MAX_RMS_CH2     79.3f
#define DEFAULT_REST_RMS        46.2f
#define SPEED_RATE_PERCENT      5.0f    /*!< Movement percent per step at 100% contraction */

static float s_max_rms_ch1 = DEFAULT_MAX_RMS_CH1;
static float s_max_rms_ch2 = DEFAULT_MAX_RMS_CH2;
static float s_rest_rms    = DEFAULT_REST_RMS;

static float s_current_hand_pos = 0.0f; /*!< 0% = Open, 100% = Close */
static float s_prob_ema[3] = {1.0f, 0.0f, 0.0f};
static gesture_class_t s_stable_gesture = GESTURE_REST;
static gesture_class_t s_history[HISTORY_SIZE];
static int s_hist_idx = 0;

void gesture_classifier_init(void)
{
    s_current_hand_pos = 0.0f;
    s_prob_ema[0] = 1.0f;
    s_prob_ema[1] = 0.0f;
    s_prob_ema[2] = 0.0f;
    s_stable_gesture = GESTURE_REST;
    for (int i = 0; i < HISTORY_SIZE; i++) {
        s_history[i] = GESTURE_REST;
    }
    s_hist_idx = 0;
    ESP_LOGI(TAG, "TinyML Gesture Classifier & Kinematics Initialized (15 C-Trees, EMA+Hysteresis 3/5)");
}

void gesture_classifier_set_activation_limits(float ch1_max_rms, float ch2_max_rms)
{
    if (ch1_max_rms > 50.0f) s_max_rms_ch1 = ch1_max_rms;
    if (ch2_max_rms > 50.0f) s_max_rms_ch2 = ch2_max_rms;
}

void gesture_classifier_process(const emg_feature_vector_t *features, gesture_result_t *result)
{
    if (features == NULL || result == NULL) {
        return;
    }

    int64_t t_start = esp_timer_get_time();

    // 1. Run inference using embedded high-speed C-tree ensemble (semg_model_universal.h)
    float votes[3] = {0.0f, 0.0f, 0.0f};
    semg_gesture_model_predict_proba(features->scaled_int_vector, 8, votes, 3);

    float total_votes = votes[0] + votes[1] + votes[2];
    if (total_votes <= 0.0f) {
        total_votes = 15.0f;
    }

    // 1b. Smooth class probabilities with EMA to suppress single-window spikes
    for (int c = 0; c < 3; c++) {
        float raw_p = votes[c] / total_votes;
        s_prob_ema[c] += PROB_EMA_ALPHA * (raw_p - s_prob_ema[c]);
        result->probabilities[c] = s_prob_ema[c];
    }

    // Determine best and runner-up smoothed probabilities
    gesture_class_t raw_dec = GESTURE_REST;
    float max_prob = s_prob_ema[0];
    float second_prob = -1.0f;

    for (int c = 1; c < 3; c++) {
        if (s_prob_ema[c] > max_prob) {
            second_prob = max_prob;
            max_prob = s_prob_ema[c];
            raw_dec = (gesture_class_t)c;
        } else if (s_prob_ema[c] > second_prob) {
            second_prob = s_prob_ema[c];
        }
    }
    if (second_prob < 0.0f) {
        second_prob = 0.0f;
    }

    result->raw_gesture = raw_dec;

    // 2. Confidence + Margin Hysteresis Gate (hold previous stable gesture in noisy boundary zone)
    gesture_class_t gated_dec = raw_dec;
    if (raw_dec != s_stable_gesture) {
        if (max_prob < CONF_ENTER_THRESH || (max_prob - second_prob) < MARGIN_ENTER_THRESH) {
            gated_dec = s_stable_gesture;
        }
    }

    // 3. Temporal Majority Voting Debounce (3/5 windows, safe-hold on tie)
    s_history[s_hist_idx] = gated_dec;
    s_hist_idx = (s_hist_idx + 1) % HISTORY_SIZE;

    int vote_counts[3] = {0, 0, 0};
    for (int i = 0; i < HISTORY_SIZE; i++) {
        vote_counts[s_history[i]]++;
    }

    gesture_class_t final_gesture = s_stable_gesture;
    for (int g = 0; g < 3; g++) {
        if (vote_counts[g] >= HISTORY_QUORUM) {
            final_gesture = (gesture_class_t)g;
            break;
        }
    }
    s_stable_gesture = final_gesture;
    result->gesture = final_gesture;
    result->confidence = s_prob_ema[final_gesture];

    // 3. Muscle Activation Level (Relative Contraction Power 0.0 - 1.0)
    float act1 = (features->ch1.rms - s_rest_rms) / (s_max_rms_ch1 - s_rest_rms);
    float act2 = (features->ch2.rms - s_rest_rms) / (s_max_rms_ch2 - s_rest_rms);
    if (act1 < 0.0f) act1 = 0.0f;
    if (act1 > 1.0f) act1 = 1.0f;
    if (act2 < 0.0f) act2 = 0.0f;
    if (act2 > 1.0f) act2 = 1.0f;

    result->activation_ch1 = act1;
    result->activation_ch2 = act2;

    // 4. Proportional Hand Position Kinematics Integration (0.0% to 100.0%)
    if (final_gesture == GESTURE_CLOSE) {
        s_current_hand_pos += act1 * SPEED_RATE_PERCENT;
    } else if (final_gesture == GESTURE_OPEN) {
        s_current_hand_pos -= act2 * SPEED_RATE_PERCENT;
    }
    // Clamping
    if (s_current_hand_pos < 0.0f) s_current_hand_pos = 0.0f;
    if (s_current_hand_pos > 100.0f) s_current_hand_pos = 100.0f;

    result->hand_position = s_current_hand_pos;

    int64_t t_end = esp_timer_get_time();
    result->inference_time_us = (uint32_t)(t_end - t_start);
}
