# Plano do protótipo (fevereiro e março de 2027)

Escrito em 31/12/2026, a partir de uma sessão de perguntas e respostas sobre cada decisão.
Meta: um console portátil vertical, com **PCB própria**, bateria, Doom e emulador de Game Boy
**na placa**. As datas são referência, não prazo duro: o Kramek está de férias e pode dedicar
mais de 10 h por semana. A decisão de arquitetura está na [ADR-0014](adr/0014-pcb-integrada-e-energia.md).

## Decisões

| # | Decisão | Por quê |
|---|---|---|
| 1 | **PCB integrada**: módulo ESP32-S3-WROOM-1 N16R8 soldado na placa pela fábrica (JLCPCB ou PCBWay, serviço de montagem) | a fábrica faz a solda SMD fina; o professor revisa o projeto |
| 2 | **Esquema no KiCad antes da conversa com o professor** | ele julga um circuito concreto, e o esquema fica no repositório |
| 3 | **Placa perfurada** antes do pedido da PCB | valida o circuito; é também o protótipo que funciona enquanto a PCB não chega |
| 4 | Tela: o **módulo ILI9341 de 2,8"** atual, encaixado em barra de pinos fêmea, alimentado com **3,3 V** | o driver `lcd_spi` já funciona com ele; tela com cabo flexível fica para uma v2 |
| 5 | Energia integrada, no circuito das placas Feather: carregador de LiPo, divisão de carga (MOSFET P + Schottky), LDO de 3,3 V, chave no EN do regulador, divisor no ADC | circuito aberto e muito testado; a bateria carrega mesmo com o console desligado |
| 6 | Validação em duas camadas: a mesma topologia com **módulos** na perfurada; na v1 da PCB, **pontos de teste e resistores de 0 Ω** entre os blocos de energia | um erro na PCB custa um fio soldado, não um pedido novo. O professor diz se falta algo |
| 7 | Console **vertical** (~9 × 15 cm), tela em cima, D-pad à esquerda, A e B à direita | o módulo cabe de pé; a bateria fica atrás da tela |
| 8 | **Doom em retrato**, reduzido de 320×200 para **240×150** | joga-se na posição normal; muda só o backend do Doom |
| 9 | Botões **táteis de furo 12×12 mm** com capa; D-pad de 4 botões em cruz | firmes, baratos e testáveis na perfurada |
| 10 | **Som: espaço do MAX98357A na PCB, sem montar** | custa só área de placa; o som pode entrar depois sem placa nova |
| 11 | **Sem MCP23017**: botões direto nos GPIO do S3 | o S3 tem pinos de sobra; o MCP queimou num curto em 17/11 |
| 12 | **Case depois da PCB**, a partir do contorno exportado do KiCad: impressão 3D do departamento; sanduíche de acrílico/MDF como plano B | case feito para a perfurada seria jogado fora |
| 13 | Orçamento **abaixo de R$ 1.000** (mira em R$ 800); 5 PCBs, **2 montadas**; orçamento real no site antes do pedido | se a PCB passar de ~R$ 600, montar 1 só |
| 14 | **Soldar o S3 atual antes de comprar**; S3 de reserva só se a solda falhar | economiza R$ 70–100 |
| 15 | **Emulador depois do pedido da PCB**, durante o frete | é só software e roda na perfurada; o frete é tempo parado |

Fora desta versão: microSD (ROMs e WAD ficam na flash de 16 MB), tela com cabo flexível, PCB sem módulo.

**ROMs:** só *homebrew* de distribuição livre ou cópia de cartucho próprio. ROM comercial baixada da
internet não entra no repositório nem nas apresentações.

## Sequência

| Etapa | O quê | Pronto quando | Referência |
|---|---|---|---|
| 1 | **Soldar o S3** e testar a tela do módulo com VCC em 3,3 V (pode precisar fechar o jumper J1) | S3 mostra o menu na tela com 3,3 V | começo de janeiro |
| 2 | **Esquema no KiCad**, no repositório (`hardware/pcb/`): S3 pelo projeto de referência da Espressif (DevKitC-1), energia (decisão 5), conector da tela, 8 botões, BOOT e RESET, USB-C nativo, espaço do som | esquema completo, sem erros na verificação elétrica (ERC) do KiCad | ~2 semanas |
| 3 | **Conversa com o professor** mostrando o repositório; na mesma ida, perguntar da **impressora 3D** (fila, material, tamanho máximo) | revisão marcada ou feita; resposta sobre a impressora | assim que ele voltar |
| 4 | **Compras** da validação (lista abaixo), já com o que o professor sugerir | pedido feito | logo depois da etapa 3 |
| 5 | **Doom na placa**: `.bss` grande do Doom na PSRAM (faltavam 31.728 bytes de DRAM), WAD gravado, retrato 240×150, quadros/s medidos | E1M1 jogável pelos botões, na tela | enquanto as peças chegam |
| 6 | **Placa perfurada** com a topologia da energia em módulos; leitura da bateria no firmware | liga pela bateria; troca para o USB sem reiniciar; ADC confere com o multímetro | quando as peças chegarem |
| 7 | **Layout no KiCad**, com pontos de teste e 0 Ω; revisão do professor; orçamento real | verificação de regras (DRC) sem erro; professor de acordo | — |
| 8 | **Pedido da PCB** | pedido feito | — |
| 9 | **Emulador** (Peanut-GB) no simulador e na perfurada; projeto do **case** a partir do contorno da PCB | ROM homebrew jogável e volta ao menu; case desenhado | durante o frete (2 a 4 semanas) |
| 10 | **Montagem da PCB** (botões, conectores, bateria), testes, case impresso | console fechado, 1 h na bateria | quando a PCB chegar |

Marco intermediário: em **18/02** a meta é a perfurada funcionando com Doom e bateria, numa base de
MDF, sem case. A PCB sai em seguida.

## Mapa de GPIO proposto para a PCB

Proposta para o esquema; conferir com o datasheet do ESP32-S3-WROOM-1 antes de fechar. Evitados:
0, 3, 45, 46 (boot), 19 e 20 (USB nativo), 26–32 (flash), 33–37 (PSRAM octal), 43 e 44 (UART0, deixar
livres para depuração).

| Função | GPIO | Observação |
|---|---|---|
| Tela CS / MOSI / SCK / DC / RESET | 10 / 11 / 12 / 9 / 14 | os mesmos de hoje no S3 |
| Tela backlight (LED) | 21 | permite apagar ou dimerizar (PWM) |
| CIMA / BAIXO / ESQUERDA / DIREITA | 4 / 5 / 6 / 7 | botão ao GND, pull-up interno |
| A / B / START / SELECT | 15 / 17 / 18 / 8 | idem |
| I²S BCLK / LRCLK / DIN (som, sem montar) | 38 / 39 / 40 | — |
| Tensão da bateria (divisor 100k/100k) | 1 | precisa ser ADC1 (GPIO 1–10) |
| Carregando (saída de status do carregador) | 2 | opcional; o launcher mostra um raio |

Os padrões do `input_gpio` no firmware mudam para este mapa quando o esquema for aprovado
(hoje são 4, 1, 2, 42, 41, 40, 39 e 5).

## Compras

### Validação na placa perfurada (etapa 4)

| Peça | Qtd | Observação |
|---|---|---|
| Bateria LiPo 1S 3,7 V, 1500–2500 mAh, **com proteção** e conector JST-PH 2.0 | 1 | formato chato (ex.: 103450); comprar no Brasil |
| Módulo carregador TP4056 **com proteção** (USB-C) | 2 | mesma função do carregador da PCB |
| Plaquinha de regulador 3,3 V LDO (AP2112 ou equivalente) | 1 | mesma função do LDO da PCB |
| MOSFET P de furo (ex.: AO3401 em adaptador, ou IRF9540 de furo) e diodo Schottky (ex.: 1N5819) | 2 de cada | divisão de carga |
| Chave deslizante (ex.: SS12D00) | 2 | — |
| Resistores 100 kΩ e capacitores 100 nF | alguns | divisor do ADC |
| Placa perfurada ilhada, 9×15 cm | 2 | uma de reserva |
| Barra de pinos fêmea 2,54 mm | 4 | S3 e tela encaixados |
| Botões táteis 12×12 mm com capa | 10 | 8 + reserva |
| Fio fino (AWG 26–30), solda, fluxo | — | — |
| *Só se a solda do S3 falhar:* ESP32-S3 N16R8 DevKitC com pinos soldados | 1 | — |

### PCB (etapa 8)

5 placas, 2 montadas pela fábrica. Antes do pedido, fazer o orçamento real no site com os arquivos
finais e o frete. Peças do catálogo **básico** sempre que possível (sem taxa por tipo de peça); o
módulo S3 é inevitavelmente "estendido". O MAX98357A **não** é montado. Placas acima de 10 × 10 cm
saem da faixa promocional: o custo sobe algumas dezenas de dólares. Conferir as regras de importação
antes de pagar.

| Item | Estimativa |
|---|---|
| Validação na perfurada | R$ 150 a 220 |
| PCB (5 placas, 2 montadas, frete econômico) | R$ 350 a 500 |
| Impostos de importação | R$ 100 a 250 |
| Case (filamento ou acrílico) | R$ 0 a 100 |
| **Total** | **R$ 600 a 1.070** |

## Riscos

| Risco | O que fazer |
|---|---|
| Professor indisponível nas férias | mandar um e-mail curto no começo de janeiro para saber quando ele volta; se demorar, revisão em fórum (r/PrintedCircuitBoard, fórum da Espressif) e projeto de referência seguido à risca |
| Solda do S3 falha | comprar o S3 de reserva; o ESP32-32U segue para os testes sem Doom |
| Tela não funciona com 3,3 V | fechar o jumper J1 do módulo; se não houver, a PCB precisa de um ponto de 5 V para a tela |
| PCB chega com erro | pontos de teste e 0 Ω permitem contornar com fio; sobram 3 placas nuas |
| Orçamento estoura | montar 1 placa só; acrílico em vez de serviço pago |
| Doom lento no SPI a 20 MHz | depois de soldado, testar 40 MHz; a imagem de 240×150 já envia 25% menos dados |
| Emulador lento | pular quadros; Peanut-GB é leve |
