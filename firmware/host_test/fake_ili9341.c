/* Modelo do ILI9341: ver fake_ili9341.h. Tempos conforme a folha de dados (sec. 8.2 e 15). */
#include <string.h>
#include "fake_ili9341.h"

ili_t g_ili;

void ili_reset_modelo(int pino_rst)
{
    memset(&g_ili, 0, sizeof g_ili);
    g_ili.pino_rst = pino_rst;
    g_ili.sleep = true;
    g_ili.pixfmt = 0x66;
    g_ili.c1 = 239;
    g_ili.p1 = 319;
    g_ili.byte_pendente = -1;
    /* sem pino de reset: o painel foi resetado junto com a placa */
    g_ili.reset_visto = (pino_rst < 0);
    for (int p = 0; p < ILI_MAX; p++)
        for (int c = 0; c < ILI_MAX; c++) g_ili.mem[p][c] = 0xFFFF;   /* lixo de memoria: branco */
}

int ili_largura(void) { return (g_ili.madctl & 0x20) ? 320 : 240; }
int ili_altura(void)  { return (g_ili.madctl & 0x20) ? 240 : 320; }

void ili_pino(int pino, int nivel, uint32_t agora_ms)
{
    if (pino != g_ili.pino_rst || pino < 0) return;
    if (!nivel && !g_ili.em_reset) {
        g_ili.em_reset = true;
        g_ili.t_rst_baixo = agora_ms;
    } else if (nivel && g_ili.em_reset) {
        g_ili.em_reset = false;
        g_ili.dur_rst_ms = agora_ms - g_ili.t_rst_baixo;
        g_ili.t_rst_alto = agora_ms;
        /* reset por hardware: volta tudo ao padrao */
        const int p = g_ili.pino_rst;
        ili_reset_modelo(p);
        g_ili.reset_visto = true;
        g_ili.t_rst_alto = agora_ms;
        g_ili.dur_rst_ms = agora_ms - g_ili.t_rst_baixo;
    }
}

static int be16(const uint8_t *p) { return (p[0] << 8) | p[1]; }

void ili_comando(uint8_t cmd, const uint8_t *param, size_t n, uint32_t agora_ms)
{
    if (g_ili.em_reset) { g_ili.cmd_durante_reset = true; return; }
    if (g_ili.n_cmds == 0) g_ili.t_primeiro_cmd = agora_ms;
    if (g_ili.n_swreset && agora_ms - g_ili.t_swreset < 5 && cmd != 0x01) g_ili.cmd_cedo_apos_swreset = true;
    if (g_ili.t_slpout && agora_ms - g_ili.t_slpout < 5) g_ili.cmd_cedo_apos_slpout = true;
    g_ili.n_cmds++;
    g_ili.t_ultimo_cmd = agora_ms;
    g_ili.ram_aberta = false;
    g_ili.byte_pendente = -1;

    switch (cmd) {
    case 0x01:                                   /* SWRESET */
        g_ili.n_swreset++;
        g_ili.t_swreset = agora_ms;
        g_ili.sleep = true;
        g_ili.display_on = false;
        g_ili.pixfmt = 0x66;
        g_ili.madctl = 0;
        g_ili.invon = false;
        break;
    case 0x11: g_ili.sleep = false; g_ili.t_slpout = agora_ms; break;          /* SLPOUT */
    case 0x10: g_ili.sleep = true; break;                                      /* SLPIN  */
    case 0x29: g_ili.display_on = true; g_ili.t_dispon = agora_ms; break;      /* DISPON */
    case 0x28: g_ili.display_on = false; break;                                /* DISPOFF */
    case 0x21: g_ili.invon = true; break;
    case 0x20: g_ili.invon = false; break;
    case 0x3A: if (n >= 1) g_ili.pixfmt = param[0]; break;
    case 0x36: if (n >= 1) g_ili.madctl = param[0]; break;
    case 0x2A:                                   /* CASET */
        if (n < 4) { g_ili.janela_invalida = true; break; }
        g_ili.c0 = be16(param); g_ili.c1 = be16(param + 2);
        if (g_ili.c0 > g_ili.c1 || g_ili.c1 >= ili_largura()) g_ili.janela_invalida = true;
        break;
    case 0x2B:                                   /* PASET */
        if (n < 4) { g_ili.janela_invalida = true; break; }
        g_ili.p0 = be16(param); g_ili.p1 = be16(param + 2);
        if (g_ili.p0 > g_ili.p1 || g_ili.p1 >= ili_altura()) g_ili.janela_invalida = true;
        break;
    case 0x2C:                                   /* RAMWR */
        g_ili.ram_aberta = true;
        g_ili.col = g_ili.c0;
        g_ili.pag = g_ili.p0;
        break;
    default: break;                              /* init de fabrica: aceito sem efeito */
    }
}

void ili_dados_cor(const uint8_t *bytes, size_t n)
{
    if (!g_ili.ram_aberta || g_ili.em_reset) return;
    for (size_t i = 0; i < n; i++) {
        if (g_ili.byte_pendente < 0) { g_ili.byte_pendente = bytes[i]; continue; }
        /* 16 bits por pixel: o ILI9341 recebe o byte ALTO primeiro */
        const uint16_t px = (uint16_t)((g_ili.byte_pendente << 8) | bytes[i]);
        g_ili.byte_pendente = -1;
        if (g_ili.pag > g_ili.p1) { g_ili.pixels_fora_da_janela++; continue; }
        if (g_ili.col < ILI_MAX && g_ili.pag < ILI_MAX) g_ili.mem[g_ili.pag][g_ili.col] = px;
        g_ili.pixels_escritos++;
        if (++g_ili.col > g_ili.c1) { g_ili.col = g_ili.c0; g_ili.pag++; }
    }
}

uint16_t ili_pixel(int col, int pag) { return g_ili.mem[pag][col]; }

bool ili_mostra_imagem(const char **motivo)
{
    const char *m = NULL;
    if (!g_ili.reset_visto)          m = "o pino RESET nunca deu o pulso baixo->alto";
    else if (g_ili.em_reset)         m = "o pino RESET ficou em nivel baixo";
    else if (g_ili.n_cmds == 0)      m = "nenhum comando chegou ao painel";
    else if (g_ili.sleep)            m = "painel continua em sleep (faltou SLPOUT)";
    else if (!g_ili.display_on)      m = "display desligado (faltou DISPON)";
    else if (g_ili.pixfmt != 0x55)   m = "formato de pixel nao e 16 bits (0x3A != 0x55)";
    else if (g_ili.pixels_escritos == 0) m = "nenhum pixel escrito na memoria";
    if (motivo) *motivo = m ? m : "ok";
    return m == NULL;
}
