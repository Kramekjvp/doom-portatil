# Backend de entrada com os 8 botoes num expansor MCP23017 (I2C), ADR-0012.
# Mesma interface do input_gpio (mascara de botoes); escolha no menuconfig.
idf_component_register(SRCS "input_mcp23017.c"
                       INCLUDE_DIRS "include"
                       REQUIRES game_api
                       PRIV_REQUIRES esp_driver_i2c esp_driver_gpio esp_timer)
