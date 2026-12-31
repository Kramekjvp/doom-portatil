# ADR-0014: PCB integrada com energia por bateria

## Status
Proposta — 2026-12-31. Falta a revisão do esquema pelo professor e a validação na placa perfurada.
Decide RF04 e RF05 (`docs/requirements.md`). Plano e cronograma: `docs/plano-prototipo.md`.

## Contexto
O console rodou na placa em 17/11/2026 sobre protoboard, alimentado pelo USB. A protoboard foi a
causa dos problemas da apresentação (pinos do S3 sem solda, mau contato, um curto que queimou o
MCP23017). Para um protótipo que se segura na mão faltam três coisas: uma placa definitiva, bateria
e desligamento. O orçamento é de até R$ 1.000 e o Kramek não tem experiência com solda SMD fina.

## Decisão
- Uma **PCB própria, integrada**: o módulo **ESP32-S3-WROOM-1 N16R8** vai soldado na placa, com
  **montagem pela fábrica** (JLCPCB ou PCBWay). O esquema parte do projeto de referência da
  Espressif (DevKitC-1) e é revisado por um professor antes do pedido.
- **Energia na própria PCB**, no circuito das placas Feather: carregador de LiPo pelo USB-C,
  divisão de carga com MOSFET P e diodo Schottky (com USB o console puxa do USB), LDO de 3,3 V com
  a chave liga/desliga no EN, e divisor resistivo num pino de ADC1 para ler a bateria.
- **Tela:** o módulo ILI9341 SPI de 2,8" (ADR-0013), encaixado em barra de pinos fêmea, em 3,3 V.
- **Botões direto nos GPIO** do S3 (12×12 mm de furo): o MCP23017 sai do projeto.
- **Som:** espaço do MAX98357A (I²S) na placa, sem montar na v1.
- Formato **vertical**, cerca de 9 × 15 cm.

## Consequências
- O circuito de energia é novo: precisa ser validado antes do pedido, com a mesma topologia montada
  em módulos numa placa perfurada, e a v1 leva pontos de teste e resistores de 0 Ω entre os blocos.
- O `input_mcp23017` fica no repositório, mas deixa de ser o padrão; os padrões do `input_gpio`
  mudam para o mapa de GPIO da PCB.
- O case passa a ser desenhado a partir do contorno da PCB.
- Fabricação, frete e alfândega levam de 3 a 5 semanas: o emulador de Game Boy é feito durante essa
  espera.

## Alternativas consideradas
- **Placa-base para módulos** (DevKit, tela e carregador encaixados numa PCB simples): mais fácil
  de acertar, mas o console fica grosso e não tem cara de produto. Ainda serve de plano B se a
  revisão apontar risco demais.
- **Módulo pronto de carga e elevador para 5 V** (MH-CD42, IP5306): sem circuito novo, mas
  desperdiça bateria (sobe para 5 V e desce para 3,3 V), alguns desligam sozinhos com consumo baixo
  e não dão leitura limpa da carga.
- **Placa nua com solda feita em casa**: bem mais barata, mas traz de volta o risco da solda SMD.
- **Continuar na placa perfurada**: serve para validar, mas não como produto final.

## Pendências de validação
- Revisão do esquema e do layout pelo professor.
- Na perfurada: o console liga pela bateria, troca para o USB sem reiniciar e o ADC confere com o
  multímetro.
- A tela funciona com VCC em 3,3 V (jumper J1 do módulo).
