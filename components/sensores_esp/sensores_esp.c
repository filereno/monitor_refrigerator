#include <stdio.h>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_log.h"

#include "sensores_esp.h"

/* Definições de Pinos */
#define PIN_NTC_FREEZER      32 // ADC1_CH4
#define PIN_NTC_DEGELO       33 // ADC1_CH5
#define PIN_ZMPT_COMPRESSOR  34 // ADC1_CH6 (Movido para ADC1 para evitar conflito WiFi)
#define PIN_ZMPT_RESISTENCIA 35 // ADC1_CH7 (Movido para ADC1 para evitar conflito WiFi)
#define PIN_PORTA_1          27
#define PIN_PORTA_2          14

/* Parâmetros NTC */
#define R_SERIE 10000.0   // Resistor de 10k em série
#define NTC_R25 10000.0   // Resistência do NTC a 25C
#define NTC_BETA 3950.0   // Coeficiente Beta
#define T_KELVIN 273.15

/* Handles ADC */
static adc_oneshot_unit_handle_t adc1_handle;
static adc_cali_handle_t adc1_cali_handle = NULL;
static bool do_calibration;

static bool adc_calibration_init(adc_unit_t unit, adc_atten_t atten, adc_cali_handle_t *out_handle)
{
    adc_cali_handle_t handle = NULL;
    esp_err_t ret = ESP_FAIL;
    bool calibrated = false;

#if ADC_CALI_SCHEME_CURVE_FITTING_SUPPORTED
    if (!calibrated) {
        adc_cali_curve_fitting_config_t cali_config = {
            .unit_id = unit,
            .atten = atten,
            .bitwidth = ADC_BITWIDTH_DEFAULT,
        };
        ret = adc_cali_create_scheme_curve_fitting(&cali_config, &handle);
        if (ret == ESP_OK) calibrated = true;
    }
#endif

#if ADC_CALI_SCHEME_LINE_FITTING_SUPPORTED
    if (!calibrated) {
        adc_cali_line_fitting_config_t cali_config = {
            .unit_id = unit,
            .atten = atten,
            .bitwidth = ADC_BITWIDTH_DEFAULT,
        };
        ret = adc_cali_create_scheme_line_fitting(&cali_config, &handle);
        if (ret == ESP_OK) calibrated = true;
    }
#endif

    *out_handle = handle;
    return calibrated;
}

void sensores_init(void)
{
    /* Config ADC1 */
    adc_oneshot_unit_init_cfg_t init_config1 = {
        .unit_id = ADC_UNIT_1,
    };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&init_config1, &adc1_handle));

    adc_oneshot_chan_cfg_t config = {
        .bitwidth = ADC_BITWIDTH_DEFAULT,
        .atten = ADC_ATTEN_DB_12,
    };
    // Canais NTC
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_4, &config)); // GPIO 32
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_5, &config)); // GPIO 33

    // Canais ZMPT (Agora no ADC1)
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_6, &config)); // GPIO 34
    ESP_ERROR_CHECK(adc_oneshot_config_channel(adc1_handle, ADC_CHANNEL_7, &config)); // GPIO 35

    do_calibration = adc_calibration_init(ADC_UNIT_1, ADC_ATTEN_DB_12, &adc1_cali_handle);


    /* Config GPIO Portas */
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_INPUT,
        .pin_bit_mask = (1ULL << PIN_PORTA_1) | (1ULL << PIN_PORTA_2),
        .pull_down_en = 0,
        .pull_up_en = 1, // Ativo baixo (optoacoplador)
    };
    gpio_config(&io_conf);
}

static float ler_temperatura(adc_channel_t channel)
{
    int adc_raw;
    int voltage_mv;
    int soma = 0;
    const int amostras = 10;

    for (int i = 0; i < amostras; i++) {
        adc_oneshot_read(adc1_handle, channel, &adc_raw);
        soma += adc_raw;
    }
    adc_raw = soma / amostras;

    if (do_calibration) {
        adc_cali_raw_to_voltage(adc1_cali_handle, adc_raw, &voltage_mv);
    } else {
        voltage_mv = (adc_raw * 3300) / 4095;
    }

    /* Cálculo de Resistência e Steinhart-Hart */
    if (voltage_mv <= 0) return -99.0;
    float v_out = (float)voltage_mv / 1000.0;
    float r_ntc = R_SERIE * (v_out / (3.3 - v_out));

    float temp;
    temp = r_ntc / NTC_R25;
    temp = log(temp);
    temp /= NTC_BETA;
    temp += 1.0 / (25.0 + T_KELVIN);
    temp = 1.0 / temp;
    temp -= T_KELVIN;

    return temp;
}

static bool detectar_ac(adc_channel_t channel)
{
    /* ZMPT101B gera uma senoide centrada em Vcc/2.
       Detectamos a oscilação verificando a diferença entre min e max em 25ms. */
    int adc_raw;
    int min_val = 4095, max_val = 0;
    
    TickType_t start = xTaskGetTickCount();
    while (xTaskGetTickCount() - start < pdMS_TO_TICKS(25)) {
        adc_oneshot_read(adc1_handle, channel, &adc_raw);
        
        if (adc_raw < min_val) min_val = adc_raw;
        if (adc_raw > max_val) max_val = adc_raw;
    }

    // Se a amplitude for maior que um threshold, AC está presente
    return (max_val - min_val) > 200; 
}

void sensores_read_all(sensores_data_t *data)
{
    data->temperatura_freezer = ler_temperatura(ADC_CHANNEL_4);
    data->temperatura_degelo  = ler_temperatura(ADC_CHANNEL_5);
    
    data->status_compressor = detectar_ac(ADC_CHANNEL_6);
    data->status_resistencia = detectar_ac(ADC_CHANNEL_7);

    // Portas (Ativo baixo com pull-up interno)
    data->porta_1_aberta = !gpio_get_level(PIN_PORTA_1);
    data->porta_2_aberta = !gpio_get_level(PIN_PORTA_2);
}

