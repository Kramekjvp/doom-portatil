/*
 * Testes do driver da tela SPI (components/lcd_spi/lcd_spi.c) SEM hardware.
 *
 * Compila o lcd_spi.c de verdade contra uma imitacao do ESP-IDF (fake_idf/) cujo barramento
 * entrega os bytes a um modelo do ILI9341 (fake_ili9341.c). Responde: "com o que este driver
 * manda, o painel sairia da tela branca e mostraria a imagem certa?"
 *
 * Se TUDO passa aqui e a tela real continua branca, o problema esta FORA do software:
 * fiacao, alimentacao, pino defeituoso ou o modulo. Use entao tools/lcd_teste_spi na placa.
 *
 * Por padrao usa os padroes do Kconfig; para testar o sdkconfig gravado na placa:
 *   make test_lcd_spi SDKCONFIG_DIR=../build/config
 */
#include <stdio.h>
#include <string.h>
#include "../components/lcd_spi/lcd_spi.c"
#include "fake_ili9341.h"

#if !CONFIG_PORTATIL_TELA_SPI
#error "o sdkconfig testado escolheu o shield paralelo (PORTATIL_TELA_I80): o firmware NAO usa o lcd_spi"
#endif

static int fails;
#define CHECK(c, msg) do { if (!(c)) { printf("FALHOU: %s\n", msg); fails++; } else printf("ok: %s\n", msg); } while (0)

/* Volta driver, IDF falso e painel ao estado de "placa recem-ligada" */
static void liga_placa(void)
{
    fake_idf_reset();
    ili_reset_modelo(CONFIG_LCD_SPI_PIN_RST);
    s_io = NULL;
    s_done = NULL;
    s_stage = NULL;
    s_w = LCD_NATIVE_W;
    s_h = LCD_NATIVE_H;
}

/* Copia de main.c: barras R/G/B + quadrado branco */
static void tela_de_teste(void)
{
    const int w = gfx_width(), h = gfx_height();
    gfx_fill_rect(0,         0, w, h / 3,             GFX_RGB565(255, 0, 0));
    gfx_fill_rect(0,     h / 3, w, h / 3,             GFX_RGB565(0, 255, 0));
    gfx_fill_rect(0, 2 * (h / 3), w, h - 2 * (h / 3), GFX_RGB565(0, 0, 255));
    gfx_fill_rect(0, 0, 24, 24, GFX_RGB565(255, 255, 255));
}

static bool area_toda(int x, int y, int w, int h, uint16_t cor)
{
    for (int j = y; j < y + h; j++)
        for (int i = x; i < x + w; i++)
            if (ili_pixel(i, j) != cor) {
                printf("      pixel (%d,%d) = 0x%04X, esperado 0x%04X\n", i, j, ili_pixel(i, j), cor);
                return false;
            }
    return true;
}

static void teste_modelo_detecta_tela_branca(void)
{
    /* controle negativo: garante que o modelo acusa o problema quando ele existe */
    printf("\n-- o modelo reconhece uma tela branca --\n");
    const char *m;
    ili_reset_modelo(-1);
    CHECK(!ili_mostra_imagem(&m), "sem nenhum comando: branca");
    ili_comando(0x01, NULL, 0, 0);
    ili_comando(0x3A, (const uint8_t[]){ 0x55 }, 1, 150);
    ili_comando(0x11, NULL, 0, 160);
    CHECK(!ili_mostra_imagem(&m) && strstr(m, "DISPON"), "init sem DISPON: branca (motivo: DISPON)");
    ili_reset_modelo(14);
    CHECK(!ili_mostra_imagem(&m) && strstr(m, "RESET"), "pino RESET sem pulso: branca (motivo: RESET)");
    ili_reset_modelo(-1);
    ili_comando(0x2A, (const uint8_t[]){ 0, 0, 0, 0 }, 4, 0);
    ili_comando(0x2B, (const uint8_t[]){ 0, 0, 0, 0 }, 4, 0);
    ili_comando(0x2C, NULL, 0, 0);
    ili_dados_cor((const uint8_t[]){ 0x12, 0x34 }, 2);
    CHECK(ili_pixel(0, 0) == 0x1234, "modelo le o byte ALTO primeiro (como o ILI9341)");
}

static void teste_init(void)
{
    printf("\n-- lcd_spi_init: o painel sai da tela branca --\n");
    liga_placa();
    const esp_err_t r = lcd_spi_init();
    const char *motivo;
    const bool imagem = ili_mostra_imagem(&motivo);
    if (!imagem) printf("      motivo: %s\n", motivo);
    CHECK(r == ESP_OK, "lcd_spi_init devolve ESP_OK");
    CHECK(g_fake.erros_log == 0, "nenhum ESP_LOGE durante o init");
    CHECK(imagem, "painel acordado, display ligado, 16 bits e memoria escrita");
    CHECK(g_ili.n_swreset == 1, "um SWRESET");
    CHECK(!g_ili.cmd_durante_reset, "nenhum comando com o RESET em nivel baixo");
    if (CONFIG_LCD_SPI_PIN_RST >= 0) {
        CHECK(g_ili.dur_rst_ms >= 1, "pulso de RESET >= 10 us (tem 20 ms)");
        CHECK(g_ili.t_primeiro_cmd - g_ili.t_rst_alto >= 5, "primeiro comando >= 5 ms depois do RESET");
    }
    CHECK(!g_ili.cmd_cedo_apos_swreset, "nada enviado < 5 ms depois do SWRESET");
    CHECK(!g_ili.cmd_cedo_apos_slpout, "nada enviado < 5 ms depois do SLPOUT");
    CHECK(g_ili.t_dispon > g_ili.t_slpout && g_ili.t_slpout > g_ili.t_swreset, "ordem SWRESET -> SLPOUT -> DISPON");
    CHECK(g_ili.madctl == CONFIG_LCD_SPI_MADCTL, "MADCTL de retrato aplicado");
    CHECK(!g_ili.janela_invalida, "nenhuma janela CASET/PASET fora da tela");
    CHECK(area_toda(0, 0, 240, 320, 0x0000), "tela inteira preta depois do init (sem sobra branca)");
    CHECK(lcd_spi_init() == ESP_ERR_INVALID_STATE, "segundo init e recusado");
}

static void teste_barramento(void)
{
    printf("\n-- configuracao do SPI e do DMA --\n");
    liga_placa();
    lcd_spi_init();
    CHECK(g_fake.host == SPI2_HOST, "usa o SPI2 (FSPI)");
    CHECK(g_fake.bus.sclk_io_num == CONFIG_LCD_SPI_PIN_SCLK && g_fake.bus.mosi_io_num == CONFIG_LCD_SPI_PIN_MOSI,
          "SCK e MOSI vem do menuconfig");
    CHECK(g_fake.bus.max_transfer_sz >= STAGE_PIXELS * 2, "max_transfer_sz cabe uma faixa inteira");
    CHECK(g_fake.io.spi_mode == 0, "SPI modo 0 (ILI9341)");
    CHECK(g_fake.io.cs_gpio_num == CONFIG_LCD_SPI_PIN_CS && g_fake.io.dc_gpio_num == CONFIG_LCD_SPI_PIN_DC,
          "CS e DC vem do menuconfig");
    CHECK(g_fake.io.pclk_hz == CONFIG_LCD_SPI_CLK_HZ, "clock do menuconfig");
    CHECK(g_fake.io.on_color_trans_done != NULL, "callback de fim de DMA registrado");
    CHECK((g_fake.dma_caps & MALLOC_CAP_DMA) && (g_fake.dma_caps & MALLOC_CAP_INTERNAL),
          "buffer de cor em RAM interna com DMA");
    tela_de_teste();
    CHECK(g_fake.cor_fora_do_dma == 0, "toda cor enviada sai do buffer de DMA");
    CHECK(g_fake.cor_maior_que_bus == 0, "nenhum envio maior que max_transfer_sz");
}

static void teste_tela_de_teste(void)
{
    printf("\n-- barras R/G/B do main.c chegam com as cores certas --\n");
    liga_placa();
    lcd_spi_init();
    tela_de_teste();
    CHECK(area_toda(24, 0, 216, 106, 0xF800), "terco de cima vermelho (0xF800)");
    CHECK(area_toda(0, 106, 240, 106, 0x07E0), "terco do meio verde (0x07E0)");
    CHECK(area_toda(0, 212, 240, 108, 0x001F), "terco de baixo azul (0x001F)");
    CHECK(area_toda(0, 0, 24, 24, 0xFFFF), "quadrado branco 24x24 no canto");
    CHECK(g_ili.pixels_fora_da_janela == 0, "nenhum pixel alem da janela");
}

static void teste_ordem_dos_bytes(void)
{
    printf("\n-- ordem dos bytes de cor (SPI nao troca sozinho) --\n");
    liga_placa();
    lcd_spi_init();
    gfx_fill_rect(10, 10, 3, 3, 0x1234);
    CHECK(ili_pixel(11, 11) == 0x1234, "fill_rect 0x1234 chega 0x1234 (e nao 0x3412)");
    const uint16_t px[4] = { 0xF800, 0x07E0, 0x001F, 0xABCD };
    gfx_blit(100, 200, 2, 2, px);
    CHECK(ili_pixel(100, 200) == 0xF800 && ili_pixel(101, 200) == 0x07E0 &&
          ili_pixel(100, 201) == 0x001F && ili_pixel(101, 201) == 0xABCD, "blit 2x2 chega pixel a pixel");
}

static void teste_recorte(void)
{
    printf("\n-- recorte nas bordas --\n");
    liga_placa();
    lcd_spi_init();
    static uint16_t img[30 * 30];
    for (int i = 0; i < 30 * 30; i++) img[i] = (uint16_t)(i + 1);
    gfx_blit(-10, -10, 30, 30, img);
    CHECK(ili_pixel(0, 0) == img[10 * 30 + 10], "blit em (-10,-10): (0,0) recebe o pixel (10,10) da imagem");
    CHECK(ili_pixel(19, 19) == img[29 * 30 + 29], "ultimo pixel visivel certo");
    gfx_blit(230, 310, 30, 30, img);
    CHECK(ili_pixel(239, 319) == img[9 * 30 + 9], "blit no canto inferior direito recortado");
    gfx_fill_rect(-5, -5, 1000, 1000, 0x0001);
    CHECK(!g_ili.janela_invalida, "fill_rect gigante nao gera janela invalida");
    CHECK(area_toda(0, 0, 240, 320, 0x0001), "fill_rect gigante cobre a tela inteira");
}

static void teste_paisagem(void)
{
    printf("\n-- paisagem (Doom, 320x240) --\n");
    liga_placa();
    lcd_spi_init();
    gfx_set_orientation(GFX_LANDSCAPE);
    CHECK(gfx_width() == 320 && gfx_height() == 240, "gfx 320x240");
    CHECK(g_ili.madctl == CONFIG_LCD_SPI_MADCTL_LANDSCAPE, "MADCTL de paisagem aplicado");
    CHECK((g_ili.madctl & 0x20) != 0, "MADCTL de paisagem tem o bit MV (troca linhas/colunas)");
    static uint16_t quadro[320 * 200];
    for (int i = 0; i < 320 * 200; i++) quadro[i] = (uint16_t)(i * 7);
    gfx_blit(0, 20, 320, 200, quadro);
    CHECK(!g_ili.janela_invalida, "janelas validas em paisagem");
    CHECK(ili_pixel(319, 219) == quadro[199 * 320 + 319], "quadro do Doom: ultimo pixel no lugar");
    CHECK(area_toda(0, 0, 320, 20, 0x0000), "faixa de cima preta (limpeza da troca de orientacao)");
    gfx_set_orientation(GFX_PORTRAIT);
    CHECK(gfx_width() == 240 && ili_largura() == 240, "volta ao retrato");
}

static void teste_dma_travado(void)
{
    printf("\n-- DMA que nunca termina: o driver nao trava e avisa no log --\n");
    liga_placa();
    lcd_spi_init();
    g_fake.dma_nunca_termina = true;
    const int antes = g_fake.erros_log;
    gfx_fill_rect(0, 0, 240, 320, 0xFFFF);
    CHECK(g_fake.erros_log > antes, "imprime 'falha ao enviar retangulo ... ESP_ERR_TIMEOUT' no monitor serial");
}

int main(void)
{
    printf("tela SPI: CS=%d MOSI=%d SCK=%d DC=%d RST=%d BL=%d, %d Hz, MADCTL 0x%02X/0x%02X\n",
           CONFIG_LCD_SPI_PIN_CS, CONFIG_LCD_SPI_PIN_MOSI, CONFIG_LCD_SPI_PIN_SCLK, CONFIG_LCD_SPI_PIN_DC,
           CONFIG_LCD_SPI_PIN_RST, CONFIG_LCD_SPI_PIN_BL, CONFIG_LCD_SPI_CLK_HZ,
           CONFIG_LCD_SPI_MADCTL, CONFIG_LCD_SPI_MADCTL_LANDSCAPE);
    teste_modelo_detecta_tela_branca();
    teste_init();
    teste_barramento();
    teste_tela_de_teste();
    teste_ordem_dos_bytes();
    teste_recorte();
    teste_paisagem();
    teste_dma_travado();
    fake_idf_reset();
    if (fails) { printf("\n%d FALHA(S)\n", fails); return 1; }
    printf("\nlcd_spi: todos os testes passaram. Tela branca na placa => procure em fiacao/alimentacao/modulo.\n");
    return 0;
}
