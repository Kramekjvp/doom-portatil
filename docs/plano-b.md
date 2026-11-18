# Plano B da apresentação (18/11/2026)

O que fazer se algo der errado na hora, e o que deixar pronto antes para que não dê.
A regra de ouro: **no máximo 2 minutos tentando consertar a placa na frente da professora.**
Passou disso, vá para o simulador sem hesitar e siga o roteiro. O simulador compila os
**mesmos fontes** da placa (`game_api`, `game_registry`, Tetris, Doom); só a tela e os botões são do PC.

Divisão na hora: quem está falando **continua falando**; o outro mexe no hardware ou abre o simulador.
A apresentação não para por causa de fio solto.

## 1. Véspera (hoje à noite)

### Notebook
- [ ] Bateria em 100% e **carregador na mochila**.
- [ ] Pausar o Windows Update por 1 semana (Configurações → Windows Update → Pausar atualizações).
  Atualização que reinicia sozinha é o pior cenário.
- [ ] Energia: na tomada, "desligar a tela" e "suspender" em **Nunca**; ao fechar a tampa, **Não fazer nada**.
- [ ] Ativar o **Não Perturbe** (Central de notificações) para não aparecer WhatsApp/Discord no projetor.
- [ ] Fechar ou sair do OneDrive, Steam, Discord e afins. Nada pode depender de internet.
- [ ] Deixar abertos, em abas ou janelas já posicionadas:
  - o editor nos trechos de código do roteiro (`main.c`, `lcd_spi.c`, `input_mcp23017.c`);
  - o esquema de ligação (`hardware/pinos.md`) e uma foto da montagem;
  - o roteiro da apresentação.

### Simulador (o plano B propriamente dito)
- [ ] Testar o atalho: dois cliques em `firmware/sim/rodar_simulador.bat` (abre o menu da placa).
  Também aceita `rodar_simulador.bat doom` e `rodar_simulador.bat tetris`; o 2º argumento é a escala
  da janela (padrão 3; use 4 se o projetor for grande).
- [ ] Gerar a pasta do pendrive: `firmware\sim\empacotar_plano_b.bat E:\DoomPortatil` (troque `E:` pela
  letra do pendrive). Ela leva `portatil_sim.exe`, `SDL2.dll`, `doom1.wad` e o atalho, e roda em
  qualquer Windows 64 bits **sem MSYS2 e sem internet**. Abrir uma vez **a partir do pendrive** para testar.
- [ ] Treinar as teclas: setas, **Z** = A (atirar/escolher), **X** = B (usar), **Enter** = START,
  **Backspace** = SELECT, **Esc** = fechar. No Doom, START+SELECT por 1 s volta ao menu (como na placa).
  No menu do Doom, aperte A cinco vezes para cair direto na partida.
- [ ] Se o simulador precisar ser recompilado (mudou algum fonte): terminal **MSYS2 UCRT64** →
  `cd firmware/sim && make`. Conferir com `make test-headless WAD=../../wad/doom1.wad` (sai com 0 se passou).

### Placa
- [ ] Gravar o firmware **final** e confirmar no monitor serial (115200): `ILI9341 SPI pronto` e
  `MCP23017 pronto em 0x20`. **Depois disso não grave mais nada** até a apresentação.
- [ ] Com tudo funcionando, **gravar um vídeo de 30–60 s pelo celular**: placa ligando, barras de cor,
  menu, Tetris com os botões. É o plano C se nem placa nem notebook colaborarem.
- [ ] Prender os jumpers: fita (durex ou isolante) sobre as fileiras da protoboard e nos conectores da
  tela e do MCP23017. Transportar a protoboard deitada, numa caixa, sem nada por cima.
  **Nunca** pegar a montagem pelos fios.
- [ ] Anotar num papel (ou foto no celular) a tabela de fios da tela e do MCP23017, para reencaixar sem
  pensar: tela CS 10, MOSI 11, SCK 12, DC 9, RESET 14, VCC 5V, GND; MCP SDA 6, SCL 7, RESET no 3V3,
  A0–A2 no GND.

### Kit na mochila
- [ ] Notebook + carregador
- [ ] **Dois** cabos USB que passam dados (testados; cabo só de carga não mostra a porta COM)
- [ ] Jumpers sobressalentes (macho-macho e macho-fêmea)
- [ ] Pendrive com a pasta do plano B
- [ ] Adaptador HDMI do notebook, se a porta não for HDMI padrão
- [ ] Celular carregado, com o vídeo da placa

## 2. Na sala, 15 minutos antes

1. Ligar o notebook na tomada e no projetor; conferir que a tela aparece (Win+P → Duplicar).
2. Abrir o simulador uma vez e fechar (garante que nada pede permissão na hora).
3. Ligar a placa no USB e olhar a tela: barras vermelha/verde/azul e depois o menu.
   Se ficar branca, aplicar o item "Tela branca" abaixo **agora**, com calma.
4. Apertar cada botão uma vez no menu.
5. Deixar o monitor serial aberto numa janela (mostra que a placa está viva, e ajuda a responder perguntas).

## 3. Na hora: o que fazer em cada falha

| Sintoma | Causa provável | O que fazer (máx. 2 min) | Se não resolver |
|---|---|---|---|
| **Tela branca** | jumper solto (aconteceu 2 vezes) ou a tela ganhou contato depois do boot | Reencaixar CS 10, MOSI 11, SCK 12, DC 9, RESET 14, VCC, GND; apertar **RST/EN** (a tela só é configurada no boot) | Simulador; mostrar o log `ILI9341 SPI pronto` como prova de que o firmware roda |
| **Tela ok, botões mortos** | MCP23017 sem contato, RESET do chip solto | Olhar o log: `botoes nao iniciaram` ou `MCP23017 nao respondeu`. Reencaixar SDA 6, SCL 7, VCC, GND e o **RESET no 3V3**; RST/EN | Mostrar a tela da placa e jogar no simulador; o firmware segue sem botões de propósito |
| **Um botão só não responde** | fio do botão ou do GND do botão | Reencaixar aquele fio | Seguir: dá para demonstrar com os outros |
| **Botão "apertado sozinho"** | pino em curto com o GND | Log mostra aviso do GPIOA ao ligar; procurar fio encostado | Simulador |
| **Placa reinicia em loop** | alimentação fraca pelo USB ou curto | Outra porta USB (de preferência direto no notebook, sem hub); desconectar a tela para ver se para | Simulador + vídeo |
| **Notebook não vê a porta COM** | cabo só de carga | Trocar pelo segundo cabo | Ligar a placa num carregador de celular só para mostrar a tela (não precisa do PC para rodar) |
| **Notebook travou ou o projetor não pega** | — | Pendrive no PC da sala → `rodar_simulador.bat` | Vídeo no celular |
| **Pedem o Doom na placa** | não cabe na DRAM ainda (faltam 31.728 bytes) | Não é falha: dizer que o Doom roda no simulador com os mesmos fontes e que mover o `.bss` para a PSRAM é a próxima melhoria | — |

O que **não** fazer na frente da banca: regravar firmware, rodar `menuconfig`, mexer em código.
Uma gravação leva minutos e pode piorar. Se for inevitável, só o `idf.py flash` do build já pronto.

## 4. Frase pronta se a placa falhar

> "A montagem em protoboard tem esse risco de mau contato, e foi exatamente por isso que construímos
> o simulador desde o começo: ele compila os mesmos arquivos de jogo e de interface que vão para o
> ESP32, só troca a tela e os botões. Então vou mostrar o funcionamento por aqui e depois explico o
> que acontece no hardware."

Isso transforma a falha em parte do tópico "dificuldades e limitações" do roteiro, em vez de um buraco
na apresentação. Os testes no PC (`host_test`) também servem de prova: a tela SPI e o MCP23017 têm
modelos que mostram o protocolo funcionando sem a placa.
