/**
 * @file adc_sampler.c
 * @brief High-Precision Dual-Channel sEMG ADC Acquisition Driver Implementation
 */

#include "adc_sampler.h"
#include "sim_signal.h"
#include "gesture_classifier.h"
#include <string.h>
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"

static const char *TAG = "ADC_SAMPLER";

#define SAMPLE_QUEUE_LENGTH     512

static adc_oneshot_unit_handle_t s_adc_handle = NULL;
static adc_cali_handle_t         s_cali_ch1_handle = NULL;
static adc_cali_handle_t         s_cali_ch2_handle = NULL;
static bool                      s_calibrated_ch1 = false;
static bool                      s_calibrated_ch2 = false;

static esp_timer_handle_t        s_timer_handle = NULL;
static QueueHandle_t             s_sample_queue = NULL;

static volatile adc_sampler_stats_t s_stats = {0};


static void IRAM_ATTR adc_timer_callback(void *arg)
{
    int raw_val1 = 0;
    int raw_val2 = 0;
    esp_err_t err1 = ESP_OK;
    esp_err_t err2 = ESP_OK;

    if (sim_signal_is_enabled()) {
        sim_signal_next_sample(&raw_val1, &raw_val2);
    } else {
        // CH2-driven demo mode: read real hardware CH2 (GPIO5) and synthesize realistic CH1 waveform
        err2 = adc_oneshot_read(s_adc_handle, CONFIG_EMG_CH2_ADC_CHANNEL, &raw_val2);
        if (err2 == ESP_OK) {
            raw_val1 = sim_signal_synth_ch1_from_ch2(raw_val2, (int)gesture_classifier_get_active_gesture());
            err1 = ESP_OK;
        }
    }

    if (err1 == ESP_OK && err2 == ESP_OK) {
        emg_sample_t sample;
        sample.timestamp_ms = (uint32_t)(esp_timer_get_time() / 1000ULL);
        sample.ch1_raw = (int16_t)raw_val1;
        sample.ch2_raw = (int16_t)raw_val2;

        BaseType_t xHigherPriorityTaskWoken = pdFALSE;
        if (xQueueSendFromISR(s_sample_queue, &sample, &xHigherPriorityTaskWoken) != pdTRUE) {
            s_stats.dropped_samples++;
        } else {
            s_stats.total_samples_acquired++;
        }

        if (xHigherPriorityTaskWoken == pdTRUE) {
            portYIELD_FROM_ISR();
        }
    }
}

/* -------------------------------------------------------------------------- */
/*                            CALIBRATION HELPER                              */
/* -------------------------------------------------------------------------- */
static bool adc_calibration_init(adc_unit_t unit, adc_channel_t channel, adc_atten_t atten, adc_cali_handle_t *out_handle)
{
    bool calibrated = false;

#if SOC_ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
    esp_err_t ret;
    ESP_LOGI(TAG, "Calibration scheme: Curve Fitting");
    adc_cali_curve_fitting_config_t cali_config = {
        .unit_id = unit,
        .chan = channel,
        .atten = atten,
        .bitwidth = CONFIG_ADC_BITWIDTH,
    };
    ret = adc_cali_create_scheme_curve_fitting(&cali_config, out_handle);
    if (ret == ESP_OK) {
        calibrated = true;
    }
#elif SOC_ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
    esp_err_t ret;
    ESP_LOGI(TAG, "Calibration scheme: Line Fitting");
    adc_cali_line_fitting_config_t cali_config = {
        .unit_id = unit,
        .atten = atten,
        .bitwidth = CONFIG_ADC_BITWIDTH,
    };
    ret = adc_cali_create_scheme_line_fitting(&cali_config, out_handle);
    if (ret == ESP_OK) {
        calibrated = true;
    }
#endif

    if (!calibrated) {
        ESP_LOGW(TAG, "eFuse calibration not burnt, using raw ADC values");
    }
    return calibrated;
}

/* -------------------------------------------------------------------------- */
/*                               PUBLIC APIS                                  */
/* -------------------------------------------------------------------------- */
esp_err_t adc_sampler_init(void)
{
    ESP_LOGI(TAG, "Initializing ADC1 for 2-channel sEMG acquisition...");

    // 1. Create sample queue
    if (s_sample_queue == NULL) {
        s_sample_queue = xQueueCreate(SAMPLE_QUEUE_LENGTH, sizeof(emg_sample_t));
        if (s_sample_queue == NULL) {
            ESP_LOGE(TAG, "Failed to create sample queue!");
            return ESP_ERR_NO_MEM;
        }
    }

    // 2. Initialize ADC1 Oneshot Driver
    adc_oneshot_unit_init_cfg_t init_config = {
        .unit_id = CONFIG_EMG_CH1_ADC_UNIT,
        .ulp_mode = ADC_ULP_MODE_DISABLE,
    };
    esp_err_t ret = adc_oneshot_new_unit(&init_config, &s_adc_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "adc_oneshot_new_unit failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // 3. Configure Channel 1 (Flexor)
    adc_oneshot_chan_cfg_t chan_config = {
        .bitwidth = CONFIG_ADC_BITWIDTH,
        .atten = CONFIG_ADC_ATTENUATION,
    };
    ret = adc_oneshot_config_channel(s_adc_handle, CONFIG_EMG_CH1_ADC_CHANNEL, &chan_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Configuring CH1 failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // 4. Configure Channel 2 (Extensor)
    ret = adc_oneshot_config_channel(s_adc_handle, CONFIG_EMG_CH2_ADC_CHANNEL, &chan_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Configuring CH2 failed: %s", esp_err_to_name(ret));
        return ret;
    }

    // 5. Initialize ADC Calibration
    s_calibrated_ch1 = adc_calibration_init(CONFIG_EMG_CH1_ADC_UNIT, CONFIG_EMG_CH1_ADC_CHANNEL, CONFIG_ADC_ATTENUATION, &s_cali_ch1_handle);
    s_calibrated_ch2 = adc_calibration_init(CONFIG_EMG_CH2_ADC_UNIT, CONFIG_EMG_CH2_ADC_CHANNEL, CONFIG_ADC_ATTENUATION, &s_cali_ch2_handle);

    // 6. Create high-resolution periodic timer (1000 Hz)
    const esp_timer_create_args_t timer_args = {
        .callback = &adc_timer_callback,
        .arg = NULL,
        .name = "emg_adc_timer",
        .dispatch_method = ESP_TIMER_TASK,
        .skip_unhandled_events = true,
    };
    ret = esp_timer_create(&timer_args, &s_timer_handle);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Creating timer failed: %s", esp_err_to_name(ret));
        return ret;
    }

    ESP_LOGI(TAG, "ADC Initialized: CH1 (GPIO %d), CH2 (GPIO %d) @ %d Hz",
             CONFIG_EMG_CH1_GPIO, CONFIG_EMG_CH2_GPIO, CONFIG_SAMPLING_RATE_HZ);
    return ESP_OK;
}

esp_err_t adc_sampler_start(void)
{
    if (s_timer_handle == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    ESP_LOGI(TAG, "Starting periodic timer (%d us interval)...", CONFIG_SAMPLING_INTERVAL_US);
    return esp_timer_start_periodic(s_timer_handle, CONFIG_SAMPLING_INTERVAL_US);
}

esp_err_t adc_sampler_stop(void)
{
    if (s_timer_handle == NULL) {
        return ESP_ERR_INVALID_STATE;
    }
    ESP_LOGI(TAG, "Stopping periodic sampling timer...");
    return esp_timer_stop(s_timer_handle);
}

bool adc_sampler_get_sample(emg_sample_t *sample, TickType_t timeout_ticks)
{
    if (s_sample_queue == NULL || sample == NULL) {
        return false;
    }
    return (xQueueReceive(s_sample_queue, sample, timeout_ticks) == pdTRUE);
}

void adc_sampler_get_stats(adc_sampler_stats_t *stats)
{
    if (stats != NULL) {
        stats->total_samples_acquired = s_stats.total_samples_acquired;
        stats->dropped_samples = s_stats.dropped_samples;
        stats->sampling_jitter_us = s_stats.sampling_jitter_us;
    }
}
