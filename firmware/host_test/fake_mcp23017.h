/*
 * Modelo do MCP23017 ligado ao I2C falso (fake_idf). So a porta A, IOCON.BANK = 0.
 *
 * Eletrica que importa para os botoes: botao apertado puxa o pino ao GND (le 0); pino solto
 * le 1 SO se o pull-up (GPPUA) estiver ligado. Sem pull-up o pino "flutua": o modelo le 0,
 * o pior caso (botao fantasma apertado), para o teste pegar um init que esqueceu o GPPUA.
 */
#pragma once
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    bool     presente;         /* chip ligado no barramento */
    bool     desconectado;     /* fio de SDA/SCL caiu com o jogo rodando: tudo da NACK */
    uint8_t  endereco;         /* 0x20 + A2A1A0 */
    uint8_t  reg[0x16];        /* registradores BANK 0 */
    uint8_t  apertados;        /* bit n = botao em GPAn apertado (ligado ao GND) */
    uint8_t  ponteiro;         /* registrador apontado */
    int      escritas, leituras;
    /* o que o driver configurou no barramento */
    bool     bus_ok;
    int      sda, scl;
    bool     pullup_interno;
    uint32_t freq_hz;
    uint16_t dev_endereco;
} mcp_t;

extern mcp_t g_mcp;

void    mcp_reset_modelo(uint8_t endereco, bool presente);
uint8_t mcp_le_gpioa(void);   /* o que o pino GPIOA devolveria agora */
