/*
 * Imitacao minima do ESP-IDF 6 para compilar components/lcd_spi/lcd_spi.c no PC.
 * So o que o driver usa: GPIO, barramento SPI, esp_lcd panel IO SPI, FreeRTOS (atraso e
 * semaforo), heap_caps e log. Tudo que o driver manda para a tela vai para o modelo do
 * ILI9341 (fake_ili9341.h), que diz se o painel sairia da tela branca.
 *
 * Os cabecalhos com nomes do IDF (driver/gpio.h, esp_lcd_io_spi.h...) nesta pasta so
 * incluem este arquivo.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

/* ---- esp_err ---- */
typedef int esp_err_t;
#define ESP_OK                 0
#define ESP_FAIL              -1
#define ESP_ERR_NO_MEM         0x101
#define ESP_ERR_INVALID_ARG    0x102
#define ESP_ERR_INVALID_STATE  0x103
#define ESP_ERR_NOT_FOUND      0x105
#define ESP_ERR_TIMEOUT        0x107
#define ESP_ERR_INVALID_RESPONSE 0x108
const char *esp_err_to_name(esp_err_t e);

/* ---- log e esp_check ---- */
void fake_log(char nivel, const char *tag, const char *fmt, ...);
#define ESP_LOGE(tag, fmt, ...) fake_log('E', tag, fmt, ##__VA_ARGS__)
#define ESP_LOGW(tag, fmt, ...) fake_log('W', tag, fmt, ##__VA_ARGS__)
#define ESP_LOGI(tag, fmt, ...) fake_log('I', tag, fmt, ##__VA_ARGS__)
#define ESP_RETURN_ON_ERROR(x, tag, fmt, ...) do {                       \
        esp_err_t err_rc_ = (x);                                          \
        if (err_rc_ != ESP_OK) { fake_log('E', tag, fmt, ##__VA_ARGS__); return err_rc_; } \
    } while (0)
#define ESP_RETURN_ON_FALSE(a, err_code, tag, fmt, ...) do {             \
        if (!(a)) { fake_log('E', tag, fmt, ##__VA_ARGS__); return err_code; } \
    } while (0)

#define IRAM_ATTR

/* ---- heap_caps ---- */
#define MALLOC_CAP_DMA       (1u << 3)
#define MALLOC_CAP_INTERNAL  (1u << 11)
void *heap_caps_malloc(size_t n, uint32_t caps);

/* ---- FreeRTOS (tempo virtual em ms) ---- */
typedef int      BaseType_t;
typedef uint32_t TickType_t;
typedef struct fake_sem *SemaphoreHandle_t;
#define pdTRUE  1
#define pdFALSE 0
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
void              vTaskDelay(TickType_t t);
SemaphoreHandle_t xSemaphoreCreateBinary(void);
BaseType_t        xSemaphoreGiveFromISR(SemaphoreHandle_t s, BaseType_t *woken);
BaseType_t        xSemaphoreTake(SemaphoreHandle_t s, TickType_t t);

/* ---- GPIO ---- */
typedef int gpio_num_t;
typedef enum { GPIO_MODE_DISABLE = 0, GPIO_MODE_INPUT = 1, GPIO_MODE_OUTPUT = 2 } gpio_mode_t;
typedef enum { GPIO_PULLUP_DISABLE = 0, GPIO_PULLUP_ENABLE = 1 } gpio_pullup_t;
typedef struct {
    uint64_t      pin_bit_mask;
    gpio_mode_t   mode;
    gpio_pullup_t pull_up_en;
    int           pull_down_en;
    int           intr_type;
} gpio_config_t;
esp_err_t gpio_config(const gpio_config_t *cfg);
esp_err_t gpio_set_level(gpio_num_t pin, uint32_t level);

/* ---- barramento SPI ---- */
typedef enum { SPI1_HOST = 0, SPI2_HOST = 1, SPI3_HOST = 2 } spi_host_device_t;
#define SPI_DMA_CH_AUTO 3
typedef struct {
    int mosi_io_num, miso_io_num, sclk_io_num, quadwp_io_num, quadhd_io_num;
    int data4_io_num, data5_io_num, data6_io_num, data7_io_num;
    int max_transfer_sz;
    uint32_t flags;
} spi_bus_config_t;
esp_err_t spi_bus_initialize(spi_host_device_t host, const spi_bus_config_t *cfg, int dma_chan);

/* ---- esp_lcd panel IO ---- */
typedef struct fake_io *esp_lcd_panel_io_handle_t;
typedef struct { int dummy; } esp_lcd_panel_io_event_data_t;
typedef bool (*esp_lcd_panel_io_color_trans_done_cb_t)(esp_lcd_panel_io_handle_t,
                                                       esp_lcd_panel_io_event_data_t *, void *);
typedef int esp_lcd_spi_bus_handle_t;
typedef struct {
    int cs_gpio_num, dc_gpio_num, spi_mode;
    unsigned int pclk_hz;
    size_t trans_queue_depth;
    esp_lcd_panel_io_color_trans_done_cb_t on_color_trans_done;
    void *user_ctx;
    int lcd_cmd_bits, lcd_param_bits;
    struct { unsigned dc_high_on_cmd: 1, dc_low_on_data: 1, dc_low_on_param: 1,
                      octal_mode: 1, quad_mode: 1, sio_mode: 1, lsb_first: 1, cs_high_active: 1; } flags;
} esp_lcd_panel_io_spi_config_t;
esp_err_t esp_lcd_new_panel_io_spi(esp_lcd_spi_bus_handle_t bus, const esp_lcd_panel_io_spi_config_t *cfg,
                                   esp_lcd_panel_io_handle_t *ret_io);
esp_err_t esp_lcd_panel_io_tx_param(esp_lcd_panel_io_handle_t io, int cmd, const void *param, size_t len);
esp_err_t esp_lcd_panel_io_tx_color(esp_lcd_panel_io_handle_t io, int cmd, const void *color, size_t len);

/* ---- esp_timer (relogio virtual de g_fake, em us) ---- */
int64_t esp_timer_get_time(void);

/* ---- I2C master (IDF 6); implementado em fake_mcp23017.c ---- */
typedef int i2c_port_num_t;
typedef enum { I2C_CLK_SRC_DEFAULT = 0 } i2c_clock_source_t;
typedef enum { I2C_ADDR_BIT_LEN_7 = 0, I2C_ADDR_BIT_LEN_10 = 1 } i2c_addr_bit_len_t;
typedef struct fake_i2c_bus *i2c_master_bus_handle_t;
typedef struct fake_i2c_dev *i2c_master_dev_handle_t;
typedef struct {
    i2c_port_num_t i2c_port;
    gpio_num_t sda_io_num, scl_io_num;
    i2c_clock_source_t clk_source;
    uint8_t glitch_ignore_cnt;
    int intr_priority;
    size_t trans_queue_depth;
    struct { uint32_t enable_internal_pullup: 1; uint32_t allow_pd: 1; } flags;
} i2c_master_bus_config_t;
typedef struct {
    i2c_addr_bit_len_t dev_addr_length;
    uint16_t device_address;
    uint32_t scl_speed_hz;
    uint32_t scl_wait_us;
    struct { uint32_t disable_ack_check: 1; } flags;
} i2c_device_config_t;
esp_err_t i2c_new_master_bus(const i2c_master_bus_config_t *cfg, i2c_master_bus_handle_t *ret);
esp_err_t i2c_master_bus_add_device(i2c_master_bus_handle_t bus, const i2c_device_config_t *cfg,
                                    i2c_master_dev_handle_t *ret);
esp_err_t i2c_master_probe(i2c_master_bus_handle_t bus, uint16_t addr, int timeout_ms);
esp_err_t i2c_master_transmit(i2c_master_dev_handle_t dev, const uint8_t *buf, size_t n, int timeout_ms);
esp_err_t i2c_master_transmit_receive(i2c_master_dev_handle_t dev, const uint8_t *wbuf, size_t wn,
                                      uint8_t *rbuf, size_t rn, int timeout_ms);

/* ================= controle do teste ================= */

#define FAKE_MAX_PINOS 49
typedef struct {
    uint32_t agora_ms;                 /* relogio virtual (avanca com vTaskDelay) */
    int      erros_log;                /* quantos ESP_LOGE o driver imprimiu */
    int      avisos_log;               /* quantos ESP_LOGW */
    bool     log_verboso;
    bool     dma_nunca_termina;        /* simula DMA travado: o callback nunca chega */
    /* GPIO */
    bool     pino_saida[FAKE_MAX_PINOS];
    int      nivel[FAKE_MAX_PINOS];
    /* SPI */
    bool     bus_ok;
    spi_host_device_t host;
    spi_bus_config_t  bus;
    bool     io_ok;
    esp_lcd_panel_io_spi_config_t io;
    /* buffer de DMA entregue ao driver */
    void    *dma_buf;
    size_t   dma_len;
    uint32_t dma_caps;
    int      cor_fora_do_dma;          /* tx_color com ponteiro fora do buffer de DMA */
    int      cor_maior_que_bus;        /* tx_color maior que max_transfer_sz */
} fake_idf_t;

extern fake_idf_t g_fake;
void fake_idf_reset(void);
