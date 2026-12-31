#!/bin/sh
# Plano B no Linux (Arch, Ubuntu...): compila o simulador se precisar e abre a janela.
#
#   sh rodar_simulador.sh                 menu da placa (Tetris e Doom)
#   sh rodar_simulador.sh doom            so o Doom
#   sh rodar_simulador.sh tetris          so o Tetris
#   sh rodar_simulador.sh launcher 4      segundo argumento = escala da janela (padrao 3)
#
# Uma vez so, com internet (Arch):  sudo pacman -S --needed base-devel sdl2-compat
#   (em Arch antigo o pacote se chama sdl2; no Ubuntu: build-essential libsdl2-dev)
# WAD: procura ../../wad/doom1.wad, depois doom1.wad nesta pasta, ou a variavel WAD=caminho.
# Teclado: setas, Z = A, X = B, Enter = START, Backspace = SELECT, Esc = sair.

set -e
AQUI=$(cd "$(dirname "$0")" && pwd)
JOGO=${1:-launcher}
ESCALA=${2:-3}
EXE="$AQUI/build/portatil_sim"

if [ ! -x "$EXE" ]; then
    echo "[plano B] compilando o simulador (uma vez, ~1 min)..."
    if ! command -v make >/dev/null 2>&1 || ! command -v gcc >/dev/null 2>&1; then
        echo "[plano B] falta gcc/make:  sudo pacman -S --needed base-devel sdl2-compat"
        exit 1
    fi
    if ! command -v sdl2-config >/dev/null 2>&1 && ! pkg-config --exists sdl2 2>/dev/null; then
        echo "[plano B] falta o SDL2:  sudo pacman -S --needed sdl2-compat"
        exit 1
    fi
    if [ ! -f "$AQUI/../../third_party/doomgeneric/doomgeneric/doomgeneric.c" ]; then
        echo "[plano B] falta third_party/doomgeneric (git submodule update --init --recursive)"
        exit 1
    fi
    make -C "$AQUI" -j"$(nproc 2>/dev/null || echo 2)"
fi

if [ -z "$WAD" ]; then
    for w in "$AQUI/../../wad/doom1.wad" "$AQUI/doom1.wad"; do
        [ -f "$w" ] && WAD="$w" && break
    done
fi

cd "$AQUI"     # o Doom grava config e saves na pasta atual
if [ -n "$WAD" ] && [ -f "$WAD" ]; then
    exec "$EXE" --game "$JOGO" --scale "$ESCALA" --wad "$WAD"
else
    echo "[plano B] doom1.wad nao encontrado: so o Tetris vai funcionar."
    [ "$JOGO" = "doom" ] && JOGO=tetris
    exec "$EXE" --game "$JOGO" --scale "$ESCALA"
fi
