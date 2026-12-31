/* Modelo do MCP23017 + driver I2C falso do IDF 6. Ver fake_mcp23017.h. */
#include <string.h>
#include "fake_idf/fake_idf.h"
#include "fake_mcp23017.h"

#define IODIRA 0x00
#define IPOLA  0x02
#define GPPUA  0x0C
#define GPIOA  0x12
#define OLATA  0x14

mcp_t g_mcp;

struct fake_i2c_bus { int unico; };
struct fake_i2c_dev { int unico; };
static struct fake_i2c_bus s_bus;
static struct fake_i2c_dev s_dev;

void mcp_reset_modelo(uint8_t endereco, bool presente)
{
    memset(&g_mcp, 0, sizeof g_mcp);
    g_mcp.endereco = endereco;
    g_mcp.presente = presente;
    g_mcp.reg[IODIRA] = 0xFF;          /* valores de power-on da folha de dados */
    g_mcp.reg[IODIRA + 1] = 0xFF;
}

uint8_t mcp_le_gpioa(void)
{
    uint8_t v = 0;
    for (int b = 0; b < 8; b++) {
        const uint8_t m = (uint8_t)(1u << b);
        int nivel;
        if (!(g_mcp.reg[IODIRA] & m))     nivel = (g_mcp.reg[OLATA] & m) ? 1 : 0;  /* saida */
        else if (g_mcp.apertados & m)     nivel = 0;                               /* botao ao GND */
        else if (g_mcp.reg[GPPUA] & m)    nivel = 1;                               /* pull-up */
        else                              nivel = 0;                               /* flutuando */
        if (g_mcp.reg[IPOLA] & m) nivel = !nivel;
        if (nivel) v |= m;
    }
    return v;
}

static bool responde(uint16_t addr)
{
    return g_mcp.presente && !g_mcp.desconectado && addr == g_mcp.endereco;
}

esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t *cfg, i2c_master_bus_handle_t *ret)
{
    if (!cfg || !ret || cfg->sda_io_num < 0 || cfg->scl_io_num < 0 || cfg->sda_io_num == cfg->scl_io_num)
        return ESP_ERR_INVALID_ARG;
    if (g_mcp.bus_ok) return ESP_ERR_INVALID_STATE;
    g_mcp.bus_ok = true;
    g_mcp.sda = cfg->sda_io_num;
    g_mcp.scl = cfg->scl_io_num;
    g_mcp.pullup_interno = cfg->flags.enable_internal_pullup;
    *ret = &s_bus;
    return ESP_OK;
}

esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t bus, const i2c_device_config_t *cfg,
                                    i2c_master_dev_handle_t *ret)
{
    if (bus != &s_bus || !cfg || !ret || cfg->scl_speed_hz == 0) return ESP_ERR_INVALID_ARG;
    g_mcp.freq_hz = cfg->scl_speed_hz;
    g_mcp.dev_endereco = cfg->device_address;
    *ret = &s_dev;
    return ESP_OK;
}

esp_err_t i2c_master_probe(i2c_master_bus_handle_t bus, uint16_t addr, int timeout_ms)
{
    (void)timeout_ms;
    if (bus != &s_bus) return ESP_ERR_INVALID_ARG;
    return responde(addr) ? ESP_OK : ESP_ERR_NOT_FOUND;
}

esp_err_t i2c_master_transmit(i2c_master_dev_handle_t dev, const uint8_t *buf, size_t n, int timeout_ms)
{
    (void)timeout_ms;
    if (dev != &s_dev || !buf || n == 0) return ESP_ERR_INVALID_ARG;
    if (!responde(g_mcp.dev_endereco)) return ESP_ERR_INVALID_STATE;   /* NACK */
    g_mcp.ponteiro = buf[0];
    for (size_t i = 1; i < n; i++) {                                    /* escrita sequencial */
        if (g_mcp.ponteiro < sizeof g_mcp.reg && g_mcp.ponteiro != GPIOA) g_mcp.reg[g_mcp.ponteiro] = buf[i];
        if (g_mcp.ponteiro == GPIOA) g_mcp.reg[OLATA] = buf[i];
        g_mcp.ponteiro++;
        g_mcp.escritas++;
    }
    return ESP_OK;
}

esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t dev, const uint8_t *wbuf, size_t wn,
                                      uint8_t *rbuf, size_t rn, int timeout_ms)
{
    if (i2c_master_transmit(dev, wbuf, wn, timeout_ms) != ESP_OK) return ESP_ERR_INVALID_STATE;
    for (size_t i = 0; i < rn; i++) {
        const uint8_t r = g_mcp.ponteiro;
        rbuf[i] = (r == GPIOA) ? mcp_le_gpioa() : (r < sizeof g_mcp.reg ? g_mcp.reg[r] : 0);
        g_mcp.ponteiro++;
        g_mcp.leituras++;
    }
    return ESP_OK;
}
