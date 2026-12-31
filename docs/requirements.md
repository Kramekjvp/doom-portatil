# Requisitos — Doom Portátil

Atualizados em 2026-12-31, após a ADR-0014 (PCB integrada, bateria, botões em GPIO). Cada
requisito mantém um critério de aceite verificável.

## Requisitos funcionais

**RF01 — Doom rodando no ESP32-S3**
O ESP32-S3 executa o doomgeneric (ESP-IDF/FreeRTOS) e desenha direto no módulo de tela
ILI9341 SPI (ADR-0013), em retrato, reduzido para 240×150 (`docs/plano-prototipo.md`).
*Critério de aceite:* o Doom inicia e é jogável na tela física, sem outro dispositivo
além do próprio S3 e dos botões.

**RF02 — Entrada por D-pad e botões de ação**
O sistema reconhece D-pad e 2 botões de ação (A, B), além de START e SELECT. Os botões
são lidos pelo próprio S3, **direto nos GPIO** (ADR-0014). O expansor MCP23017 (I²C) segue
no firmware como alternativa, mas saiu do projeto.
*Critério de aceite:* joga-se o Doom inteiro pelos botões físicos.

**RF03 — Launcher com Tetris e Doom**
Um menu escolhe o jogo (ADR-0011). O Doom roda uma vez por boot: ao sair, o chip
reinicia e o menu volta limpo.
*Critério de aceite:* da tela do menu entra-se no Tetris e no Doom, e volta-se ao menu.

**RF04 — Alimentação por bateria**
LiPo 1S recarregável pelo USB-C, com carregador e regulador na PCB, e a tensão lida pelo
ADC do S3 por um divisor resistivo (ADR-0014).
*Critério de aceite:* 1 h jogando só na bateria; com o cabo USB ligado o console troca de
fonte sem reiniciar; o launcher mostra a carga e ela confere com o multímetro (±0,1 V).

**RF05 — Liga/desliga**
Chave física no EN do regulador de 3,3 V: corta o console por hardware, sem depender do
jogo; a bateria continua carregando com o console desligado (ADR-0014).
*Critério de aceite:* 10 ciclos liga/desliga voltam sempre ao menu sem erro; com a chave
desligada e o USB ligado, a bateria carrega.

> O antigo RF03 (protocolo serial C3 → S3) foi removido com a ADR-0012.

## Requisitos não funcionais

**RNF01 — Plataforma**
ESP32-S3 N16R8 (16 MB de flash, 8 MB de PSRAM octal), ESP-IDF 6.0.x com FreeRTOS.

**RNF02 — Portabilidade do source port**
doomgeneric com um backend próprio que escreve na tela pelo contrato `gfx.h` (hoje o driver
`lcd_spi`; ADR-0002, ADR-0010, ADR-0013).

**RNF03 — Validação no PC antes do hardware**
Lógica, controles e jogos rodam no simulador e no `host_test` sem a placa (ADR-0010),
para que a ida à placa teste só o que é de hardware.

## Fora do MVP (extensão condicional — ver ADR-0005)

A apresentação de 18/11/2026 mostrou RF02 e RF03 na placa (sem o Doom). O protótipo seguinte
(`docs/plano-prototipo.md`) traz o emulador de Game Boy para o escopo, depois do pedido da PCB, e
deixa o espaço do som na placa.

- **Entra no protótipo:** Game Boy (Peanut-GB), só com ROM *homebrew* ou dump de cartucho próprio.
- **Espaço na PCB, sem montar:** áudio (I²S + MAX98357A).
- **Ainda fora:** Game Boy Color (Walnut-CGB) e cartão microSD (ROMs, saves, configuração ficam
  na flash de 16 MB).
