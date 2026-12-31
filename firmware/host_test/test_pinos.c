/*
 * Confere os pinos da tela e dos botoes de um sdkconfig (ou dos padroes do Kconfig) contra
 * o que se sabe DESTA placa: pinos proibidos do S3 N16R8, GPIO 16 que nao sobe, conflitos
 * entre tela e botoes, e qual driver de tela o firmware vai usar.
 *
 *   ./test_pinos                    -> padroes dos Kconfig (o que um sdkconfig novo teria)
 *   ./test_pinos ../sdkconfig       -> a configuracao que voce compilou e gravou
 *
 * Le os arquivos em tempo de execucao: nao depende do ESP-IDF.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FALHOU: "); printf(__VA_ARGS__); printf("\n"); fails++; } \
                           else { printf("ok: "); printf(__VA_ARGS__); printf("\n"); } } while (0)

/* ---- tabela simples NOME -> valor (texto) ---- */
#define MAX_CFG 256
static struct { char nome[64]; char valor[64]; } cfg[MAX_CFG];
static int n_cfg;

static void define(const char *nome, const char *valor, int sobrescreve)
{
    for (int i = 0; i < n_cfg; i++)
        if (!strcmp(cfg[i].nome, nome)) {
            if (sobrescreve) snprintf(cfg[i].valor, sizeof cfg[i].valor, "%s", valor);
            return;
        }
    if (n_cfg == MAX_CFG) return;
    snprintf(cfg[n_cfg].nome, sizeof cfg[n_cfg].nome, "%s", nome);
    snprintf(cfg[n_cfg].valor, sizeof cfg[n_cfg].valor, "%s", valor);
    n_cfg++;
}

static const char *valor(const char *nome)
{
    for (int i = 0; i < n_cfg; i++) if (!strcmp(cfg[i].nome, nome)) return cfg[i].valor;
    return NULL;
}

static int inteiro(const char *nome, int padrao)
{
    const char *v = valor(nome);
    return v ? (int)strtol(v, NULL, 0) : padrao;
}

static int ligado(const char *nome) { const char *v = valor(nome); return v && !strcmp(v, "y"); }

static char *apara(char *s)
{
    while (isspace((unsigned char)*s)) s++;
    char *e = s + strlen(s);
    while (e > s && isspace((unsigned char)e[-1])) *--e = 0;
    return s;
}

/* Le os "default" de um Kconfig (so o primeiro default de cada simbolo; choice -> simbolo = y) */
static int le_kconfig(const char *arq)
{
    FILE *f = fopen(arq, "r");
    if (!f) { printf("aviso: nao abri %s\n", arq); return 0; }
    char linha[256], atual[64] = "";
    int em_choice = 0;
    while (fgets(linha, sizeof linha, f)) {
        char *s = apara(linha);
        char a[64], b[64];
        if (sscanf(s, "choice %63s", a) == 1) { em_choice = 1; atual[0] = 0; continue; }
        if (!strncmp(s, "endchoice", 9)) { em_choice = 0; continue; }
        if (sscanf(s, "config %63s", a) == 1) {
            snprintf(atual, sizeof atual, "CONFIG_%s", a);
            if (em_choice) define(atual, "n", 0);
            continue;
        }
        if (sscanf(s, "default %63s", b) == 1) {
            if (em_choice && !atual[0]) {               /* default do choice */
                char nome[80];
                snprintf(nome, sizeof nome, "CONFIG_%s", b);
                define(nome, "y", 1);
            } else if (atual[0]) {
                define(atual, b, 0);
                atual[0] = 0;
            }
        }
    }
    fclose(f);
    return 1;
}

/* Le um sdkconfig gerado (CONFIG_X=valor / "# CONFIG_X is not set") */
static int le_sdkconfig(const char *arq)
{
    FILE *f = fopen(arq, "r");
    if (!f) return 0;
    char linha[512], nome[128];
    while (fgets(linha, sizeof linha, f)) {
        char *s = apara(linha);
        if (sscanf(s, "# %127s is not set", nome) == 1 && !strncmp(nome, "CONFIG_", 7)) { define(nome, "n", 1); continue; }
        char *eq = strchr(s, '=');
        if (strncmp(s, "CONFIG_", 7) || !eq) continue;
        *eq = 0;
        char *v = eq + 1;
        if (*v == '"') { v++; char *q = strchr(v, '"'); if (q) *q = 0; }
        define(s, v, 1);
    }
    fclose(f);
    return 1;
}

/* ---- conhecimento da placa (hardware/pinos.md, docs/bancada.md) ---- */
static int proibido(int p)
{
    return p == 0 || p == 3 || p == 19 || p == 20 || (p >= 26 && p <= 37) || (p >= 43 && p <= 46);
}
static int defeituoso(int p) { return p == 16; }   /* bancada 14/11: GPIO 16 nao sobe */
static int iomux_spi2(int p, const char *papel)
{
    /* pinos nativos do FSPI no S3: CS0 10, D 11, CLK 12, Q 13 */
    if (!strcmp(papel, "CS")) return p == 10;
    if (!strcmp(papel, "MOSI")) return p == 11;
    if (!strcmp(papel, "SCK")) return p == 12;
    return 1;
}

typedef struct { const char *papel; int pino; } uso_t;

static void confere_conjunto(const char *grupo, const uso_t *u, int n)
{
    for (int i = 0; i < n; i++) {
        if (u[i].pino < 0) continue;
        CHECK(u[i].pino <= 48, "%s %s: GPIO %d existe no S3", grupo, u[i].papel, u[i].pino);
        CHECK(!proibido(u[i].pino), "%s %s: GPIO %d nao e de flash/PSRAM/strapping/USB/UART0", grupo, u[i].papel, u[i].pino);
        CHECK(!defeituoso(u[i].pino), "%s %s: GPIO %d nao e o GPIO 16 defeituoso desta placa", grupo, u[i].papel, u[i].pino);
    }
}

int main(int argc, char **argv)
{
    le_kconfig("../main/Kconfig.projbuild");
    le_kconfig("../components/lcd_spi/Kconfig");
    le_kconfig("../components/lcd_i80/Kconfig");
    le_kconfig("../components/input_gpio/Kconfig");
    le_kconfig("../components/input_mcp23017/Kconfig");
    if (argc > 1) {
        if (!le_sdkconfig(argv[1])) { printf("FALHOU: nao abri %s\n", argv[1]); return 1; }
        printf("configuracao: %s (sobre os padroes do Kconfig)\n", argv[1]);
        CHECK(valor("CONFIG_PORTATIL_TELA_SPI") && strcmp(valor("CONFIG_PORTATIL_TELA_SPI"), "n") ? 1 :
              ligado("CONFIG_PORTATIL_TELA_I80"),
              "o sdkconfig tem a escolha de tela (PORTATIL_TELA_*); se faltar, rode idf.py reconfigure");
    } else {
        printf("configuracao: padroes dos Kconfig\n");
    }

    const int spi = ligado("CONFIG_PORTATIL_TELA_SPI"), i80 = ligado("CONFIG_PORTATIL_TELA_I80");
    CHECK(spi + i80 == 1, "exatamente um driver de tela escolhido (SPI=%d, i80=%d)", spi, i80);
    printf("   tela usada pelo firmware: %s\n", spi ? "modulo SPI (lcd_spi)" : "shield paralelo (lcd_i80)");

    uso_t tela[16];
    int nt = 0;
    if (spi) {
        tela[nt++] = (uso_t){ "CS",   inteiro("CONFIG_LCD_SPI_PIN_CS", -1) };
        tela[nt++] = (uso_t){ "MOSI", inteiro("CONFIG_LCD_SPI_PIN_MOSI", -1) };
        tela[nt++] = (uso_t){ "SCK",  inteiro("CONFIG_LCD_SPI_PIN_SCLK", -1) };
        tela[nt++] = (uso_t){ "DC",   inteiro("CONFIG_LCD_SPI_PIN_DC", -1) };
        tela[nt++] = (uso_t){ "RST",  inteiro("CONFIG_LCD_SPI_PIN_RST", -1) };
        tela[nt++] = (uso_t){ "BL",   inteiro("CONFIG_LCD_SPI_PIN_BL", -1) };
        for (int i = 0; i < 4; i++) CHECK(tela[i].pino >= 0, "SPI %s tem GPIO", tela[i].papel);
        const int hz = inteiro("CONFIG_LCD_SPI_CLK_HZ", 0);
        int nativo = 1;
        for (int i = 0; i < 3; i++) nativo &= iomux_spi2(tela[i].pino, tela[i].papel);
        CHECK(hz <= 40000000 || nativo, "clock %d Hz: acima de 40 MHz so com CS/MOSI/SCK nos pinos nativos 10/11/12", hz);
        if (hz > 20000000) printf("   aviso: %d Hz em jumpers longos pode corromper; para diagnostico use 10-20 MHz\n", hz);
        const int mad = inteiro("CONFIG_LCD_SPI_MADCTL", 0), madp = inteiro("CONFIG_LCD_SPI_MADCTL_LANDSCAPE", 0);
        CHECK(!(mad & 0x20), "MADCTL retrato 0x%02X sem o bit MV", mad);
        CHECK(madp & 0x20, "MADCTL paisagem 0x%02X com o bit MV", madp);
    } else {
        static const char *D[8] = { "D0", "D1", "D2", "D3", "D4", "D5", "D6", "D7" };
        char nome[40];
        for (int i = 0; i < 8; i++) {
            snprintf(nome, sizeof nome, "CONFIG_LCD_I80_PIN_D%d", i);
            tela[nt++] = (uso_t){ D[i], inteiro(nome, -1) };
        }
        tela[nt++] = (uso_t){ "WR",  inteiro("CONFIG_LCD_I80_PIN_WR", -1) };
        tela[nt++] = (uso_t){ "DC",  inteiro("CONFIG_LCD_I80_PIN_DC", -1) };
        tela[nt++] = (uso_t){ "CS",  inteiro("CONFIG_LCD_I80_PIN_CS", -1) };
        tela[nt++] = (uso_t){ "RST", inteiro("CONFIG_LCD_I80_PIN_RST", -1) };
        tela[nt++] = (uso_t){ "RD",  inteiro("CONFIG_LCD_I80_PIN_RD", -1) };
    }
    confere_conjunto("tela", tela, nt);

    /* botoes: MCP23017 (so SDA/SCL no ESP32) ou GPIO direto (8 pinos) */
    const int mcp = ligado("CONFIG_PORTATIL_BOTOES_MCP23017"), gpio = ligado("CONFIG_PORTATIL_BOTOES_GPIO");
    CHECK(mcp + gpio == 1, "exatamente uma fonte de botoes escolhida (MCP23017=%d, GPIO=%d)", mcp, gpio);
    printf("   botoes: %s\n", mcp ? "MCP23017 por I2C (input_mcp23017)" : "GPIO direto (input_gpio)");
    uso_t bot[8];
    int nb = 0;
    if (mcp) {
        bot[nb++] = (uso_t){ "SDA", inteiro("CONFIG_INPUT_MCP_PIN_SDA", -1) };
        bot[nb++] = (uso_t){ "SCL", inteiro("CONFIG_INPUT_MCP_PIN_SCL", -1) };
        CHECK(bot[0].pino >= 0 && bot[1].pino >= 0, "SDA e SCL tem GPIO");
        const int addr = inteiro("CONFIG_INPUT_MCP_ADDR", 0);
        CHECK(addr >= 0x20 && addr <= 0x27, "endereco 0x%02X na faixa do MCP23017 (0x20-0x27)", addr);
        const int hz = inteiro("CONFIG_INPUT_MCP_FREQ_HZ", 0);
        CHECK(hz > 0 && hz <= 400000, "clock do I2C %d Hz (MCP23017 aceita ate 400 kHz em 3,3 V)", hz);
        if (hz > 100000 && ligado("CONFIG_INPUT_MCP_PULLUP_INTERNO"))
            printf("   aviso: %d Hz so com os pull-ups internos pode falhar; use 100 kHz ou 4,7 kOhm externos\n", hz);
    } else {
        static const char *BOT[8] = { "UP", "DOWN", "LEFT", "RIGHT", "A", "B", "START", "SELECT" };
        char nome[40];
        for (int i = 0; i < 8; i++) {
            snprintf(nome, sizeof nome, "CONFIG_INPUT_GPIO_%s", BOT[i]);
            bot[nb++] = (uso_t){ BOT[i], inteiro(nome, -1) };
        }
        /* sem CIMA nao se anda no Doom nem se sobe no menu; sem SELECT nao se sai do Tetris */
        CHECK(bot[0].pino >= 0, "botao CIMA tem GPIO (sdkconfig antigo fica com -1: ajuste no menuconfig)");
        CHECK(bot[7].pino >= 0, "botao SELECT tem GPIO (sdkconfig antigo fica com -1: ajuste no menuconfig)");
    }
    confere_conjunto("botao", bot, nb);

    /* nenhum GPIO usado duas vezes: tela x tela e tela x botoes
     * (input_gpio_init roda DEPOIS da tela e transformaria o pino da tela em entrada) */
    uso_t todos[24];
    int n = 0;
    for (int i = 0; i < nt; i++) todos[n++] = tela[i];
    for (int i = 0; i < nb; i++) todos[n++] = bot[i];
    int conflitos = 0;
    for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
            if (todos[i].pino >= 0 && todos[i].pino == todos[j].pino) {
                printf("   conflito: GPIO %d em %s e %s\n", todos[i].pino, todos[i].papel, todos[j].papel);
                conflitos++;
            }
    CHECK(conflitos == 0, "nenhum GPIO usado duas vezes (tela e botoes)");

    if (fails) { printf("\n%d FALHA(S)\n", fails); return 1; }
    printf("\npinos: todos os testes passaram\n");
    return 0;
}
