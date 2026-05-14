#ifndef SENSORES_ESP_H
#define SENSORES_ESP_H

#include <stdbool.h>

/**
 * @brief Estrutura para armazenar os dados lidos dos sensores.
 */
typedef struct {
    float temperatura_freezer;
    float temperatura_degelo;
    bool status_compressor;
    bool status_resistencia;
    bool porta_1_aberta;
    bool porta_2_aberta;
} sensores_data_t;

/**
 * @brief Inicializa todos os periféricos de sensores (ADC, GPIO).
 */
void sensores_init(void);

/**
 * @brief Realiza a leitura de todos os sensores e preenche a estrutura.
 * 
 * @param data Ponteiro para a estrutura de dados.
 */
void sensores_read_all(sensores_data_t *data);

#endif // SENSORES_ESP_H
