# Testes no PC (sem hardware). Requer gcc (Linux, WSL ou MSYS2/MinGW no Windows).
#   make            -> compila e roda tudo
#   make SAN=-fsanitize=address,undefined   (Linux/WSL: acha estouro de indice e UB)
# As capturas de tela do Tetris saem na pasta shots/ (arquivos .ppm)
CC     ?= gcc
SAN    ?=
CFLAGS  = -std=c11 -Wall -Wextra -g $(SAN)
COMP    = ../components
INC     = -I$(COMP)/game_api/include -I$(COMP)/tetris_core/include -I$(COMP)/tetris_game/include -I$(COMP)/launcher/include

.PHONY: all clean test_input test_core test_game test_launcher test_lcd_spi test_mcp test_pinos
all: test_input test_core test_game test_launcher test_lcd_spi test_mcp test_pinos

# Tela SPI: o lcd_spi.c real contra o ESP-IDF falso (fake_idf/) e o modelo do ILI9341.
#   make test_lcd_spi SDKCONFIG_DIR=../build/config   -> testa o sdkconfig.h do build gravado
#   make test_pinos SDKCONFIG=../sdkconfig            -> confere pinos do sdkconfig gravado
SDKCONFIG_DIR ?= fake_idf/sdkconfig_padrao
SDKCONFIG     ?=

test_input: test_input.c $(COMP)/game_api/input.c
	$(CC) $(CFLAGS) $(INC) $^ -o $@ && ./$@

test_core: test_tetris_core.c $(COMP)/tetris_core/tetris.c
	$(CC) $(CFLAGS) $(INC) $^ -o $@ && ./$@

test_game: test_tetris_game.c fake_gfx.c $(COMP)/game_api/input.c $(COMP)/game_api/gfx_util.c $(COMP)/tetris_core/tetris.c
	$(CC) $(CFLAGS) $(INC) $^ -o $@ && ./$@

test_launcher: test_launcher.c fake_gfx.c $(COMP)/game_api/input.c $(COMP)/game_api/gfx_util.c
	$(CC) $(CFLAGS) $(INC) $^ -o $@ && ./$@

test_lcd_spi: test_lcd_spi.c fake_ili9341.c fake_idf/fake_idf.c ../components/lcd_spi/lcd_spi.c
	$(CC) -std=gnu11 -Wall -Wextra -g $(SAN) -Ifake_idf -I$(SDKCONFIG_DIR) -I$(COMP)/game_api/include -I$(COMP)/lcd_spi/include test_lcd_spi.c fake_ili9341.c fake_idf/fake_idf.c -o $@ && ./$@

test_mcp: test_input_mcp23017.c fake_mcp23017.c fake_ili9341.c fake_idf/fake_idf.c ../components/input_mcp23017/input_mcp23017.c
	$(CC) -std=gnu11 -Wall -Wextra -g $(SAN) -Ifake_idf -I$(SDKCONFIG_DIR) -I$(COMP)/game_api/include -I$(COMP)/input_mcp23017/include test_input_mcp23017.c fake_mcp23017.c fake_ili9341.c fake_idf/fake_idf.c $(COMP)/game_api/input.c -o $@ && ./$@

test_pinos: test_pinos.c
	$(CC) $(CFLAGS) $< -o $@ && ./$@ $(SDKCONFIG)

clean:
	rm -rf test_input test_core test_game test_launcher test_lcd_spi test_mcp test_pinos shots