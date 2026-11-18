@echo off
rem Plano B da apresentacao: abre o simulador do console com dois cliques.
rem
rem   rodar_simulador.bat                  menu da placa (Tetris e Doom)
rem   rodar_simulador.bat doom             so o Doom
rem   rodar_simulador.bat tetris           so o Tetris
rem   rodar_simulador.bat launcher 4       segundo argumento = escala da janela (padrao 3)
rem
rem Funciona em dois lugares:
rem   - no repositorio (firmware\sim): usa build\portatil_sim.exe e ..\..\wad\doom1.wad
rem   - numa pasta solta (pendrive, gerada por empacotar_plano_b.bat): tudo na mesma pasta
rem Nao precisa do terminal do MSYS2: so do portatil_sim.exe com o SDL2.dll ao lado.
rem Teclado: setas, Z = A, X = B, Enter = START, Backspace = SELECT, Esc = sair.

setlocal
set "AQUI=%~dp0"
set "JOGO=%~1"
if "%JOGO%"=="" set "JOGO=launcher"
set "ESCALA=%~2"
if "%ESCALA%"=="" set "ESCALA=3"

set "EXE=%AQUI%portatil_sim.exe"
if not exist "%EXE%" set "EXE=%AQUI%build\portatil_sim.exe"
if not exist "%EXE%" (
    echo [plano B] portatil_sim.exe nao encontrado.
    echo Compile no terminal MSYS2 UCRT64:  cd firmware/sim  e  make
    pause
    exit /b 1
)

rem o SDL2.dll precisa estar ao lado do .exe (sem ele o Windows nem abre o programa)
for %%F in ("%EXE%") do set "PASTA_EXE=%%~dpF"
if not exist "%PASTA_EXE%SDL2.dll" (
    if exist "C:\msys64\ucrt64\bin\SDL2.dll" (
        copy /y "C:\msys64\ucrt64\bin\SDL2.dll" "%PASTA_EXE%" >nul
        echo [plano B] SDL2.dll copiado do MSYS2 para junto do simulador.
    ) else (
        echo [plano B] falta o SDL2.dll ao lado de %EXE%
        pause
        exit /b 1
    )
)

set "WAD=%AQUI%doom1.wad"
if not exist "%WAD%" set "WAD=%AQUI%..\..\wad\doom1.wad"
if exist "%WAD%" (
    set "ARG_WAD=--wad "%WAD%""
) else (
    echo [plano B] doom1.wad nao encontrado: so o Tetris vai funcionar.
    set "ARG_WAD="
    if /i "%JOGO%"=="doom" set "JOGO=tetris"
)

rem roda a partir da pasta do .exe: o Doom grava config e saves na pasta atual
pushd "%PASTA_EXE%"
start "Doom Portatil - simulador" "%EXE%" --game %JOGO% --scale %ESCALA% %ARG_WAD%
popd
endlocal
