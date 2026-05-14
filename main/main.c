#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "cJSON.h"

#include "wifi_esp.h"
#include "mqtt_esp.h"
#include "sensores_esp.h"

static const char *TAG = "MAIN";

/**
 * @brief Task principal que lê sensores e publica via MQTT.
 */
void telemetry_task(void *pvParameters)
{
    sensores_data_t dados;
    char *json_string = NULL;

    while (1) {
        if (wifi_is_connected()) {
            // 1. Ler Sensores
            sensores_read_all(&dados);

            // 2. Serializar para JSON
            cJSON *root = cJSON_CreateObject();
            cJSON_AddNumberToObject(root, "temperatura_freezer", dados.temperatura_freezer);
            cJSON_AddNumberToObject(root, "temperatura_degelo", dados.temperatura_degelo);
            cJSON_AddBoolToObject(root, "status_compressor", dados.status_compressor);
            cJSON_AddBoolToObject(root, "status_resistencia", dados.status_resistencia);
            cJSON_AddBoolToObject(root, "porta_1_aberta", dados.porta_1_aberta);
            cJSON_AddBoolToObject(root, "porta_2_aberta", dados.porta_2_aberta);

            json_string = cJSON_PrintUnformatted(root);

            // 3. Publicar via MQTT
            ESP_LOGI(TAG, "Publicando Telemetria: %s", json_string);
            mqtt_app_publish("geladeira/telemetria", json_string);

            // Limpeza
            cJSON_Delete(root);
            free(json_string);
        } else {
            ESP_LOGW(TAG, "WiFi desconectado. Aguardando...");
        }

        vTaskDelay(pdMS_TO_TICKS(5000)); // Delay de 5 segundos
    }
}

void app_main(void)
{
    // Inicializa NVS (Necessário para WiFi)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    ESP_LOGI(TAG, "Inicializando Monitor de Geladeira IoT...");

    // Inicializa Componentes
    sensores_init();
    
    if (wifi_init_sta() == ESP_OK) {
        mqtt_app_start();
        
        // Inicia Task de Telemetria
        xTaskCreate(telemetry_task, "telemetry_task", 4096, NULL, 5, NULL);
    } else {
        ESP_LOGE(TAG, "Não foi possível iniciar o WiFi. Reiniciando...");
        esp_restart();
    }
}
