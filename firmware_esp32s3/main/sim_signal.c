/**
 * @file sim_signal.c
 * @brief Synthetic 2-Channel sEMG Signal Generator (12-bit ADC scale, VREF=1.65V)
 */

#include "sim_signal.h"
#include <math.h>
#include "board_config.h"

static volatile bool s_sim_enabled = false;
static volatile sim_gesture_mode_t s_sim_mode = SIM_MODE_AUTO;
static uint32_t s_sample_tick = 0;
static uint32_t s_rng_state = 0x13572468u;

typedef struct {
    float x1, x2;
    float y1, y2;
} sim_bp_t;

static sim_bp_t s_bp1 = {0};
static sim_bp_t s_bp2 = {0};

static inline float fast_rand_bipolar(void)
{
    // Sum of 3 uniforms in [-1, 1] approximates Gaussian noise with std ~ 1.0
    float sum = 0.0f;
    for (int i = 0; i < 3; i++) {
        uint32_t x = s_rng_state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        s_rng_state = x;
        float u = ((float)(x & 0xFFFFu) / 32767.5f) - 1.0f;
        sum += u;
    }
    return sum;
}

static inline float bandpass_step(sim_bp_t *bp, float in)
{
    // 2nd-order IIR bandpass centered around ~110 Hz @ Fs=1000 Hz
    const float b0 = 0.4208f;
    const float a1 = -1.0315f;
    const float a2 = 0.3695f;
    float out = b0 * (in - bp->x2) - a1 * bp->y1 - a2 * bp->y2;
    bp->x2 = bp->x1;
    bp->x1 = in;
    bp->y2 = bp->y1;
    bp->y1 = out;
    return out;
}

static int clamp_adc12(float v)
{
    int iv = (int)lroundf(v);
    if (iv < 0) iv = 0;
    if (iv > 4095) iv = 4095;
    return iv;
}

void sim_signal_init(bool enabled, sim_gesture_mode_t mode)
{
    s_sim_enabled = enabled;
    s_sim_mode = mode;
    s_sample_tick = 0;
    s_bp1 = (sim_bp_t){0};
    s_bp2 = (sim_bp_t){0};
}

void sim_signal_set_enabled(bool enabled)
{
    s_sim_enabled = enabled;
}

bool sim_signal_is_enabled(void)
{
    return s_sim_enabled;
}

void sim_signal_set_mode(sim_gesture_mode_t mode)
{
    s_sim_mode = mode;
}

sim_gesture_mode_t sim_signal_get_mode(void)
{
    return s_sim_mode;
}

const char *sim_signal_get_mode_name(void)
{
    switch (s_sim_mode) {
        case SIM_MODE_AUTO:  return "AUTO";
        case SIM_MODE_REST:  return "REST";
        case SIM_MODE_CLOSE: return "CLOSE";
        case SIM_MODE_OPEN:  return "OPEN";
        default:             return "AUTO";
    }
}

void sim_signal_next_sample(int *ch1_raw, int *ch2_raw)
{
    sim_gesture_mode_t mode = s_sim_mode;
    float ch1_amp = 25.0f;
    float ch2_amp = 25.0f;

    if (mode == SIM_MODE_AUTO) {
        uint32_t phase_ms = s_sample_tick % 14000u;
        if (phase_ms < 3000u) {
            ch1_amp = 25.0f;
            ch2_amp = 25.0f;
        } else if (phase_ms < 6500u) {
            ch1_amp = 850.0f;
            ch2_amp = 130.0f;
        } else if (phase_ms < 8500u) {
            ch1_amp = 25.0f;
            ch2_amp = 25.0f;
        } else if (phase_ms < 12000u) {
            ch1_amp = 130.0f;
            ch2_amp = 850.0f;
        } else {
            ch1_amp = 25.0f;
            ch2_amp = 25.0f;
        }
    } else if (mode == SIM_MODE_CLOSE) {
        ch1_amp = 850.0f;
        ch2_amp = 130.0f;
    } else if (mode == SIM_MODE_OPEN) {
        ch1_amp = 130.0f;
        ch2_amp = 850.0f;
    }

    // 50Hz mains hum component (20 samples per period @ 1kHz) to test DSP notch filter
    float phase_50 = 6.2831853f * 50.0f * ((float)(s_sample_tick % 20u) / 1000.0f);
    float hum = 30.0f * sinf(phase_50);

    float emg1 = bandpass_step(&s_bp1, fast_rand_bipolar()) * (ch1_amp * 0.45f);
    float emg2 = bandpass_step(&s_bp2, fast_rand_bipolar()) * (ch2_amp * 0.45f);
    float noise1 = fast_rand_bipolar() * 14.0f;
    float noise2 = fast_rand_bipolar() * 14.0f;

    // Centered at VREF=2048 (1.65V) + small realistic offset to exercise DC tracker
    float v1 = (float)CONFIG_ADC_VREF_CENTER + 24.0f + emg1 + noise1 + hum;
    float v2 = (float)CONFIG_ADC_VREF_CENTER - 18.0f + emg2 + noise2 + hum;

    s_sample_tick++;

    if (ch1_raw) *ch1_raw = clamp_adc12(v1);
    if (ch2_raw) *ch2_raw = clamp_adc12(v2);
}
