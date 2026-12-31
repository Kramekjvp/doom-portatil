/*
 * Teste do modulo ILI9341 SPI (2,8", ADR-0013) SO com GPIO simples ("bit-bang", devagar).
 *
 * Nao usa o periferico SPI nem o esp_lcd. Separa as causas de "tela branca":
 *   - LE o painel pelo fio SDO (MISO): ID e estado de energia. Se responde, o painel esta vivo
 *     e a fiacao de CS/SCK/DC/MOSI chega nele.
 *   - Desenha cores devagar. Se aparecem aqui e nao no firmware -> problema no firmware/SPI rapido.
 *     Se continua branca aqui tambem -> fiacao, alimentacao, pino da placa ou modulo.
 *
 * O firmware ja foi testado no PC (firmware/host_test: test_lcd_spi e test_pinos):
 * com o que o lcd_spi manda, um ILI9341 sairia do branco.
 *
 * Pinos = padroes do firmware (hardware/pinos.md). SDO do modulo -> GPIO 13 (opcional;
 * PIN_SDO -1 pula as leituras). LED do modulo em 3V3, VCC em 5V com J1 aberto.
 */
#include <stdint.h>

#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "lcd_spi_teste";

#define PIN_CS    10
#define PIN_MOSI  11   /* SDI do modulo */
#define PIN_SCK   12
#define PIN_DC    9
#define PIN_RST   14
#define PIN_SDO   13   /* SDO (MISO) do modulo; -1 = nao ligado */

/* 0 = le o painel e desenha cores (teste principal).
 * 1 = caminhada de pinos: um pino por vez ALTO por 10 s para medir com o multimetro.
 *     Pegue sempre no pino DO MODULO (nao na placa): pega fio solto e pino morto (como o GPIO 16). */
#define MODO_CAMINHADA 0

#define ATRASO_US 2    /* meio periodo do SCK: ~250 kHz, imune a fio longo */
#define LARGURA   240
#define ALTURA    320

static void atraso(void) { esp_rom_delay_us(ATRASO_US); }

static void saida(int pin, int nivel)
{
    gpio_reset_pin((gpio_num_t)pin);
    gpio_set_direction((gpio_num_t)pin, GPIO_MODE_OUTPUT);
    gpio_set_level((gpio_num_t)pin, nivel);
}

/* SPI modo 0, MSB primeiro: o painel le o MOSI na SUBIDA do SCK */
static void escreve_byte(uint8_t b)
{
    for (int i = 7; i >= 0; i--) {
        gpio_set_level((gpio_num_t)PIN_MOSI, (b >> i) & 1);
        atraso();
        gpio_set_level((gpio_num_t)PIN_SCK, 1);
        atraso();
        gpio_set_level((gpio_num_t)PIN_SCK, 0);
    }
}

static uint8_t le_byte(void)
{
    uint8_t b = 0;
    for (int i = 0; i < 8; i++) {
        gpio_set_level((gpio_num_t)PIN_SCK, 1);
        atraso();
        b = (uint8_t)((b << 1) | (gpio_get_level((gpio_num_t)PIN_SDO) & 1));
        gpio_set_level((gpio_num_t)PIN_SCK, 0);
        atraso();
    }
    return b;
}

static void comando(uint8_t c, const uint8_t *dados, int n)
{
    gpio_set_level((gpio_num_t)PIN_CS, 0);
    gpio_set_level((gpio_num_t)PIN_DC, 0);
    escreve_byte(c);
    gpio_set_level((gpio_num_t)PIN_DC, 1);
    for (int i = 0; i < n; i++) escreve_byte(dados[i]);
    gpio_set_level((gpio_num_t)PIN_CS, 1);
}

/* Leitura de 1 byte de um registrador (metodo usado pela Adafruit_ILI9341:
 * comando 0xD9 escolhe o indice, depois o registrador e le 8 bits pelo SDO) */
static uint8_t le_reg(uint8_t reg, uint8_t indice)
{
    const uint8_t idx = (uint8_t)(0x10 + indice);
    comando(0xD9, &idx, 1);
    gpio_set_level((gpio_num_t)PIN_CS, 0);
    gpio_set_level((gpio_num_t)PIN_DC, 0);
    escreve_byte(reg);
    gpio_set_level((gpio_num_t)PIN_DC, 1);
    const uint8_t r = le_byte();
    gpio_set_level((gpio_num_t)PIN_CS, 1);
    return r;
}

/* Mesma sequencia de init do firmware (components/lcd_spi/lcd_spi.c) */
typedef struct { uint8_t cmd, len, data[15]; } init_cmd_t;
static const init_cmd_t INIT[] = {
    { 0xEF, 3,  { 0x03, 0x80, 0x02 } },
    { 0xCF, 3,  { 0x00, 0xC1, 0x30 } },
    { 0xED, 4,  { 0x64, 0x03, 0x12, 0x81 } },
    { 0xE8, 3,  { 0x85, 0x00, 0x78 } },
    { 0xCB, 5,  { 0x39, 0x2C, 0x00, 0x34, 0x02 } },
    { 0xF7, 1,  { 0x20 } },
    { 0xEA, 2,  { 0x00, 0x00 } },
    { 0xC0, 1,  { 0x23 } },
    { 0xC1, 1,  { 0x10 } },
    { 0xC5, 2,  { 0x3E, 0x28 } },
    { 0xC7, 1,  { 0x86 } },
    { 0x3A, 1,  { 0x55 } },
    { 0xB1, 2,  { 0x00, 0x13 } },
    { 0xB6, 3,  { 0x08, 0x82, 0x27 } },
    { 0xF2, 1,  { 0x00 } },
    { 0x26, 1,  { 0x01 } },
    { 0xE0, 15, { 0x0F, 0x31, 0x2B, 0x0C, 0x0E, 0x08, 0x4E, 0xF1,
                  0x37, 0x07, 0x10, 0x03, 0x0E, 0x09, 0x00 } },
    { 0xE1, 15, { 0x00, 0x0E, 0x14, 0x03, 0x11, 0x07, 0x31, 0xC1,
                  0x48, 0x08, 0x0F, 0x0C, 0x31, 0x36, 0x0F } },
};

static void identifica(const char *quando)
{
    if (PIN_SDO < 0) return;
    const uint8_t id1 = le_reg(0xD3, 1), id2 = le_reg(0xD3, 2), id3 = le_reg(0xD3, 3);
    const uint8_t pm = le_reg(0x0A, 0), fmt = le_reg(0x0C, 0), mad = le_reg(0x0B, 0);
    ESP_LOGI(TAG, "[%s] ID 0xD3: %02X %02X %02X  (ILI9341 = 00 93 41)", quando, id1, id2, id3);
    ESP_LOGI(TAG, "[%s] energia 0x0A = %02X (apos init esperado 9C: sleep out + display on)", quando, pm);
    ESP_LOGI(TAG, "[%s] pixel 0x0C = %02X (apos init 05 = 16 bits)  MADCTL 0x0B = %02X", quando, fmt, mad);
    if ((id1 == 0x00 && id2 == 0x00 && id3 == 0x00) || (id1 == 0xFF && id2 == 0xFF && id3 == 0xFF))
        ESP_LOGW(TAG, ">> nenhuma resposta: SDO solto, ou o painel nao recebe CS/SCK/MOSI/DC, ou sem alimentacao");
    else if (id2 == 0x93 && id3 == 0x41)
        ESP_LOGI(TAG, ">> painel ILI9341 vivo e a fiacao de comando chega nele");
    else
        ESP_LOGW(TAG, ">> responde, mas nao como ILI9341 (outro controlador? ST7789 / ILI9341V?)");
}

static void inicializa_tela(void)
{
    gpio_set_level((gpio_num_t)PIN_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(5));
    gpio_set_level((gpio_num_t)PIN_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(20));
    gpio_set_level((gpio_num_t)PIN_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(150));

    identifica("antes do init");

    comando(0x01, NULL, 0);
    vTaskDelay(pdMS_TO_TICKS(150));
    for (size_t i = 0; i < sizeof INIT / sizeof INIT[0]; i++) comando(INIT[i].cmd, INIT[i].data, INIT[i].len);
    const uint8_t madctl = 0x48;
    comando(0x36, &madctl, 1);
    comando(0x11, NULL, 0);
    vTaskDelay(pdMS_TO_TICKS(120));
    comando(0x29, NULL, 0);
    vTaskDelay(pdMS_TO_TICKS(20));

    identifica("depois do init");
}

static void preenche(uint16_t cor)
{
    const uint8_t ca[4] = { 0, 0, (LARGURA - 1) >> 8, (LARGURA - 1) & 0xFF };
    const uint8_t pa[4] = { 0, 0, (ALTURA - 1) >> 8, (ALTURA - 1) & 0xFF };
    comando(0x2A, ca, 4);
    comando(0x2B, pa, 4);
    gpio_set_level((gpio_num_t)PIN_CS, 0);
    gpio_set_level((gpio_num_t)PIN_DC, 0);
    escreve_byte(0x2C);
    gpio_set_level((gpio_num_t)PIN_DC, 1);
    for (int i = 0; i < LARGURA * ALTURA; i++) {
        escreve_byte((uint8_t)(cor >> 8));
        escreve_byte((uint8_t)(cor & 0xFF));
    }
    gpio_set_level((gpio_num_t)PIN_CS, 1);
}

static void caminhada(void)
{
    static const struct { const char *nome; int pin; } P[5] = {
        { "CS", PIN_CS }, { "SDI/MOSI", PIN_MOSI }, { "SCK", PIN_SCK }, { "DC", PIN_DC }, { "RESET", PIN_RST },
    };
    for (;;) {
        for (int i = 0; i < 5; i++) gpio_set_level((gpio_num_t)P[i].pin, 0);
        ESP_LOGI(TAG, "CAMINHADA: todos BAIXOS por 5 s (esperado ~0 V em todos)");
        vTaskDelay(pdMS_TO_TICKS(5000));
        for (int i = 0; i < 5; i++) {
            gpio_set_level((gpio_num_t)P[i].pin, 1);
            ESP_LOGI(TAG, "ALTO agora: %s (GPIO %d) -> meca no pino do MODULO, esperado ~3,3 V", P[i].nome, P[i].pin);
            vTaskDelay(pdMS_TO_TICKS(10000));
            gpio_set_level((gpio_num_t)P[i].pin, 0);
        }
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "pinos: CS=%d SDI=%d SCK=%d DC=%d RESET=%d SDO=%d", PIN_CS, PIN_MOSI, PIN_SCK, PIN_DC, PIN_RST, PIN_SDO);
    saida(PIN_CS, 1);
    saida(PIN_MOSI, 0);
    saida(PIN_SCK, 0);
    saida(PIN_DC, 1);
    saida(PIN_RST, 1);
    if (PIN_SDO >= 0) {
        gpio_reset_pin((gpio_num_t)PIN_SDO);
        gpio_set_direction((gpio_num_t)PIN_SDO, GPIO_MODE_INPUT);
        gpio_set_pull_mode((gpio_num_t)PIN_SDO, GPIO_PULLDOWN_ONLY);   /* solto le 00, nao lixo */
    }

    if (MODO_CAMINHADA) caminhada();   /* nao retorna */

    inicializa_tela();
    ESP_LOGI(TAG, "init enviado; cores em sequencia (cada uma leva alguns segundos neste modo lento)");
    static const struct { const char *nome; uint16_t cor; } CORES[] = {
        { "vermelho", 0xF800 }, { "verde", 0x07E0 }, { "azul", 0x001F }, { "preto", 0x0000 },
    };
    for (;;) {
        for (size_t i = 0; i < sizeof CORES / sizeof CORES[0]; i++) {
            ESP_LOGI(TAG, "preenchendo: %s", CORES[i].nome);
            preenche(CORES[i].cor);
            vTaskDelay(pdMS_TO_TICKS(1500));
        }
        identifica("depois das cores");
    }
}
