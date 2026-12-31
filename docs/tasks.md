# Quadro de tarefas

Reescrito em 2026-11-14, depois da bancada da tela (`docs/bancada.md`). A apresentação de 18/11/2026 passou
(console no ESP32-WROOM-32U, ver Fase 7). **Próxima meta: o protótipo com PCB própria** (Fase 9), com
Doom e emulador de Game Boy na placa e bateria: decisões, sequência e compras em **`docs/plano-prototipo.md`**.

`[x]` = feito no nível indicado · `[ ]` = pendente. Níveis de prova, do mais fraco ao mais forte:

| Nível | Significa |
|---|---|
| **escrito** | o código existe, sem nenhuma validação |
| **PC** | validado no simulador ou no `host_test`; nunca compilado para a placa |
| **compila** | compilou com o ESP-IDF; nunca rodou na placa |
| **placa** | rodou na placa e o resultado foi conferido |

## Onde estamos em uma frase

Em 17/11/2026 o launcher e o Tetris rodaram **na placa** (ESP32-WROOM-32U, tela SPI, botões em GPIO);
o S3 voltou para a gaveta por estar com os pinos sem solda. Próximos passos: soldar o S3, esquema da
PCB no KiCad, revisão com o professor, Doom na placa, bateria e emulador (`docs/plano-prototipo.md`).

## Repositório (fazer primeiro)
- [x] Commitar as correções que estavam só na máquina local (`main/CMakeLists.txt`,
  `game_registry/CMakeLists.txt`, `tools/lcd_teste_gpio/`): conferido no git em 31/12
- [x] ~~Mudar o padrão `LCD_I80_PIN_D5` de 16 para 12~~: dispensado, a tela paralela saiu do projeto
  (ADR-0008 superada). O padrão segue 16 no `Kconfig` do `lcd_i80`, que fica só como histórico
- [ ] Merge do branch `chore/reorganizacao` na `master`. Em 31/12 o branch estava 10 commits à frente da
  `master` e 3 commits à frente do `origin` (sem push)

## Fase 0 — Fundação
- [x] Estrutura do repositório e reorganização de 2026-11-12 (`docs/historico.md`)
- [x] Requisitos (`docs/requirements.md`) e ADRs 0001 a 0013 (`docs/adr/`)
- [x] **placa** — ESP-IDF 6.0.3 instalado; `hello_world` rodou na placa
- [ ] Confirmar com o professor o nível de profundidade esperado e a arquitetura (S3 único)
- [ ] Refazer `docs/architecture.svg` (S3 único, tela, botões) — ao concluir o projeto

## Fase 1 — Bancada (resultados de 13 e 14/11)
- [x] **placa** — firmware único sem o Doom: compila (ESP-IDF 6.0.3), grava e roda até o launcher
  (PSRAM de 8 MB ok, `lcd_i80` "pronto", "launcher iniciado", sem reinício)
- [x] **placa** — alimentação: 5 V da placa = 4,68 V, 3V3 = 3,32 V; regulador do shield em 3,3 V
- [x] **placa** — diagnóstico da tela paralela (`docs/bancada.md`): fiação, alimentação e sinais
  chegam ao shield, **mas o painel não responde** (ID constante, tela sempre branca)
- [x] **placa** — GPIO 16 da placa não sobe: LCD_D5 movido para o GPIO 12
- [x] **placa** — imagem na tela física: com o módulo SPI, em 17/11 (Fase 2)
- [x] ~~Conferir o cabo flexível do shield paralelo~~: dispensado, a tela paralela saiu do projeto
- [x] **escrito** — CIMA = GPIO 4 e SELECT = GPIO 5 (livres com a tela SPI); `test_pinos` confere (16/11)
- [x] **PC** — `input_mcp23017` (8 botões na porta A do MCP23017, I²C SDA 6 / SCL 7, 0x20), escolhido no
  `menuconfig` (padrão) no lugar do `input_gpio`; `host_test/test_mcp` com modelo do chip; firmware
  sem o Doom **compila** com ele (16/11)
- [x] ~~**placa** — ligar o MCP23017 e os 8 botões~~: o MCP23017 queimou num curto em 17/11 e saiu do
  projeto (ADR-0014). Os 8 botões direto nos GPIO funcionaram com menu e Tetris (Fase 7)
- [ ] Doom na placa: o link **estoura a DRAM em 31.728 bytes** (build com Doom, 13/11).
  Caminho previsto: `CONFIG_SPIRAM_ALLOW_BSS_SEG_EXTERNAL_MEMORY` e `.bss` do Doom na PSRAM
- [ ] Gravar o `doom1.wad` na partição `wad` e rodar o Doom
- [ ] Medir na placa: quadros/s, heap livre (zona de 6 MB), tamanho do binário

## Fase 2 — Contingência da tela (ADR-0013)
- [ ] Decidir e, se for o caso, comprar o módulo ILI9341 SPI de 2,8" (conferir: ILI9341, SPI,
  pinos soldados, entrega até segunda-feira 16/11)
- [x] **PC** — componente `lcd_spi` com o contrato de `gfx.h` e escolha no `menuconfig`; o `lcd_spi.c`
  real roda no `host_test/test_lcd_spi` contra um modelo do ILI9341: init, cores, ordem dos bytes,
  recorte e paisagem corretos (16/11). `test_pinos` confere o `sdkconfig` gravado: sem conflito
- [x] **placa** — a tela branca no S3 (16 e 17/11) era **mau contato: os pinos do S3 estavam sem solda**.
  No ESP32-WROOM-32U, com pinos soldados, o mesmo módulo mostrou o menu e o Tetris (17/11, Fase 7)
- [x] **placa** — barras de cor e launcher e Tetris na tela SPI (ESP32-WROOM-32U, 17/11)
- [ ] Doom na tela SPI (Fase 9)

## Fase 3 — Botões definitivos
- [x] MCP23017 (ADR-0012), com o GPIO direto como alternativa no `menuconfig`
- [x] **PC** — pinos I²C (SDA 6, SCL 7), endereço 0x20 e componente `input_mcp23017` (`hardware/pinos.md`)
- [ ] Jogar o Doom inteiro pelos botões físicos (RF02)

## Fase 4 — Software já escrito (resumo)
- [x] **placa** (boot) — `main/`, `game_registry` e `launcher` compilam e rodam até iniciar o launcher (visto no log; sem imagem na tela)
- [x] **compila** — `lcd_i80`, `input_gpio`, `game_api`, Tetris
- [x] **PC** — regras, fluxo e desenho do Tetris (`host_test`)
- [x] **PC** — Doom (`doom_game`) e simulador (`firmware/sim/`), com WAD real
- [ ] Doom na placa: os objetos compilam, **o link falha por DRAM** (Fase 1)
- [x] **PC** — `lcd_spi` (Fase 2, `host_test/test_lcd_spi`)
- [x] **PC** — barras de teste do `main.c`: a linha 212 ficava preta (azul começava em `2*h/3`); corrigido

## Fase 5 — Energia (decidida na ADR-0014)
- [x] **escrito** — bateria e liga/desliga entram, na própria PCB (RF04 e RF05 com critério de aceite)
- O resto segue na Fase 9

## Fase 6 — Montagem física
- Substituída pela Fase 9 (placa perfurada de validação, PCB integrada e case a partir dela)

## Fase 7 — Fechamento (18/11)
- [ ] Demonstração pelo **simulador** (Doom, Tetris e launcher) como garantia: gravar também um vídeo
- [x] **PC** — Plano B pronto (`docs/plano-b.md`): `firmware/sim/rodar_simulador.bat` abre o simulador com
  dois cliques e `empacotar_plano_b.bat` monta a pasta do pendrive (exe + SDL2.dll + WAD). Em 17/11: recompilado,
  `make test-headless` passou e a pasta solta abriu o Doom a 63 quadros/s fora do MSYS2
- [x] **Placa (tela)** — Reserva no ESP32-WROOM-32U (`firmware/compilar_esp32.ps1`, pinos em `hardware/pinos.md`):
  menu + Tetris sem o Doom, 4 MB de flash, sem PSRAM. Em 17/11 compilou (194 KB), os testes do PC da tela e do
  MCP23017 passaram com os pinos novos, gravou na COM6 e o **menu apareceu na tela**. Na placa de expansão, os
  fios de dados vão na fileira **S** de cada GPIO (V = alimentação, G = GND)
- [x] **Placa** — Botões direto nos GPIO do ESP32 (32, 33, 25, 14, 16, 17, 4, 13; `hardware/pinos.md`):
  o MCP23017 se danificou num curto em 17/11. Em 17/11, na placa: menu na tela, entrar no Tetris e jogar com os
  botões funcionou. No menu a seleção não se move porque, sem o Doom, ele tem um único item (o Tetris)
- [ ] Relatório e slides: arquitetura, decisões e o **diagnóstico da bancada** (`docs/bancada.md`)
  como resultado, inclusive o caminho Raspberry Pi → dois ESP32 → S3 único → tela SPI
- [ ] Ensaiar a apresentação
- [x] Revisar as ADRs 0008 a 0013 (31/12): 0008 superada pela 0013; 0011 e 0013 aceitas; 0009 e 0010
  seguem propostas até o Doom rodar na placa

## Fase 8 — Extensão condicional (ver ADR-0005)
O emulador de Game Boy passou para a Fase 9.
- [ ] Walnut-CGB (Game Boy Color)
- [ ] Áudio: espaço do MAX98357A na PCB (Fase 9); software e montagem depois
- [ ] microSD: fora desta versão (o módulo SPI de 2,8" traz o próprio slot; conferir pinos se voltar)

## Fase 9 — Protótipo com PCB própria (`docs/plano-prototipo.md`, ADR-0014)
- [ ] Soldar os pinos do S3 e testar a tela do módulo com VCC em 3,3 V (jumper J1)
- [ ] Esquema no KiCad em `hardware/pcb/` (S3 pela referência da Espressif, energia, tela, botões, som)
- [ ] Conversa com o professor (revisão do esquema) e pergunta sobre a impressora 3D do departamento
- [ ] Compras da validação (lista no plano)
- [ ] Doom na placa: `.bss` na PSRAM, WAD gravado, retrato 240×150, quadros/s medidos
- [ ] Placa perfurada com a energia em módulos: liga pela bateria, troca para o USB sem reiniciar, ADC confere
- [ ] Padrões do `input_gpio` no mapa de GPIO da PCB
- [ ] Layout no KiCad com pontos de teste e 0 Ω; revisão; orçamento real; pedido da PCB
- [ ] Emulador Peanut-GB (ROM homebrew) no simulador e na placa
- [ ] Case a partir do contorno da PCB (impressão 3D ou sanduíche de acrílico)
- [ ] Montagem e teste da PCB: 1 h na bateria, 10 ciclos liga/desliga