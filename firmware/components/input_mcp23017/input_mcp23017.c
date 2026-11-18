/*
 * Botoes no MCP23017 por I2C (driver i2c_master do ESP-IDF 6). Ver input_mcp23017.h.
 *
 * Registradores com IOCON.BANK = 0 (padrao ao ligar):
 *   IODIRA 0x00 (1 = entrada), IPOLA 0x02 (inversao), GPPUA 0x0C (pull-up 100 kOhm), GPIOA 0x12.
 * A cada quadro le 1 byte (GPIOA). Bit em 0 = botao apertado (ligado ao GND).
 *
 * Falha de leitura (fio solto, chip sem alimentacao) NAO trava o jogo: devolve 0 (nenhum
 * botao) e avisa no log no maximo 1 vez por segundo. Nada de "botao fantasma".
 */
#include "sdkconfig.h"
#include <stdbool.h>
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "input.h"
#include "input_mcp23017.h"

static const char *TAG = "input_mcp23017";

/* a leitura devolve GPA0..GPA7 direto como mascara: a ordem dos botoes tem de bater */
_Static_assert(BTN_UP == 0 && BTN_DOWN == 1 && BTN_LEFT == 2 && BTN_RIGHT == 3 && BTN_A == 4 &&
               BTN_B == 5 && BTN_START == 6 && BTN_SELECT == 7 && BTN_COUNT == 8,
               "GPA0..GPA7 seguem a ordem de input_btn_t");

#define MCP_IODIRA   0x00
#define MCP_IPOLA    0x02
#define MCP_GPPUA    0x0C
#define MCP_GPIOA    0x12
#define TIMEOUT_MS   20

static i2c_master_bus_handle_t s_bus;
static i2c_master_dev_handle_t s_dev;
static bool    s_ok;
static int64_t s_ultimo_aviso_us = -2000000;
static int     s_falhas;

static esp_err_t escreve_reg(uint8_t reg, uint8_t valor)
{
    const uint8_t buf[2] = { reg, valor };
    return i2c_master_transmit(s_dev, buf, sizeof buf, TIMEOUT_MS);
}

static esp_err_t le_reg(uint8_t reg, uint8_t *valor)
{
    return i2c_master_transmit_receive(s_dev, &reg, 1, valor, 1, TIMEOUT_MS);
}

/* Diz quem respondeu no barramento: ajuda a achar A0..A2 errados ou SDA/SCL trocados */
static void varre_barramento(void)
{
    int achados = 0;
    for (uint16_t a = 0x08; a < 0x78; a++) {
        if (i2c_master_probe(s_bus, a, TIMEOUT_MS) == ESP_OK) {
            ESP_LOGW(TAG, "  dispositivo respondeu em 0x%02X", a);
            achados++;
        }
    }
    if (!achados)
        ESP_LOGW(TAG, "  ninguem respondeu: confira 3V3/GND do MCP23017, RESET (pino 18) no 3V3, SDA/SCL trocados");
}

esp_err_t input_mcp23017_init(void)
{
    ESP_RETURN_ON_FALSE(s_bus == NULL, ESP_ERR_INVALID_STATE, TAG, "ja inicializado");
    s_ok = false;

    const i2c_master_bus_config_t bus_cfg = {
        .i2c_port = -1,
        .sda_io_num = CONFIG_INPUT_MCP_PIN_SDA,
        .scl_io_num = CONFIG_INPUT_MCP_PIN_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
#if CONFIG_INPUT_MCP_PULLUP_INTERNO
        .flags.enable_internal_pullup = 1,
#endif
    };
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_cfg, &s_bus), TAG, "i2c_new_master_bus");

    const i2c_device_config_t dev_cfg = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = CONFIG_INPUT_MCP_ADDR,
        .scl_speed_hz = CONFIG_INPUT_MCP_FREQ_HZ,
    };
    ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(s_bus, &dev_cfg, &s_dev), TAG, "i2c_master_bus_add_device");

    if (i2c_master_probe(s_bus, CONFIG_INPUT_MCP_ADDR, TIMEOUT_MS) != ESP_OK) {
        ESP_LOGE(TAG, "MCP23017 nao respondeu em 0x%02X (SDA=%d SCL=%d). Varrendo o barramento:",
                 CONFIG_INPUT_MCP_ADDR, CONFIG_INPUT_MCP_PIN_SDA, CONFIG_INPUT_MCP_PIN_SCL);
        varre_barramento();
        return ESP_ERR_NOT_FOUND;
    }

    /* porta A: tudo entrada, sem inversao, pull-ups ligados */
    ESP_RETURN_ON_ERROR(escreve_reg(MCP_IODIRA, 0xFF), TAG, "IODIRA");
    ESP_RETURN_ON_ERROR(escreve_reg(MCP_IPOLA, 0x00), TAG, "IPOLA");
    ESP_RETURN_ON_ERROR(escreve_reg(MCP_GPPUA, 0xFF), TAG, "GPPUA");

    /* confere: se o GPPUA nao voltou 0xFF, o chip nao e um MCP23017 na BANK 0 */
    uint8_t pu = 0;
    ESP_RETURN_ON_ERROR(le_reg(MCP_GPPUA, &pu), TAG, "le GPPUA");
    ESP_RETURN_ON_FALSE(pu == 0xFF, ESP_ERR_INVALID_RESPONSE, TAG,
                        "GPPUA leu 0x%02X (esperado 0xFF): outro chip no endereco 0x%02X?", pu, CONFIG_INPUT_MCP_ADDR);

    uint8_t porta = 0;
    ESP_RETURN_ON_ERROR(le_reg(MCP_GPIOA, &porta), TAG, "le GPIOA");
    if (porta != 0xFF)
        ESP_LOGW(TAG, "ao ligar, GPIOA = 0x%02X: algum botao apertado ou pino em curto com o GND", porta);

    s_ok = true;
    ESP_LOGI(TAG, "MCP23017 pronto em 0x%02X (SDA=%d SCL=%d, %d Hz)",
             CONFIG_INPUT_MCP_ADDR, CONFIG_INPUT_MCP_PIN_SDA, CONFIG_INPUT_MCP_PIN_SCL, CONFIG_INPUT_MCP_FREQ_HZ);
    return ESP_OK;
}

uint16_t input_mcp23017_read(void)
{
    if (!s_ok) return 0;
    uint8_t porta = 0xFF;
    const esp_err_t err = le_reg(MCP_GPIOA, &porta);
    if (err != ESP_OK) {
        s_falhas++;
        const int64_t agora = esp_timer_get_time();
        if (agora - s_ultimo_aviso_us >= 1000000) {
            ESP_LOGW(TAG, "falha ao ler os botoes (%s), %d falha(s) ate agora", esp_err_to_name(err), s_falhas);
            s_ultimo_aviso_us = agora;
        }
        return 0;
    }
    /* GPA0..GPA7 estao na ordem de input_btn_t: bit em 0 = apertado */
    return (uint16_t)((uint8_t)~porta);
}
