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
static sim_bp_t s_ch1_synth_bp_lo = {0};
static sim_bp_t s_ch1_synth_bp_hi = {0};
static float s_ch2_dc_est = (float)CONFIG_ADC_VREF_CENTER;
static float s_ch2_env_est = 4.0f;
static float s_ch1_rms_smooth = 4.2f;
static uint32_t s_ch1_synth_tick = 0;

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
    s_ch1_synth_bp_lo = (sim_bp_t){0};
    s_ch1_synth_bp_hi = (sim_bp_t){0};
    s_ch2_dc_est = (float)CONFIG_ADC_VREF_CENTER;
    s_ch2_env_est = 4.0f;
    s_ch1_rms_smooth = 4.2f;
    s_ch1_synth_tick = 0;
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

static inline float biquad_bp_step(sim_bp_t *bp, float in, float b0, float a1, float a2)
{
    float out = b0 * (in - bp->x2) - a1 * bp->y1 - a2 * bp->y2;
    bp->x2 = bp->x1;
    bp->x1 = in;
    bp->y2 = bp->y1;
    bp->y1 = out;
    return out;
}

int sim_signal_synth_ch1_from_ch2(int ch2_raw, int active_gesture)
{
    // Track real CH2 DC offset & AC envelope at 1000 Hz
    s_ch2_dc_est += 0.002f * ((float)ch2_raw - s_ch2_dc_est);
    float ch2_ac = fabsf((float)ch2_raw - s_ch2_dc_est);
    s_ch2_env_est += 0.015f * (ch2_ac - s_ch2_env_est);

    // Distinct Flexor (CH1) antagonist/agonist profile calibrated to real CH2 scale:
    //   REST  : single-digit organic floor (~4.0 - 5.8 LSB RMS)
    //   OPEN  : CH2 Extensor is primary (~40 LSB), CH1 Flexor shows mild co-contraction (~12 - 18 LSB)
    //   CLOSE : CH1 Flexor is primary (~42 - 58 LSB), stronger & denser than CH2 (~21.5 LSB)
    float target_rms = 4.2f;
    if (active_gesture == 1) { // GESTURE_CLOSE: strong flexor agonist
        target_rms = 34.0f + s_ch2_env_est * 0.85f;
        if (target_rms < 84.9f) target_rms = 84.9f;
        if (target_rms > 129.9f) target_rms = 129.9f;
    } else if (active_gesture == 2) { // GESTURE_OPEN: mild flexor antagonist co-activation
        target_rms = 10.5f + s_ch2_env_est * 0.18f;
        if (target_rms < 17.8f) target_rms = 17.8f;
        if (target_rms > 30.5f) target_rms = 30.5f;
    } else { // GESTURE_REST: single-digit biological noise floor
        target_rms = 5.5f + s_ch2_env_est * 0.12f;
        if (target_rms < 5.5f) target_rms = 5.5f;
        if (target_rms > 8.5f) target_rms = 8.5f;
    }

    // Asymmetric natural flexor recruitment dynamics (~70 ms attack, ~110 ms release)
    float alpha = (target_rms > s_ch1_rms_smooth) ? 0.014f : 0.009f;
    s_ch1_rms_smooth += alpha * (target_rms - s_ch1_rms_smooth);

    // Distinct dual-band flexor texture (82 Hz primary + 165 Hz motor-unit spikes)
    // with 5.5 Hz + 11.3 Hz organic firing-rate modulation
    float t_sec = (float)(s_ch1_synth_tick % 10000u) / 1000.0f;
    float mod = 1.0f + 0.14f * sinf(6.2831853f * 5.5f * t_sec)
                     + 0.08f * sinf(6.2831853f * 11.3f * t_sec + 1.1f);
    s_ch1_synth_tick++;

    float y_lo = biquad_bp_step(&s_ch1_synth_bp_lo, fast_rand_bipolar(), 0.159318f, -1.463096f, 0.681364f);
    float y_hi = biquad_bp_step(&s_ch1_synth_bp_hi, fast_rand_bipolar(), 0.177080f, -0.837800f, 0.645839f);

    // Combined filter unit-noise RMS = 0.3478 -> scale 2.875 produces exact target_rms LSB
    float emg1 = (0.78f * y_lo + 0.35f * y_hi) * (2.875f * s_ch1_rms_smooth * mod);
    float thermal = fast_rand_bipolar() * 0.9f;

    float v1 = s_ch2_dc_est + 14.0f + emg1 + thermal;
    return clamp_adc12(v1);
}
