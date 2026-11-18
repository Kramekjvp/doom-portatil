/*
 * Modelo do controlador ILI9341 (so o que importa para "tela branca ou imagem").
 *
 * Recebe o que o driver manda pelo barramento (comandos, parametros, bytes de cor e o
 * pino RESET) e guarda o estado que o painel teria: reset feito, sleep, display ligado,
 * formato de pixel, MADCTL, janela e a memoria de video.
 *
 * Um ILI9341 real fica BRANCO (TN normalmente branco, backlight aceso) enquanto nao recebe
 * SLPOUT + DISPON validos: e exatamente o sintoma da bancada. ili_mostra_imagem() diz se,
 * com o que chegou, o painel sairia do branco, e por que nao.
 */
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define ILI_MAX 320

typedef struct {
    int      pino_rst;            /* -1 = RESET ligado ao reset da placa */
    bool     em_reset;            /* RESET em nivel baixo agora */
    bool     reset_visto;         /* houve pulso baixo->alto no RESET */
    uint32_t t_rst_baixo, t_rst_alto, dur_rst_ms;
    bool     cmd_durante_reset;   /* chegou comando com RESET baixo (o chip ignora) */

    bool     sleep;               /* true depois de reset; SLPOUT tira */
    bool     display_on;          /* DISPON */
    bool     invon;
    uint8_t  pixfmt;              /* 0x66 (18 bits) apos reset; o driver quer 0x55 */
    uint8_t  madctl;
    int      n_cmds;
    int      n_swreset;
    uint32_t t_primeiro_cmd, t_swreset, t_slpout, t_dispon, t_ultimo_cmd;
    bool     cmd_cedo_apos_swreset; /* comando < 5 ms depois do SWRESET */
    bool     cmd_cedo_apos_slpout;  /* comando < 5 ms depois do SLPOUT */

    int      c0, c1, p0, p1;      /* janela (CASET/PASET) */
    int      col, pag;            /* ponteiro de escrita do RAMWR */
    bool     janela_invalida;     /* CASET/PASET fora da tela ou invertido */
    bool     ram_aberta;          /* RAMWR em andamento (bytes de cor aceitos) */
    int      byte_pendente;       /* -1 ou o byte alto esperando o baixo */
    long     pixels_escritos;
    long     pixels_fora_da_janela;
    uint16_t mem[ILI_MAX][ILI_MAX];  /* [pagina][coluna] no espaco de enderecos do MADCTL */
} ili_t;

extern ili_t g_ili;

void     ili_reset_modelo(int pino_rst);
void     ili_pino(int pino, int nivel, uint32_t agora_ms);
void     ili_comando(uint8_t cmd, const uint8_t *param, size_t n, uint32_t agora_ms);
void     ili_dados_cor(const uint8_t *bytes, size_t n);
uint16_t ili_pixel(int col, int pag);
int      ili_largura(void);   /* colunas validas no MADCTL atual (240 ou 320) */
int      ili_altura(void);
/* true se o painel sairia da tela branca; se nao, *motivo explica (texto para o log) */
bool     ili_mostra_imagem(const char **motivo);
