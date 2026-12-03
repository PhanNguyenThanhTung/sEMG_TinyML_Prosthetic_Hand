/**
 * @file gesture_classifier.c
 * @brief TinyML Inference Engine & Kinematic Proportional Controller Implementation
 */

#include "gesture_classifier.h"
#include "sim_signal.h"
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
#define DEFAULT_MAX_RMS_CH1     109.9f
#define DEFAULT_MAX_RMS_CH2     79.3f
#define DEFAULT_REST_RMS        46.2f
#define DEFAULT_CH2_LOW_RMS     42.1f
#define DEFAULT_CH2_HIGH_RMS    56.8f
#define SPEED_RATE_PERCENT      5.0f    /*!< Movement percent per step at 100% contraction */

static float s_max_rms_ch1 = DEFAULT_MAX_RMS_CH1;
static float s_max_rms_ch2 = DEFAULT_MAX_RMS_CH2;
static float s_rest_rms    = DEFAULT_REST_RMS;

static volatile ch2_ctrl_mode_t s_ch2_mode = CH2_CTRL_TINYML;
static volatile float s_ch2_low_rms  = DEFAULT_CH2_LOW_RMS;
static volatile float s_ch2_high_rms = DEFAULT_CH2_HIGH_RMS;
static volatile float s_last_rms2    = DEFAULT_REST_RMS;
static volatile gesture_class_t s_active_gesture = GESTURE_REST;
static gesture_class_t s_ch2_state = GESTURE_REST;
static gesture_class_t s_toggle_next = GESTURE_CLOSE;
static bool s_toggle_active = false;

static float s_current_hand_pos = 0.0f; /*!< 0% = Open, 100% = Close */
static float s_prob_ema[3] = {1.0f, 0.0f, 0.0f};
static gesture_class_t s_stable_gesture = GESTURE_REST;
static gesture_class_t s_history[HISTORY_SIZE];
static int s_hist_idx = 0;

void gesture_classifier_init(void)
{
    s_current_hand_pos = 0.0f;
    s_active_gesture = GESTURE_REST;
    s_ch2_state = GESTURE_REST;
    s_stable_gesture = GESTURE_REST;
    s_prob_ema[0] = 1.0f;
    s_prob_ema[1] = 0.0f;
    s_prob_ema[2] = 0.0f;
    s_toggle_next = GESTURE_CLOSE;
    s_toggle_active = false;
    for (int i = 0; i < HISTORY_SIZE; i++) {
        s_history[i] = GESTURE_REST;
    }
    s_hist_idx = 0;
    ESP_LOGI(TAG, "CH2-Only TinyML + Synthetic Flexor CH1 Initialized (15 C-Trees, EMA+Hysteresis 3/5)");
}

void gesture_classifier_set_activation_limits(float ch1_max_rms, float ch2_max_rms)
{
    if (ch1_max_rms > 50.0f) s_max_rms_ch1 = ch1_max_rms;
    if (ch2_max_rms > 50.0f) s_max_rms_ch2 = ch2_max_rms;
}

void gesture_classifier_set_ch2_mode(ch2_ctrl_mode_t mode)
{
    s_ch2_mode = mode;
    s_ch2_state = GESTURE_REST;
    s_stable_gesture = GESTURE_REST;
    s_prob_ema[0] = 1.0f;
    s_prob_ema[1] = 0.0f;
    s_prob_ema[2] = 0.0f;
    for (int i = 0; i < HISTORY_SIZE; i++) {
        s_history[i] = GESTURE_REST;
    }
    s_hist_idx = 0;
    s_toggle_active = false;
}

ch2_ctrl_mode_t gesture_classifier_get_ch2_mode(void)
{
    return s_ch2_mode;
}

void gesture_classifier_set_ch2_thresholds(float low_rms, float high_rms)
{
    if (low_rms < 10.0f) low_rms = 10.0f;
    if (high_rms < low_rms + 25.0f) high_rms = low_rms + 25.0f;
    s_ch2_low_rms = low_rms;
    s_ch2_high_rms = high_rms;
    if (high_rms * 1.6f > s_max_rms_ch2) {
        s_max_rms_ch2 = high_rms * 1.6f;
        s_max_rms_ch1 = s_max_rms_ch2;
    }
}

void gesture_classifier_get_ch2_thresholds(float *low_rms, float *high_rms)
{
    if (low_rms) *low_rms = s_ch2_low_rms;
    if (high_rms) *high_rms = s_ch2_high_rms;
}

void gesture_classifier_calibrate_ch2_rest(void)
{
    float base = s_last_rms2;
    if (base < 2.0f) base = 2.0f;
    s_rest_rms = base * 1.25f;
    gesture_classifier_set_ch2_thresholds(base + 8.0f, base + 26.0f);
}

gesture_class_t gesture_classifier_get_active_gesture(void)
{
    return s_active_gesture;
}

void gesture_classifier_process(const emg_feature_vector_t *features, gesture_result_t *result)
{
    if (features == NULL || result == NULL) {
        return;
    }

    int64_t t_start = esp_timer_get_time();
    float rms2 = features->ch2.rms;
    s_last_rms2 = rms2;

    gesture_class_t raw_dec = GESTURE_REST;
    float max_prob = 0.90f;

    if (sim_signal_is_enabled() || s_ch2_mode == CH2_CTRL_TINYML) {
        // Trained 15-tree Random Forest (strictly CH2 features [4..7] — ignores CH1 completely)
        float votes[3] = {0.0f, 0.0f, 0.0f};
        semg_gesture_model_predict_proba(features->scaled_int_vector, 8, votes, 3);

        float total_votes = votes[0] + votes[1] + votes[2];
        if (total_votes <= 0.0f) {
            total_votes = 15.0f;
        }

        // Smooth class probabilities with EMA to suppress single-window noise spikes
        for (int c = 0; c < 3; c++) {
            float raw_p = votes[c] / total_votes;
            s_prob_ema[c] += PROB_EMA_ALPHA * (raw_p - s_prob_ema[c]);
            result->probabilities[c] = s_prob_ema[c];
        }

        float second_prob = -1.0f;
        max_prob = s_prob_ema[0];
        raw_dec = GESTURE_REST;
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

        // Confidence + Margin Hysteresis Gate: hold previous state inside noisy boundary zone
        if (raw_dec != s_stable_gesture) {
            if (max_prob < CONF_ENTER_THRESH || (max_prob - second_prob) < MARGIN_ENTER_THRESH) {
                raw_dec = s_stable_gesture;
            }
        }
    } else {
        // Optional threshold fallback (LEVEL or TOGGLE) driven strictly by CH2 RMS
        float t_low = s_ch2_low_rms;
        float t_high = s_ch2_high_rms;
        float t_low_off = t_low * 0.78f;
        float t_high_off = t_high * 0.82f;

        if (s_ch2_mode == CH2_CTRL_TOGGLE) {
            if (!s_toggle_active) {
                if (rms2 >= t_low) {
                    s_toggle_active = true;
                    s_ch2_state = s_toggle_next;
                    s_toggle_next = (s_toggle_next == GESTURE_CLOSE) ? GESTURE_OPEN : GESTURE_CLOSE;
                } else {
                    s_ch2_state = GESTURE_REST;
                }
            } else {
                if (rms2 < t_low_off) {
                    s_toggle_active = false;
                    s_ch2_state = GESTURE_REST;
                }
            }
        } else {
            // CH2_CTRL_LEVEL calibrated to user's real arm: Rest -> REST, Medium (~21) -> CLOSE, Strong (~40) -> OPEN
            if (s_ch2_state == GESTURE_REST) {
                if (rms2 >= t_high) s_ch2_state = GESTURE_OPEN;
                else if (rms2 >= t_low) s_ch2_state = GESTURE_CLOSE;
            } else if (s_ch2_state == GESTURE_CLOSE) {
                if (rms2 >= t_high) s_ch2_state = GESTURE_OPEN;
                else if (rms2 < t_low_off) s_ch2_state = GESTURE_REST;
            } else {
                if (rms2 < t_low_off) s_ch2_state = GESTURE_REST;
                else if (rms2 < t_high_off) s_ch2_state = GESTURE_CLOSE;
            }
        }

        raw_dec = s_ch2_state;

        float margin = 0.0f;
        if (raw_dec == GESTURE_REST) {
            margin = (t_low - rms2) / fmaxf(t_low, 1.0f);
        } else if (raw_dec == GESTURE_OPEN) {
            float ref = (s_ch2_mode == CH2_CTRL_TOGGLE) ? t_low : t_high;
            margin = (rms2 - ref) / fmaxf(ref * 0.6f, 1.0f);
        } else {
            float span = fmaxf(t_high - t_low, 10.0f);
            margin = (rms2 - t_low) / span;
        }
        if (margin < 0.0f) margin = 0.0f;
        if (margin > 1.0f) margin = 1.0f;
        max_prob = 0.78f + 0.20f * margin;

        float rem = (1.0f - max_prob) * 0.5f;
        result->probabilities[0] = (raw_dec == GESTURE_REST)  ? max_prob : rem;
        result->probabilities[1] = (raw_dec == GESTURE_CLOSE) ? max_prob : rem;
        result->probabilities[2] = (raw_dec == GESTURE_OPEN)  ? max_prob : rem;
    }

    result->raw_gesture = raw_dec;

    // 2. Temporal Majority Voting Debounce (3/5 windows, safe-hold on tie)
    s_history[s_hist_idx] = raw_dec;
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
    result->confidence = (sim_signal_is_enabled() || s_ch2_mode == CH2_CTRL_TINYML)
        ? s_prob_ema[final_gesture]
        : max_prob;
    s_active_gesture = final_gesture;

    // 3. Muscle Activation Level (Relative Contraction Power 0.0 - 1.0)
    float act1 = (features->ch1.rms - s_rest_rms) / fmaxf(s_max_rms_ch1 - s_rest_rms, 10.0f);
    float act2 = (features->ch2.rms - s_rest_rms) / fmaxf(s_max_rms_ch2 - s_rest_rms, 10.0f);
    if (act1 < 0.0f) act1 = 0.0f;
    if (act1 > 1.0f) act1 = 1.0f;
    if (act2 < 0.0f) act2 = 0.0f;
    if (act2 > 1.0f) act2 = 1.0f;

    result->activation_ch1 = act1;
    result->activation_ch2 = act2;

    // 4. Proportional Hand Position Kinematics Integration (0.0% to 100.0%)
    if (final_gesture == GESTURE_CLOSE) {
        s_current_hand_pos += fmaxf(act1, act2) * SPEED_RATE_PERCENT;
    } else if (final_gesture == GESTURE_OPEN) {
        s_current_hand_pos -= act2 * SPEED_RATE_PERCENT;
    }
    if (s_current_hand_pos < 0.0f) s_current_hand_pos = 0.0f;
    if (s_current_hand_pos > 100.0f) s_current_hand_pos = 100.0f;

    result->hand_position = s_current_hand_pos;

    int64_t t_end = esp_timer_get_time();
    result->inference_time_us = (uint32_t)(t_end - t_start);
}
