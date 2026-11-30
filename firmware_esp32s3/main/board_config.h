/**
 * @file board_config.h
 * @brief Board Pinout and System Parameter Configuration for sEMG BioHand
 *
 * Hardware Target: ESP32-S3-WROOM-1 (Dual-core Xtensa LX7 @ 240MHz)
 * Project: 2-Channel sEMG Acquisition & Gesture Recognition (TinyML)
 */

#ifndef BOARD_CONFIG_H_
#define BOARD_CONFIG_H_

#include <stdint.h>
#include "esp_adc/adc_oneshot.h"
#include "soc/gpio_num.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================== */
/*                      1. HARDWARE GPIO PIN CONFIGURATION                    */
/* ========================================================================== */

/**
 * @brief sEMG Analog Input Channels (ESP32-S3 ADC1)
 * CH1: Flexor Carpi Radialis / Flexor Digitorum (Cơ gấp - Bắt cử chỉ NẮM TAY)
 * CH2: Extensor Digitorum Communis (Cơ duỗi - Bắt cử chỉ XÒE TAY)
 */
#define CONFIG_EMG_CH1_GPIO             4               /*!< GPIO 4 -> ADC1_CH3 */
#define CONFIG_EMG_CH1_ADC_UNIT         ADC_UNIT_1
#define CONFIG_EMG_CH1_ADC_CHANNEL      ADC_CHANNEL_3

#define CONFIG_EMG_CH2_GPIO             5               /*!< GPIO 5 -> ADC1_CH4 */
#define CONFIG_EMG_CH2_ADC_UNIT         ADC_UNIT_1
#define CONFIG_EMG_CH2_ADC_CHANNEL      ADC_CHANNEL_4

#define CONFIG_ADC_ATTENUATION          ADC_ATTEN_DB_12 /*!< 0V - 3.3V full scale */
#define CONFIG_ADC_BITWIDTH             ADC_BITWIDTH_12 /*!< 12-bit (0 - 4095) */

/**
 * @brief Built-in synthetic sEMG test signal mode (for testing without analog AFE PCB)
 * Set to 0 when real analog front-end PCB is connected to GPIO4/GPIO5,
 * or toggle live via UART commands: MODE,SIM / MODE,ADC.
 */
#define CONFIG_SIM_DEFAULT_ENABLED      0

/**
 * @brief Optional status LED indicators
 * Current SnapEDA hardware leaves GPIO15/GPIO16/GPIO17 unconnected.
 * Keep LED control disabled until LEDs exist in schematic and PCB.
 */
#define CONFIG_STATUS_LEDS_ENABLED      0
#define CONFIG_LED_REST_GPIO            GPIO_NUM_NC
#define CONFIG_LED_OPEN_GPIO            GPIO_NUM_NC
#define CONFIG_LED_CLOSE_GPIO           GPIO_NUM_NC

/**
 * @brief UART Communication Settings (Serial Stream to PC / 3D Hand Simulator)
 */
#define CONFIG_UART_PORT_NUM            UART_NUM_0
#define CONFIG_UART_BAUD_RATE           115200          /*!< 115200 bps (standard) or 921600 */
#define CONFIG_UART_TX_PIN              43              /*!< Default USB-UART TX */
#define CONFIG_UART_RX_PIN              44              /*!< Default USB-UART RX */

/* ========================================================================== */
/*                      2. SAMPLING & DSP PARAMETERS                          */
/* ========================================================================== */

#define CONFIG_SAMPLING_RATE_HZ         1000            /*!< 1000 Hz (1 ms per sample) */
#define CONFIG_SAMPLING_INTERVAL_US     1000            /*!< 1000 microseconds */
#define CONFIG_NUM_CHANNELS             2               /*!< 2 independent sEMG channels */

/**
 * @brief Sliding Window Segmentation
 * Length: 200 ms (200 samples @ 1000 Hz)
 * Stride:  50 ms (50 samples @ 1000 Hz) -> 20 inferences/second, 75% overlap
 */
#define CONFIG_WINDOW_SIZE              200             /*!< Window length (samples) */
#define CONFIG_STEP_SIZE                50              /*!< Step size / stride (samples) */

/**
 * @brief ADC Mid-scale DC bias offset
 * INA333 + MCP6004 outputs are biased at VREF = 1.65V
 * 1.65V on 12-bit ADC (3.3V reference) corresponds to 2048 LSB.
 */
#define CONFIG_ADC_VREF_CENTER          2048

/**
 * @brief Extended Hudgins Feature Extraction Thresholds
 * Tuned for 294x AFE gain (R5/R10 = 8.2k, R21/R29 = 4.7k, R23/R30 = 100k)
 */
#define CONFIG_THRESHOLD_ZC             15               /*!< Deadband for Zero Crossing */
#define CONFIG_THRESHOLD_SSC            15               /*!< Deadband for Slope Sign Changes */
#define CONFIG_THRESHOLD_WAMP           24              /*!< Threshold for Willison Amplitude */

#define CONFIG_NUM_FEATURES_PER_CH      6               /*!< RMS, MAV, WL, ZC, SSC, WAMP */
#define CONFIG_TOTAL_FEATURES           12              /*!< 6 features * 2 channels */

/* ========================================================================== */
/*                      3. TINYML GESTURE CLASSES                             */
/* ========================================================================== */

typedef enum {
    GESTURE_REST  = 0,  /*!< Bàn tay thả lỏng (Rest / Relax) */
    GESTURE_CLOSE = 1,  /*!< Bàn tay nắm chặt (Close / Fist) */
    GESTURE_OPEN  = 2,  /*!< Bàn tay xòe căng (Open / Extend) */
    GESTURE_COUNT = 3
} gesture_class_t;

/**
 * @brief Telemetry stream mode
 */
typedef enum {
    TELEMETRY_MODE_CMD = 0,     /*!< CMD,<GESTURE>,<CONF>,<POS>,<ACT1>,<ACT2>\n */
    TELEMETRY_MODE_JSON = 1,    /*!< JSON Lines: {"type":"telemetry",...}\n */
    TELEMETRY_MODE_RAW = 2      /*!< Batched 1000Hz raw ADC stream: RAWB,<ts>,<hex>\n */
} telemetry_mode_t;

/* ========================================================================== */
/*                      4. FREERTOS TASK ALLOCATION                           */
/* ========================================================================== */

#define TASK_SAMPLING_CORE              0               /*!< Core 0: High priority ADC sampling */
#define TASK_SAMPLING_PRIO              10
#define TASK_SAMPLING_STACK_SIZE        4096

#define TASK_DSP_CORE                   1               /*!< Core 1: DSP, TinyML Inference */
#define TASK_DSP_PRIO                   8
#define TASK_DSP_STACK_SIZE             8192

#define TASK_TELEMETRY_CORE             0               /*!< Core 0: Communication */
#define TASK_TELEMETRY_PRIO             5
#define TASK_TELEMETRY_STACK_SIZE       4096

#ifdef __cplusplus
}
#endif

#endif /* BOARD_CONFIG_H_ */
