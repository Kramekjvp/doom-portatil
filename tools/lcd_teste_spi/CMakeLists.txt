# Teste do modulo ILI9341 SPI por GPIO simples (sem periferico SPI, sem esp_lcd). Projeto separado.
#   idf.py set-target esp32s3
#   idf.py build flash monitor
cmake_minimum_required(VERSION 3.16)
include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(lcd_teste_spi)
