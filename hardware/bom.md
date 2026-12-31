# Lista de componentes (BOM)

Atualizada em 2026-12-31 (ADR-0014: PCB integrada com bateria). A lista de compras detalhada, com
quantidades e a ordem das compras, está em `docs/plano-prototipo.md`; aqui fica o resumo do que o
console usa. Os preços são estimativas: confira os valores reais pagos.

## Em mãos

| Item | Situação |
| :--- | :--- |
| ESP32-S3 N16R8 DevKitC | pinos **sem solda** (causa das falhas de 17/11); soldar antes das compras |
| Módulo TFT 2,8" ILI9341 SPI (ADR-0013) | funcionou na placa em 17/11 |
| ESP32-WROOM-32U em placa de expansão | reserva: launcher e Tetris, sem Doom |
| Shield TFT 2,4" paralelo (ADR-0008) | fora do projeto: o painel não respondeu |
| MCP23017 | queimado num curto em 17/11; fora do projeto |

## Protótipo com PCB (ADR-0014)

| Item | Preço estimado | Observação |
| :--- | :--- | :--- |
| Validação na placa perfurada (LiPo com proteção, TP4056, LDO 3,3 V, MOSFET P, Schottky, chave, botões 12×12, perfurada, barras de pinos) | R$ 150–220 | lista em `docs/plano-prototipo.md` |
| PCB: 5 placas, 2 montadas pela fábrica (ESP32-S3-WROOM-1 N16R8, carregador, LDO, divisão de carga), frete econômico | R$ 350–500 | orçamento real no site antes do pedido |
| Impostos de importação | R$ 100–250 | conferir as regras vigentes |
| Case (filamento da impressora do departamento, ou acrílico/MDF cortado) | R$ 0–100 | depois da PCB |
| **Total** | **R$ 600–1.070** | teto: R$ 1.000 |

## Depois (espaço já previsto na PCB, ou fora desta versão)

| Item | Preço estimado | Observação |
| :--- | :--- | :--- |
| Amplificador MAX98357A (I²S) + alto-falante 8 Ω 0,5–1 W | R$ 20–40 | espaço na PCB, sem montar na v1 |
| Leitor e cartão microSD | R$ 35–60 | fora desta versão |
