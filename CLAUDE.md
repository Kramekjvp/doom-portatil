# CLAUDE.md

Guia curto para continuar este projeto — humano ou IA. Comandos de build e teste **não**
ficam aqui: estão em `firmware/README.md` (evita duas cópias para manter).

## Contexto

Console portátil que roda Doom e Tetris (e, em andamento, um emulador de Game Boy) num
**ESP32-S3 único** (ADR-0012), com o módulo de tela ILI9341 **SPI** de 2,8" (ADR-0013) e botões
direto nos GPIO. Foi apresentado na disciplina de Sistemas Embarcados em 18/11/2026; o próximo
passo é um protótipo com **PCB integrada e bateria** (ADR-0014, `docs/plano-prototipo.md`).
Arquiteturas anteriores (Raspberry Pi; S3 + C3; tela paralela i80) são histórico: `docs/historico.md`.

## Onde está cada coisa

- `README.md` — visão geral e mapa do repositório
- `docs/tasks.md` — **fonte de verdade** do que está feito, com nível de prova (escrito / PC / compila / placa)
- `docs/plano-prototipo.md` — decisões, sequência e compras do protótipo com PCB
- `docs/bancada.md` — diário de bancada: o diagnóstico da tela (não repita testes já feitos)
- `docs/requirements.md`, `docs/adr/` — requisitos e decisões (índice em `docs/adr/README.md`)
- `firmware/README.md` — camadas, build, gravação, testes, riscos da primeira compilação
- `hardware/pinos.md` — pinos e pendências de hardware; `hardware/bom.md` — materiais

## Regras do código

- Cada camada só conhece a de baixo. **Jogos nunca leem GPIO nem falam com a tela**: só usam
  `game_api` (`game.h`, `input.h`, `gfx.h`). Só os drivers (`lcd_spi`, `lcd_i80`, `input_mcp23017`,
  `input_gpio`) tocam hardware.
- A lista de jogos existe num lugar só: `components/game_registry`.
- Validar no PC (`host_test`, `sim`) antes de ir à placa; o simulador compila os mesmos fontes.
- Comentários e mensagens em C/Makefile/shell ficam **sem acento** (evita problema de
  codificação em terminais Windows); a documentação `.md` é em português **com** acentos.

## Convenções

- Commits: `tipo: descrição curta` (`feat`, `fix`, `docs`, `chore`, `test`).
- Decisão de arquitetura nova → ADR em `docs/adr/`. ADR substituída fica marcada
  "Superada", não é apagada.
- Item concluído ou novo → atualizar `docs/tasks.md` no mesmo commit, dizendo o **nível de prova**.
- Fins de linha: LF (`.gitattributes`). Não versionar `build/`, `sdkconfig`, WAD nem ROMs.

## Pegadinhas conhecidas

- **Na placa rodaram launcher e Tetris com imagem (17/11), mas num ESP32-WROOM-32U**
  (`firmware/compilar_esp32.ps1`, sem Doom, pinos próprios em `hardware/pinos.md`). O S3 estava com os
  pinos **sem solda**: tela branca e falhas aleatórias ali eram mau contato. Doom nunca rodou na placa.
- **ESP32 clássico:** os GPIO 6–11 são da flash interna; os pinos do S3 não servem nele.
- **Botões:** o MCP23017 queimou num curto (alimentação invertida) e saiu do projeto. No S3, o padrão do
  `menuconfig` ainda é o MCP23017: troque para GPIO direto. Pinos da PCB: `docs/plano-prototipo.md`.
- **Tela paralela (shield):** saiu do projeto (ADR-0008 superada); o painel nunca respondeu
  (`docs/bancada.md`). O `lcd_i80` fica como histórico.
- **Módulo SPI:** hoje com VCC em 5 V; com bateria será 3,3 V (pode exigir fechar o jumper J1 do módulo).
- **Pinos do S3 N16R8:** evitar 0, 3, 19, 20, 26–37 (flash/PSRAM octal) e 43–46; 38 e 48 podem ser o LED RGB.
- **Build sem o Doom:** use a **variável de ambiente** `PORTATIL_SEM_DOOM=1` (PowerShell:
  `$env:PORTATIL_SEM_DOOM = "1"`, depois `idf.py reconfigure`). A flag `-D` **não funciona**: o ESP-IDF
  lê os `REQUIRES` antes de ver variáveis do CMake.
- **ESP-IDF 6:** cada componente declara o que usa (`main` precisa de `esp_timer`, `esp_system`,
  `esp_hw_support`, `log`). Erro "X.h: No such file" costuma ser `REQUIRES` faltando.
- **Doom no link:** estoura a DRAM em 31.728 bytes (13/11); falta mover o `.bss` do Doom para a PSRAM.
- **Doom não é reentrante:** depois de sair, só reiniciando o chip. Zona de 6 MB na PSRAM.
- **WAD:** na placa só cabe o `doom1.wad` shareware (~4 MB, partição de 6 MB); o Freedoom (28 MB) só roda no simulador.
- **ESP-IDF:** `sdkconfig.defaults` só vale enquanto não existe `sdkconfig` gerado. Mudou a tabela de
  partições → `idf.py erase-flash`.
- **Áudio (I²S)** costuma conflitar com pinos da tela; é a última camada a entrar (ADR-0005).
- **Walnut-CGB é um fork**, não a biblioteca oficial: manter a cadeia de autoria (Peanut-GB → fork CGB → Walnut-CGB).
- **Submódulo movido:** o doomgeneric está em `third_party/doomgeneric`; o nome interno do submódulo
  (`firmware-s3/third_party/doomgeneric` no `.gitmodules`) é herança do layout antigo e funciona assim.