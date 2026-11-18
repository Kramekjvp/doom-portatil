/*
 * Testes dos botoes no MCP23017 (components/input_mcp23017) SEM hardware.
 *
 * Compila o input_mcp23017.c de verdade contra o I2C falso (fake_idf) ligado a um modelo do
 * MCP23017 (fake_mcp23017.c): registradores, pull-ups e botoes apertados ao GND.
 *
 *   make test_mcp                                   -> padroes do Kconfig
 *   make test_mcp SDKCONFIG_DIR=../build/config     -> o sdkconfig.h do build gravado
 */
#include <stdio.h>
#include "../components/input_mcp23017/input_mcp23017.c"
#include "fake_mcp23017.h"

static int fails;
#define CHECK(c, msg) do { if (!(c)) { printf("FALHOU: %s\n", msg); fails++; } else printf("ok: %s\n", msg); } while (0)

/* placa recem-ligada: driver zerado, chip no endereco dado */
static void liga_placa(uint8_t endereco_do_chip, bool presente)
{
    fake_idf_reset();
    mcp_reset_modelo(endereco_do_chip, presente);
    s_bus = NULL;
    s_dev = NULL;
    s_ok = false;
    s_falhas = 0;
    s_ultimo_aviso_us = -2000000;
}

static void teste_modelo(void)
{
    /* controle negativo: sem pull-up os pinos soltos leem 0 = botoes fantasmas */
    printf("\n-- o modelo acusa um init sem pull-up --\n");
    mcp_reset_modelo(0x20, true);
    CHECK(mcp_le_gpioa() == 0x00, "GPPUA = 0: todos os pinos flutuam e parecem apertados");
    g_mcp.reg[0x0C] = 0xFF;
    CHECK(mcp_le_gpioa() == 0xFF, "GPPUA = 0xFF: soltos leem 1");
    g_mcp.apertados = 0x01;
    CHECK(mcp_le_gpioa() == 0xFE, "GPA0 ao GND le 0");
}

static void teste_init(void)
{
    printf("\n-- init com o chip no lugar --\n");
    liga_placa(CONFIG_INPUT_MCP_ADDR, true);
    CHECK(input_mcp23017_init() == ESP_OK, "input_mcp23017_init devolve ESP_OK");
    CHECK(g_fake.erros_log == 0 && g_fake.avisos_log == 0, "nenhum erro ou aviso no log");
    CHECK(g_mcp.sda == CONFIG_INPUT_MCP_PIN_SDA && g_mcp.scl == CONFIG_INPUT_MCP_PIN_SCL, "SDA e SCL do menuconfig");
    CHECK(g_mcp.dev_endereco == CONFIG_INPUT_MCP_ADDR, "endereco do menuconfig");
    CHECK(g_mcp.freq_hz == CONFIG_INPUT_MCP_FREQ_HZ, "clock do menuconfig");
#if CONFIG_INPUT_MCP_PULLUP_INTERNO
    CHECK(g_mcp.pullup_interno, "pull-ups internos do ESP32 ligados no SDA/SCL");
#endif
    CHECK(g_mcp.reg[0x00] == 0xFF, "IODIRA = 0xFF (porta A toda entrada)");
    CHECK(g_mcp.reg[0x0C] == 0xFF, "GPPUA = 0xFF (pull-ups ligados)");
    CHECK(g_mcp.reg[0x02] == 0x00, "IPOLA = 0x00 (sem inversao)");
    CHECK(input_mcp23017_init() == ESP_ERR_INVALID_STATE, "segundo init e recusado");
}

static void teste_botoes(void)
{
    printf("\n-- cada pino GPAn vira o botao certo --\n");
    static const char *NOMES[8] = { "CIMA", "BAIXO", "ESQUERDA", "DIREITA", "A", "B", "START", "SELECT" };
    liga_placa(CONFIG_INPUT_MCP_ADDR, true);
    input_mcp23017_init();
    CHECK(input_mcp23017_read() == 0, "nenhum botao apertado -> mascara 0");
    char msg[80];
    for (int b = 0; b < BTN_COUNT; b++) {
        g_mcp.apertados = (uint8_t)(1u << b);
        snprintf(msg, sizeof msg, "GPA%d apertado -> so o botao %s", b, NOMES[b]);
        CHECK(input_mcp23017_read() == BTN_MASK(b), msg);
    }
    g_mcp.apertados = (uint8_t)(BTN_MASK(BTN_START) | BTN_MASK(BTN_SELECT));
    CHECK(input_mcp23017_read() == (BTN_MASK(BTN_START) | BTN_MASK(BTN_SELECT)), "START+SELECT juntos (sair do Doom)");
    g_mcp.apertados = 0xFF;
    CHECK(input_mcp23017_read() == 0x00FF, "os 8 juntos");

    /* com input.h: a borda de "apertou" aparece uma vez */
    input_state_t in = { 0 };
    g_mcp.apertados = 0;
    input_state_update(&in, input_mcp23017_read());
    g_mcp.apertados = 0x01;
    input_state_update(&in, input_mcp23017_read());
    CHECK(in.pressed == BTN_MASK(BTN_UP) && in.down == BTN_MASK(BTN_UP), "input.h ve CIMA apertado neste quadro");
    input_state_update(&in, input_mcp23017_read());
    CHECK(in.pressed == 0 && in.down == BTN_MASK(BTN_UP), "segurando: sem nova borda");
}

static void teste_chip_ausente(void)
{
    printf("\n-- chip ausente ou no endereco errado --\n");
    liga_placa(CONFIG_INPUT_MCP_ADDR, false);
    CHECK(input_mcp23017_init() == ESP_ERR_NOT_FOUND, "sem chip: init devolve ESP_ERR_NOT_FOUND");
    CHECK(g_fake.erros_log > 0, "sem chip: erro no log com SDA/SCL e endereco");
    CHECK(input_mcp23017_read() == 0, "sem chip: leitura devolve 0 (nenhum botao fantasma)");

    liga_placa((uint8_t)(CONFIG_INPUT_MCP_ADDR ^ 0x01), true);   /* A0 ligado ao 3V3 por engano */
    CHECK(input_mcp23017_init() == ESP_ERR_NOT_FOUND, "chip em outro endereco: init falha");
    CHECK(g_fake.avisos_log >= 1, "a varredura mostra no log onde o chip respondeu");
    CHECK(input_mcp23017_read() == 0, "endereco errado: leitura devolve 0");
}

static void teste_fio_cai(void)
{
    printf("\n-- fio do I2C cai com o jogo rodando --\n");
    liga_placa(CONFIG_INPUT_MCP_ADDR, true);
    input_mcp23017_init();
    g_mcp.apertados = 0x10;
    CHECK(input_mcp23017_read() == BTN_MASK(BTN_A), "antes: A apertado");
    g_mcp.desconectado = true;
    int nao_zero = 0;
    const int avisos_antes = g_fake.avisos_log;
    for (int q = 0; q < 125; q++) {          /* 2 s de quadros de 16 ms */
        if (input_mcp23017_read() != 0) nao_zero++;
        vTaskDelay(16);
    }
    CHECK(nao_zero == 0, "sem barramento: todos os quadros devolvem 0 (A nao fica preso)");
    const int avisos = g_fake.avisos_log - avisos_antes;
    CHECK(avisos >= 1 && avisos <= 3, "aviso no log no maximo 1 vez por segundo (nao inunda o monitor)");
    g_mcp.desconectado = false;
    CHECK(input_mcp23017_read() == BTN_MASK(BTN_A), "fio de volta: leitura volta sozinha");
}

static void teste_botao_preso(void)
{
    printf("\n-- botao preso (ou pino em curto) ao ligar --\n");
    liga_placa(CONFIG_INPUT_MCP_ADDR, true);
    g_mcp.apertados = 0x80;
    CHECK(input_mcp23017_init() == ESP_OK, "init segue (o console funciona)");
    CHECK(g_fake.avisos_log >= 1, "aviso no log com o valor do GPIOA");
}

int main(void)
{
    printf("MCP23017: SDA=%d SCL=%d endereco 0x%02X, %d Hz\n",
           CONFIG_INPUT_MCP_PIN_SDA, CONFIG_INPUT_MCP_PIN_SCL, CONFIG_INPUT_MCP_ADDR, CONFIG_INPUT_MCP_FREQ_HZ);
    teste_modelo();
    teste_init();
    teste_botoes();
    teste_chip_ausente();
    teste_fio_cai();
    teste_botao_preso();
    fake_idf_reset();
    if (fails) { printf("\n%d FALHA(S)\n", fails); return 1; }
    printf("\ninput_mcp23017: todos os testes passaram\n");
    return 0;
}
