# Pinos e pendências de hardware

Placa: ESP32-S3 N16R8 DevKitC (e, como reserva, o ESP32-WROOM-32U, seção própria abaixo).
Tela em uso: **módulo SPI ILI9341 de 2,8"** (ADR-0013). As seções do shield paralelo (i80) e do
MCP23017 ficam como histórico: os dois saíram do projeto (ADR-0008 superada, ADR-0014). Os pinos
abaixo são os **padrões do código** e podem ser mudados em `idf.py menuconfig`. O mapa de GPIO
proposto para a PCB está em `docs/plano-prototipo.md`.

Evite os pinos 0, 3, 19, 20 (strapping/USB), 26–37 (flash/PSRAM octal), 43–46; os 38 e 48
podem ser o LED RGB, conforme a placa.

## Tela (`lcd_i80`)

| Sinal | GPIO | Sinal | GPIO |
|---|---|---|---|
| LCD_D0 | 4 | LCD_WR | 8 |
| LCD_D1 | 5 | LCD_RS (DC) | 9 |
| LCD_D2 | 6 | LCD_CS | 10 |
| LCD_D3 | 7 | LCD_RST | 14 |
| LCD_D4 | 15 | LCD_RD | 21 (fica em nível alto; `-1` = ligar em 3V3) |
| LCD_D5 | **12** (o padrão do código ainda é 16) | Clock | 10 MHz |
| LCD_D6 | 17 | MADCTL retrato / paisagem | 0x48 / 0x28 |
| LCD_D7 | 18 | | |

A ordem D0..D7 é livre (o LCD_CAM roteia qualquer GPIO), mas cada Dn do chip tem de ir ao
Dn do shield.

**LCD_D5 no GPIO 12:** o GPIO 16 desta placa não sobe a nível alto (0 V na ponta do fio, mesmo
sem o shield). O D5 foi movido para o GPIO 12 na fiação e no programa `tools/lcd_teste_gpio`.
**Pendente:** `LCD_I80_PIN_D5` no `components/lcd_i80/Kconfig` ainda diz 16; ajuste no `menuconfig`
ou mude o padrão.

## Botões no MCP23017 (`input_mcp23017`, padrão — ADR-0012)

Escolha em `idf.py menuconfig` → "Portatil (firmware unico)" → "Botoes do console".

| Pino do MCP23017 (DIP-28) | Liga em | Observação |
|---|---|---|
| 9 VDD | 3V3 da placa | **não** no 5V: o I²C ficaria em 5 V nos pinos do ESP32 |
| 10 VSS | GND | |
| 12 SCL | GPIO 7 | |
| 13 SDA | GPIO 6 | |
| 15, 16, 17 (A0, A1, A2) | GND | endereço 0x20 |
| 18 RESET | 3V3 | **obrigatório**: solto, o chip fica em reset e não responde |
| 21–28 (GPA0–GPA7) | botões → GND | GPA0 CIMA, GPA1 BAIXO, GPA2 ESQUERDA, GPA3 DIREITA, GPA4 A, GPA5 B, GPA6 START, GPA7 SELECT |
| 1–8 (GPB0–GPB7), 19–20 (INTB, INTA) | não usados | |

- Pull-up dos botões: o interno do MCP23017 (100 kΩ), ligado pelo firmware. Não precisa de resistor.
- Pull-up do I²C: os internos do ESP32 bastam a 100 kHz com fios curtos. Se falhar, ponha 4,7 kΩ do
  SDA e do SCL ao 3V3. Módulos (placa azul com o chip) costumam já trazer esses resistores e jumpers
  de endereço.
- Ao ligar, o log diz `MCP23017 pronto em 0x20`. Se não responder, o firmware varre o barramento e
  imprime onde algum chip respondeu (endereço errado) ou "ninguém respondeu" (alimentação, RESET,
  SDA/SCL trocados). A tela continua funcionando sem os botões.

## Botões em GPIO direto (`input_gpio`, bancada)

| Botão | GPIO | Botão | GPIO |
|---|---|---|---|
| BAIXO | 1 | A (girar / atirar) | 41 |
| ESQUERDA | 2 | B (queda / usar) | 40 |
| DIREITA | 42 | START (pausa) | 39 |
| CIMA | 4 | SELECT | 5 |

Cada botão liga o GPIO ao **GND** (pull-up interno; solto = 1, apertado = 0). Botão táctil de
4 pernas: use duas pernas **diagonais** (as do mesmo lado são ligadas entre si).

CIMA (GPIO 4) e SELECT (GPIO 5) entraram em 16/11, nos pinos liberados pela tela SPI. Um `sdkconfig`
já gerado **mantém o valor antigo (-1)**: mude em `idf.py menuconfig` → "Entrada: botoes em GPIO
direto" ou apague o `sdkconfig`. O `host_test/test_pinos` acusa CIMA/SELECT sem GPIO.
No Doom, CIMA é andar para a frente; SELECT sai do Tetris e faz strafe/troca de arma no Doom.
Com o shield paralelo, 4 e 5 são LCD_D0/D1: escolha outros.

## Shield paralelo: o que a bancada mostrou (2026-11-14, ver `docs/bancada.md`)

- Alimentação por **5V e GND** funciona (backlight acende, regulador U1 em 3,3 V). O pino **3.3V** do
  J4 é **entrada** e mede 0 V com o jumper J1 aberto: não ligue o 3V3 da placa nele; deixe o J1 aberto.
- **RD controla o sentido dos buffers de dados.** Com RD alto o ESP32 escreve; com RD baixo o buffer
  devolve dados e, se o ESP32 estiver dirigindo o mesmo fio, a tensão cai a ~1,5 V. Mantenha o RD
  **alto** em qualquer teste de escrita.
- Os 13 sinais chegam aos pinos do shield com o nível certo (D5 já no GPIO 12), mas **o painel não
  responde**: leitura de ID constante e tela sempre branca. O shield é o principal suspeito.
- Detalhes dos testes e do que não foi provado: `docs/bancada.md`.

## Módulo SPI ILI9341 2,8" (ADR-0013; imagem na placa em 16/11, depois de refazer as conexões)

| Pino do módulo | Liga em | Observação |
|---|---|---|
| VCC | 5V da placa | J1 do módulo aberto (o regulador do módulo gera 3,3 V); confirmar no anúncio |
| GND | GND | |
| CS | GPIO 10 | pino nativo do SPI2 |
| SDI (MOSI) | GPIO 11 | pino nativo do SPI2 |
| SCK | GPIO 12 | pino nativo do SPI2 |
| DC | GPIO 9 | |
| RESET | GPIO 14 | |
| LED (backlight) | 3V3 | |
| SDO (MISO) | GPIO 13 (opcional) | só o `tools/lcd_teste_spi` usa, para ler o ID do painel |
| T_* (touch), SD_* | não usados | |

Com a tela SPI, os GPIOs 4–8, 15–18 e 21 ficam livres (os botões em GPIO direto cabem sem o MCP23017).

## Reserva: ESP32-WROOM-32U em placa de expansão (17/11)

Plano para a apresentação caso o S3 continue com mau contato (o S3 veio com os pinos **sem solda**).
Chip lido pelo `esptool`: ESP32-D0WDQ6 rev 1.0, flash de 4 MB, sem PSRAM, ponte USB CP210x.
Firmware: `firmware/compilar_esp32.ps1` (menu + Tetris, **sem o Doom**), configuração em
`firmware/sdkconfig.defaults.esp32` e `firmware/partitions_esp32.csv`. O build do S3 não muda.

No ESP32 clássico os GPIO 6–11 são da flash interna: os pinos do S3 (9, 10, 11, 6, 7) **não servem**.

| Sinal | S3 | ESP32-32U |
|---|---|---|
| Tela CS | 10 | **5** |
| Tela SDI (MOSI) | 11 | **23** |
| Tela SCK | 12 | **18** |
| Tela DC | 9 | **27** |
| Tela RESET | 14 | **26** |
| Tela VCC / LED / GND | 5V / 3V3 / GND | 5V (ou VIN) / 3V3 / GND |
| MCP23017 SDA | 6 | **21** |
| MCP23017 SCL | 7 | **22** |

O resto do MCP23017 não muda (VDD e RESET no 3V3, A0–A2 e VSS no GND). Monitor serial: 115200 na
COM do CP210x (`/dev/ttyUSB0` no Linux).

Na placa de expansão cada GPIO tem três fileiras: **S** = o sinal (fios de dados), **V** = alimentação
(3,3 V ou 5 V conforme o jumper), **G** = GND.

**Botões direto nos GPIO (padrão do build do ESP32 desde 17/11).** O MCP23017 da montagem se danificou
num curto (chip com alimentação invertida: brownout em laço; depois prendia SDA/SCL em 0 V e chegou a
travar o CP210x). Cada botão liga o pino **S** do GPIO a um **G**; pull-up interno, sem resistor.

| Botão | GPIO | Botão | GPIO |
|---|---|---|---|
| CIMA | 32 | A | 16 |
| BAIXO | 33 | B | 17 |
| ESQUERDA | 25 | START | 4 |
| DIREITA | 14 | SELECT | 13 |

Evitados: 0, 2, 5, 12, 15 (boot), 6–11 (flash), 1 e 3 (serial), 34–39 (só entrada, sem pull-up).
Para voltar ao MCP23017, troque `PORTATIL_BOTOES_GPIO` por `PORTATIL_BOTOES_MCP23017` em
`sdkconfig.defaults.esp32` e apague `sdkconfig.esp32` antes de compilar.

## Pendências

- **5 V:** a placa do S3 entrega 4,68 V no pino de 5 V (medido em 14/11); suficiente para o shield.
- **Cabo flexível do shield paralelo:** conferência visual ainda não feita.
- **MCP23017:** pinos I²C (SDA, SCL) e endereço no S3 a definir (ou dispensar, ver `docs/tasks.md`).
- **microSD:** o slot do shield paralelo compartilha pinos com a tela; o módulo SPI traz o próprio
  slot. O cartão ainda não foi comprado.
- **Áudio (I²S):** costuma conflitar com pinos da tela em projetos parecidos; só entra por último.