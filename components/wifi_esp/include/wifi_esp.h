#ifndef WIFI_ESP_H
#define WIFI_ESP_H

#include "esp_err.h"

/**
 * @brief Inicializa o WiFi em modo Station e gerencia conexões/reconexões.
 * 
 * @return esp_err_t ESP_OK em caso de sucesso.
 */
esp_err_t wifi_init_sta(void);

/**
 * @brief Verifica se o WiFi está conectado.
 * 
 * @return true Se conectado.
 * @return false Se desconectado.
 */
bool wifi_is_connected(void);

#endif // WIFI_ESP_H
