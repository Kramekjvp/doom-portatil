/* Implementacao da imitacao do IDF: ver fake_idf.h. Liga o "barramento" ao modelo do ILI9341. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "fake_idf.h"
#include "../fake_ili9341.h"

fake_idf_t g_fake;

struct fake_sem { int dado; };
struct fake_io  { int unico; };
static struct fake_sem s_sem;
static struct fake_io  s_io;

void fake_idf_reset(void)
{
    const bool verboso = g_fake.log_verboso;
    free(g_fake.dma_buf);
    memset(&g_fake, 0, sizeof g_fake);
    g_fake.log_verboso = verboso;
    for (int i = 0; i < FAKE_MAX_PINOS; i++) g_fake.nivel[i] = -1;
    s_sem.dado = 0;
}

const char *esp_err_to_name(esp_err_t e)
{
    switch (e) {
    case ESP_OK: return "ESP_OK";
    case ESP_ERR_NO_MEM: return "ESP_ERR_NO_MEM";
    case ESP_ERR_INVALID_ARG: return "ESP_ERR_INVALID_ARG";
    case ESP_ERR_INVALID_STATE: return "ESP_ERR_INVALID_STATE";
    case ESP_ERR_TIMEOUT: return "ESP_ERR_TIMEOUT";
    case ESP_ERR_NOT_FOUND: return "ESP_ERR_NOT_FOUND";
    case ESP_ERR_INVALID_RESPONSE: return "ESP_ERR_INVALID_RESPONSE";
    default: return "ESP_FAIL";
    }
}

void fake_log(char nivel, const char *tag, const char *fmt, ...)
{
    if (nivel == 'E') g_fake.erros_log++;
    if (nivel == 'W') g_fake.avisos_log++;
    if (!g_fake.log_verboso && nivel != 'E') return;
    va_list ap;
    va_start(ap, fmt);
    printf("      [%c %s] ", nivel, tag);
    vprintf(fmt, ap);
    printf("\n");
    va_end(ap);
}

void *heap_caps_malloc(size_t n, uint32_t caps)
{
    free(g_fake.dma_buf);
    g_fake.dma_buf = malloc(n);
    g_fake.dma_len = n;
    g_fake.dma_caps = caps;
    return g_fake.dma_buf;
}

int64_t esp_timer_get_time(void) { return (int64_t)g_fake.agora_ms * 1000; }

/* ---- FreeRTOS ---- */
void vTaskDelay(TickType_t t) { g_fake.agora_ms += t; }
SemaphoreHandle_t xSemaphoreCreateBinary(void) { s_sem.dado = 0; return &s_sem; }
BaseType_t xSemaphoreGiveFromISR(SemaphoreHandle_t s, BaseType_t *woken)
{
    s->dado = 1;
    if (woken) *woken = pdFALSE;
    return pdTRUE;
}
BaseType_t xSemaphoreTake(SemaphoreHandle_t s, TickType_t t)
{
    if (s->dado) { s->dado = 0; return pdTRUE; }
    g_fake.agora_ms += t;                     /* esperou o tempo todo e nada */
    return pdFALSE;
}

/* ---- GPIO ---- */
esp_err_t gpio_config(const gpio_config_t *cfg)
{
    if (!cfg->pin_bit_mask) return ESP_ERR_INVALID_ARG;
    for (int p = 0; p < FAKE_MAX_PINOS; p++)
        if (cfg->pin_bit_mask & (1ULL << p)) g_fake.pino_saida[p] = (cfg->mode == GPIO_MODE_OUTPUT);
    return ESP_OK;
}

esp_err_t gpio_set_level(gpio_num_t pin, uint32_t level)
{
    if (pin < 0 || pin >= FAKE_MAX_PINOS) return ESP_ERR_INVALID_ARG;
    g_fake.nivel[pin] = level ? 1 : 0;
    /* o pino so chega ao painel se estiver configurado como saida */
    if (g_fake.pino_saida[pin]) ili_pino(pin, level ? 1 : 0, g_fake.agora_ms);
    return ESP_OK;
}

/* ---- SPI e esp_lcd ---- */
esp_err_t spi_bus_initialize(spi_host_device_t host, const spi_bus_config_t *cfg, int dma_chan)
{
    (void)dma_chan;
    if (g_fake.bus_ok) return ESP_ERR_INVALID_STATE;
    if (host != SPI2_HOST && host != SPI3_HOST) return ESP_ERR_INVALID_ARG;
    if (cfg->sclk_io_num < 0 || cfg->mosi_io_num < 0) return ESP_ERR_INVALID_ARG;
    g_fake.bus_ok = true;
    g_fake.host = host;
    g_fake.bus = *cfg;
    return ESP_OK;
}

esp_err_t esp_lcd_new_panel_io_spi(esp_lcd_spi_bus_handle_t bus, const esp_lcd_panel_io_spi_config_t *cfg,
                                   esp_lcd_panel_io_handle_t *ret_io)
{
    if (!g_fake.bus_ok || bus != (int)g_fake.host || !cfg || !ret_io) return ESP_ERR_INVALID_ARG;
    g_fake.io_ok = true;
    g_fake.io = *cfg;
    /* como o IDF 6: o esp_lcd configura o DC como saida (o CS e do periferico SPI) */
    if (cfg->dc_gpio_num >= 0) g_fake.pino_saida[cfg->dc_gpio_num] = true;
    *ret_io = &s_io;
    return ESP_OK;
}

/* O barramento fisico so entrega os bytes ao painel se o SPI estiver em modo 0 ou 3
 * (ILI9341 amostra na subida do SCK) e o DC estiver ligado; senao vira lixo. */
static bool barramento_entrega(void)
{
    return g_fake.io.dc_gpio_num >= 0 && (g_fake.io.spi_mode == 0 || g_fake.io.spi_mode == 3)
        && g_fake.io.lcd_cmd_bits == 8 && !g_fake.io.flags.lsb_first;
}

esp_err_t esp_lcd_panel_io_tx_param(esp_lcd_panel_io_handle_t io, int cmd, const void *param, size_t len)
{
    if (io != &s_io || !g_fake.io_ok) return ESP_ERR_INVALID_ARG;
    if (barramento_entrega()) ili_comando((uint8_t)cmd, (const uint8_t *)param, len, g_fake.agora_ms);
    return ESP_OK;
}

esp_err_t esp_lcd_panel_io_tx_color(esp_lcd_panel_io_handle_t io, int cmd, const void *color, size_t len)
{
    if (io != &s_io || !g_fake.io_ok) return ESP_ERR_INVALID_ARG;
    const uint8_t *p = (const uint8_t *)color, *b = (const uint8_t *)g_fake.dma_buf;
    if (!b || p < b || p + len > b + g_fake.dma_len) g_fake.cor_fora_do_dma++;
    if ((int)len > g_fake.bus.max_transfer_sz) g_fake.cor_maior_que_bus++;
    if (barramento_entrega()) {
        ili_comando((uint8_t)cmd, NULL, 0, g_fake.agora_ms);
        ili_dados_cor(p, len);       /* bytes na ordem da memoria = ordem no fio */
    }
    if (!g_fake.dma_nunca_termina && g_fake.io.on_color_trans_done)
        g_fake.io.on_color_trans_done(io, NULL, g_fake.io.user_ctx);
    return ESP_OK;
}
