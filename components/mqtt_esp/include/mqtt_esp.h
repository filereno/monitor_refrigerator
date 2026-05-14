#ifndef MQTT_ESP_H
#define MQTT_ESP_H

#include "esp_err.h"

/**
 * @brief Inicializa o cliente MQTT e conecta ao broker.
 * 
 * @return esp_err_t ESP_OK em caso de sucesso.
 */
esp_err_t mqtt_app_start(void);

/**
 * @brief Publica uma mensagem no tópico de telemetria.
 * 
 * @param topic Tópico MQTT.
 * @param data String com o payload (JSON).
 * @return esp_err_t ESP_OK em caso de sucesso.
 */
esp_err_t mqtt_app_publish(const char *topic, const char *data);

#endif // MQTT_ESP_H
