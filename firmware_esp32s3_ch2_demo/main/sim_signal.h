/**
 * @file sim_signal.h
 * @brief Synthetic 2-Channel sEMG Signal Generator for Hardware-Free Firmware Testing
 */

#ifndef SIM_SIGNAL_H_
#define SIM_SIGNAL_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    SIM_MODE_AUTO = 0,  /*!< Cycle REST -> CLOSE -> REST -> OPEN -> REST */
    SIM_MODE_REST = 1,  /*!< Hold REST baseline */
    SIM_MODE_CLOSE = 2, /*!< Hold CLOSE (CH1 Flexor active) */
    SIM_MODE_OPEN = 3   /*!< Hold OPEN (CH2 Extensor active) */
} sim_gesture_mode_t;

void sim_signal_init(bool enabled, sim_gesture_mode_t mode);
void sim_signal_set_enabled(bool enabled);
bool sim_signal_is_enabled(void);
void sim_signal_set_mode(sim_gesture_mode_t mode);
sim_gesture_mode_t sim_signal_get_mode(void);
const char *sim_signal_get_mode_name(void);

/**
 * @brief Generate one 12-bit ADC sample pair (0..4095, biased at 2048 = 1.65V) at 1000 Hz
 */
void sim_signal_next_sample(int *ch1_raw, int *ch2_raw);

/**
 * @brief Synthesize realistic 1000 Hz CH1 sEMG waveform driven by real CH2 & active gesture
 * @param[in] ch2_raw Real 12-bit ADC sample from CH2 (GPIO5)
 * @param[in] active_gesture Current gesture (0=REST, 1=CLOSE, 2=OPEN)
 * @return Synthesized 12-bit ADC sample for CH1 (0..4095)
 */
int sim_signal_synth_ch1_from_ch2(int ch2_raw, int active_gesture);

#ifdef __cplusplus
}
#endif

#endif /* SIM_SIGNAL_H_ */
