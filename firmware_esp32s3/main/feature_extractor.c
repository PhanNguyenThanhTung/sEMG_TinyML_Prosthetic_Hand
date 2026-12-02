/**
 * @file feature_extractor.c
 * @brief Extended Hudgins Time-Domain Feature Extraction Implementation
 */

#include "feature_extractor.h"
#include <math.h>
#include <string.h>
#include "semg_model_universal.h"

#if defined(SEMG_MODEL_FEATURE_COUNT) && SEMG_MODEL_FEATURE_COUNT != 8
#error "Firmware C-tree inference requires exactly 8 exported model features"
#endif

static feature_norm_params_t s_norm = {
    // Legacy fallback only. Newly trained model headers export exact mean/scale.
    .mean = { 45.0f, 35.0f, 1200.0f, 32.0f, 25.0f, 20.0f,   // CH1
              45.0f, 35.0f, 1200.0f, 32.0f, 25.0f, 20.0f }, // CH2
    .std  = { 60.0f, 50.0f, 1800.0f, 20.0f, 18.0f, 18.0f,   // CH1
              60.0f, 50.0f, 1800.0f, 20.0f, 18.0f, 18.0f }, // CH2
    .is_calibrated = false
};

static void compute_single_channel_features(const float *window, hudgins_features_t *f)
{
    float sum_sq = 0.0f;
    float sum_abs = 0.0f;
    float wl = 0.0f;
    float zc = 0.0f;
    float ssc = 0.0f;
    float wamp = 0.0f;

    const float th_zc = (float)CONFIG_THRESHOLD_ZC;
    const float th_ssc = (float)CONFIG_THRESHOLD_SSC;
    const float th_wamp = (float)CONFIG_THRESHOLD_WAMP;

    for (int i = 0; i < CONFIG_WINDOW_SIZE; i++) {
        float val = window[i];
        sum_sq += val * val;
        sum_abs += fabsf(val);

        if (i < CONFIG_WINDOW_SIZE - 1) {
            float next = window[i + 1];
            float diff = fabsf(next - val);
            wl += diff;

            // Zero Crossing
            if ((val * next < 0.0f) && (diff > th_zc)) {
                zc += 1.0f;
            }

            // Willison Amplitude
            if (diff > th_wamp) {
                wamp += 1.0f;
            }
        }

        // Slope Sign Changes
        if (i >= 1 && i < CONFIG_WINDOW_SIZE - 1) {
            float prev = window[i - 1];
            float next = window[i + 1];
            float diff_l = val - prev;
            float diff_r = val - next;
            if ((diff_l * diff_r > 0.0f) && (fabsf(diff_l) > th_ssc || fabsf(diff_r) > th_ssc)) {
                ssc += 1.0f;
            }
        }
    }

    f->rms = sqrtf(sum_sq / (float)CONFIG_WINDOW_SIZE);
    f->mav = sum_abs / (float)CONFIG_WINDOW_SIZE;
    f->wl  = wl;
    f->zc  = zc;
    f->ssc = ssc;
    f->wamp = wamp;
}

void feature_extractor_init(void)
{
#if defined(SEMG_MODEL_FEATURE_COUNT)
    static const int tree_indices[SEMG_MODEL_FEATURE_COUNT] = {0, 1, 2, 3, 6, 7, 8, 9};
    for (int i = 0; i < SEMG_MODEL_FEATURE_COUNT; i++) {
        int raw_idx = tree_indices[i];
        s_norm.mean[raw_idx] = semg_model_feature_mean[i];
        s_norm.std[raw_idx] = semg_model_feature_scale[i];
    }
    s_norm.is_calibrated = true;
#endif
}

void feature_extractor_compute(const float *ch1_window, const float *ch2_window, emg_feature_vector_t *out_features)
{
    if (ch1_window == NULL || ch2_window == NULL || out_features == NULL) {
        return;
    }

    // 1. Compute 6 features for each channel
    compute_single_channel_features(ch1_window, &out_features->ch1);
    compute_single_channel_features(ch2_window, &out_features->ch2);

    // 2. Flatten into 12-element vector
    out_features->raw_vector[0] = out_features->ch1.rms;
    out_features->raw_vector[1] = out_features->ch1.mav;
    out_features->raw_vector[2] = out_features->ch1.wl;
    out_features->raw_vector[3] = out_features->ch1.zc;
    out_features->raw_vector[4] = out_features->ch1.ssc;
    out_features->raw_vector[5] = out_features->ch1.wamp;

    out_features->raw_vector[6] = out_features->ch2.rms;
    out_features->raw_vector[7] = out_features->ch2.mav;
    out_features->raw_vector[8] = out_features->ch2.wl;
    out_features->raw_vector[9] = out_features->ch2.zc;
    out_features->raw_vector[10] = out_features->ch2.ssc;
    out_features->raw_vector[11] = out_features->ch2.wamp;

    // 3. Populate model vector [RMS1, MAV1, WL1, ZC1, RMS2, MAV2, WL2, ZC2]
    static const int tree_indices[8] = {0, 1, 2, 3, 6, 7, 8, 9};
#ifdef SEMG_MODEL_ZSCORE_SCALE
    const float z_scale = (float)SEMG_MODEL_ZSCORE_SCALE;
#else
    const float z_scale = 1.0f;
#endif
    for (int i = 0; i < 8; i++) {
        int idx = tree_indices[i];
        float std_val = (s_norm.std[idx] > 1e-3f) ? s_norm.std[idx] : 1.0f;
        float z_score = ((out_features->raw_vector[idx] - s_norm.mean[idx]) / std_val) * z_scale;
        if (z_score > 32767.0f) z_score = 32767.0f;
        if (z_score < -32767.0f) z_score = -32767.0f;
        out_features->scaled_int_vector[i] = (int16_t)roundf(z_score);
    }
}

void feature_extractor_set_normalization(const float *mean, const float *std)
{
    if (mean != NULL && std != NULL) {
        memcpy(s_norm.mean, mean, sizeof(s_norm.mean));
        memcpy(s_norm.std, std, sizeof(s_norm.std));
        s_norm.is_calibrated = true;
    }
}

void feature_extractor_get_normalization(feature_norm_params_t *params)
{
    if (params != NULL) {
        memcpy(params, &s_norm, sizeof(feature_norm_params_t));
    }
}
