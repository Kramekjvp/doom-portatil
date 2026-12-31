# Doom Portátil

Console portátil que roda **Doom**, **Tetris** e (em andamento) um emulador de Game Boy num
ESP32-S3 — começou como projeto da disciplina de Sistemas Embarcados (apresentado em 18/11/2026) e
segue para um protótipo com PCB própria e bateria ([`docs/plano-prototipo.md`](docs/plano-prototipo.md)).

## O projeto em 30 segundos

| | |
|---|---|
| Placa | ESP32-S3 N16R8 (16 MB de flash, 8 MB de PSRAM octal) — único microcontrolador ([ADR-0012](docs/adr/0012-esp32-s3-unico.md)) |
| Tela | módulo TFT 2,8" ILI9341, 240×320, SPI — [ADR-0013](docs/adr/0013-spi-tela-contingencia.md) |
| Botões | 8 botões direto nos GPIO ([ADR-0014](docs/adr/0014-pcb-integrada-e-energia.md)); o MCP23017 (I²C) segue no firmware como alternativa |
| Energia | LiPo com carregador na PCB (planejado, ADR-0014); hoje pelo USB |
| Software | ESP-IDF 6.0.3 + FreeRTOS; Doom via doomgeneric |
| Ambiente | Windows, Git/GitHub (`docs/dev-environment.md`) |

## Onde estamos (2026-12-31)

Detalhe e níveis de prova: [`docs/tasks.md`](docs/tasks.md).

- **No PC (simulador e testes):** Tetris, launcher (menu) e Doom funcionam.
- **Na placa:** launcher e Tetris com imagem na tela SPI e os 8 botões em GPIO, num ESP32-WROOM-32U
  (17/11). O ESP32-S3 estava com os pinos sem solda; o shield paralelo antigo nunca respondeu
  ([`docs/bancada.md`](docs/bancada.md)).
- **Doom na placa:** precisa do S3 (PSRAM); o link estoura a DRAM em 31.728 bytes (a corrigir).
- **Próximo:** soldar o S3, esquema da PCB no KiCad, revisão com o professor, bateria e emulador
  ([`docs/plano-prototipo.md`](docs/plano-prototipo.md)).

## Mapa do repositório

```
doom-portatil/
├── firmware/            projeto ESP-IDF do ESP32-S3 (esta pasta É o projeto)
│   ├── main/            laço de quadros da placa
│   ├── components/      camadas: game_api, game_registry, launcher, tetris_*, doom_game, lcd_spi, lcd_i80, input_gpio, input_mcp23017
│   ├── sim/             simulador no PC (Doom e Tetris sem hardware)
│   └── host_test/       testes no PC
├── third_party/         doomgeneric (submódulo, GPL)
├── tools/               preparar_wad.sh, lcd_teste_gpio/, lcd_teste_spi/ (testes isolados da tela)
├── hardware/            bom.md (lista de materiais), pinos.md (pinos e pendências)
├── docs/                requisitos, tarefas, ambiente, histórico e adr/ (decisões)
├── wad/                 doom1.wad local (não vai para o git)
├── CLAUDE.md            guia curto para continuar o projeto (humano ou IA)
└── README.md
```

## Comece por aqui

```bash
git clone --recurse-submodules <url-do-repositório>
cd doom-portatil/firmware/host_test && make       # testes no PC (gcc: MSYS2, WSL ou Linux)
```

Build e gravação na placa, simulador, pinos e riscos da primeira compilação:
[`firmware/README.md`](firmware/README.md).

## Documentação

- [`docs/tasks.md`](docs/tasks.md) — quadro de tarefas (**fonte de verdade** do que está feito)
- [`docs/plano-prototipo.md`](docs/plano-prototipo.md) — decisões, sequência e compras do protótipo com PCB
- [`docs/requirements.md`](docs/requirements.md) — requisitos formais
- [`docs/bancada.md`](docs/bancada.md) — diário de bancada: o diagnóstico da tela, passo a passo
- [`docs/adr/`](docs/adr/README.md) — decisões de arquitetura (índice e situação de cada uma)
- [`docs/historico.md`](docs/historico.md) — as arquiteturas anteriores e o mapa de caminhos antigos → novos
- [`docs/dev-environment.md`](docs/dev-environment.md) — ambiente de desenvolvimento

## Créditos e licenças

- `firmware/components/tetris_core`: regras do Tetris, **autoria da dupla do projeto**.
- `third_party/doomgeneric`: [ozkl/doomgeneric](https://github.com/ozkl/doomgeneric), GPL-2.0
  (código do Doom da id Software).
- Game Boy: Peanut-GB (e, depois, o fork Walnut-CGB) — manter a cadeia de autoria na documentação.
- WAD do Doom e ROMs são dados de jogo: **não** são versionados. ROMs só *homebrew* de distribuição
  livre ou de cartucho próprio.