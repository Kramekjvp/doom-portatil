/*
 * Botoes num expansor MCP23017 (I2C), porta A: GPA0..GPA7 = CIMA, BAIXO, ESQUERDA, DIREITA,
 * A, B, START, SELECT (mesma ordem de input_btn_t). Cada botao liga o pino ao GND; o
 * pull-up interno do MCP23017 e ligado no init. ADR-0012.
 *
 * Mesma interface do input_gpio: devolve a mascara crua; bordas e repeticao ficam em input.h.
 */
#pragma once
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Configura o barramento e o MCP23017. Se o chip nao responder, devolve erro, imprime o que
 * achou no barramento (varredura de enderecos) e input_mcp23017_read() passa a devolver 0. */
esp_err_t input_mcp23017_init(void);
uint16_t  input_mcp23017_read(void);   /* bit BTN_x = 1 quando apertado */

#ifdef __cplusplus
}
#endif
