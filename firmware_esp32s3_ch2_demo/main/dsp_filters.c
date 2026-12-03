/**
 * @file dsp_filters.c
 * @brief Digital Signal Processing Implementation (DC Tracking, 50Hz Notch, Sliding Window)
 */

#include "dsp_filters.h"
#include <string.h>
#include <math.h>

/* -------------------------------------------------------------------------- */
/*                         50Hz NOTCH FILTER COEFFICIENTS                     */
/* Fs = 1000 Hz, F0 = 50 Hz, Q = 30.0                                         */
/* -------------------------------------------------------------------------- */
static const float NOTCH_B0 =  0.994876f;
static const float NOTCH_B1 = -1.892367f;
static const float NOTCH_B2 =  0.994876f;
static const float NOTCH_A1 = -1.892367f;
static const float NOTCH_A2 =  0.989752f;

static biquad_filter_t s_notch_ch1;
static biquad_filter_t s_notch_ch2;

/* DC Baseline estimation states (EMA) */
static float s_dc_ch1 = (float)CONFIG_ADC_VREF_CENTER;
static float s_dc_ch2 = (float)CONFIG_ADC_VREF_CENTER;
static const float DC_EMA_ALPHA = 0.002f; /*!< Adapt slowly to retain true muscle frequencies >= 20Hz */

/* Circular sliding window buffer */
static float s_window_ch1[CONFIG_WINDOW_SIZE];
static float s_window_ch2[CONFIG_WINDOW_SIZE];
static uint32_t s_write_idx = 0;
static uint32_t s_samples_in_buffer = 0;
static uint32_t s_stride_counter = 0;

static inline float biquad_process(biquad_filter_t *f, float in)
{
    float out = (f->b0 * in) + (f->b1 * f->x1) + (f->b2 * f->x2) - (f->a1 * f->y1) - (f->a2 * f->y2);
    f->x2 = f->x1;
    f->x1 = in;
    f->y2 = f->y1;
    f->y1 = out;
    return out;
}

void dsp_filters_init(void)
{
    dsp_filters_reset();
}

void dsp_filters_reset(void)
{
    // Initialize Notch filters
    s_notch_ch1.b0 = NOTCH_B0; s_notch_ch1.b1 = NOTCH_B1; s_notch_ch1.b2 = NOTCH_B2;
    s_notch_ch1.a1 = NOTCH_A1; s_notch_ch1.a2 = NOTCH_A2;
    s_notch_ch1.x1 = 0.0f; s_notch_ch1.x2 = 0.0f; s_notch_ch1.y1 = 0.0f; s_notch_ch1.y2 = 0.0f;

    s_notch_ch2.b0 = NOTCH_B0; s_notch_ch2.b1 = NOTCH_B1; s_notch_ch2.b2 = NOTCH_B2;
    s_notch_ch2.a1 = NOTCH_A1; s_notch_ch2.a2 = NOTCH_A2;
    s_notch_ch2.x1 = 0.0f; s_notch_ch2.x2 = 0.0f; s_notch_ch2.y1 = 0.0f; s_notch_ch2.y2 = 0.0f;

    // Reset DC trackers
    s_dc_ch1 = (float)CONFIG_ADC_VREF_CENTER;
    s_dc_ch2 = (float)CONFIG_ADC_VREF_CENTER;

    // Reset window buffer
    memset(s_window_ch1, 0, sizeof(s_window_ch1));
    memset(s_window_ch2, 0, sizeof(s_window_ch2));
    s_write_idx = 0;
    s_samples_in_buffer = 0;
    s_stride_counter = 0;
}

void dsp_filters_process_sample(int16_t ch1_raw, int16_t ch2_raw, float *ch1_clean, float *ch2_clean)
{
    // 1. Update running DC baseline estimate
    s_dc_ch1 += DC_EMA_ALPHA * ((float)ch1_raw - s_dc_ch1);
    s_dc_ch2 += DC_EMA_ALPHA * ((float)ch2_raw - s_dc_ch2);

    // 2. Subtract DC offset to center on 0.0
    float centered1 = (float)ch1_raw - s_dc_ch1;
    float centered2 = (float)ch2_raw - s_dc_ch2;

    // 3. Apply 50Hz Notch filter
    *ch1_clean = biquad_process(&s_notch_ch1, centered1);
    *ch2_clean = biquad_process(&s_notch_ch2, centered2);
}

bool dsp_filters_push_window(float ch1_clean, float ch2_clean)
{
    s_window_ch1[s_write_idx] = ch1_clean;
    s_window_ch2[s_write_idx] = ch2_clean;

    s_write_idx = (s_write_idx + 1) % CONFIG_WINDOW_SIZE;
    if (s_samples_in_buffer < CONFIG_WINDOW_SIZE) {
        s_samples_in_buffer++;
    }

    s_stride_counter++;
    if (s_samples_in_buffer >= CONFIG_WINDOW_SIZE && s_stride_counter >= CONFIG_STEP_SIZE) {
        s_stride_counter = 0;
        return true;
    }

    return false;
}

void dsp_filters_get_window(float *ch1_window, float *ch2_window)
{
    // Reorder circular buffer so index 0 is the oldest sample
    uint32_t head = s_write_idx;
    for (uint32_t i = 0; i < CONFIG_WINDOW_SIZE; i++) {
        uint32_t idx = (head + i) % CONFIG_WINDOW_SIZE;
        ch1_window[i] = s_window_ch1[idx];
        ch2_window[i] = s_window_ch2[idx];
    }
}
