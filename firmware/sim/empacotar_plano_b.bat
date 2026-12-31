@echo off
rem Monta uma pasta solta com o simulador para levar no pendrive (plano B da apresentacao).
rem
rem   empacotar_plano_b.bat                 cria firmware\sim\plano_b\
rem   empacotar_plano_b.bat E:\DoomPortatil cria a pasta no destino dado (ex.: o pendrive)
rem
rem Copia: portatil_sim.exe, SDL2.dll, doom1.wad e rodar_simulador.bat. A pasta roda em
rem qualquer Windows 10/11 de 64 bits, sem MSYS2 e sem internet.
rem A pasta plano_b\ NAO vai para o git (tem o WAD).

setlocal
set "AQUI=%~dp0"
set "DEST=%~1"
if "%DEST%"=="" set "DEST=%AQUI%plano_b"

if not exist "%AQUI%build\portatil_sim.exe" (
    echo Compile antes no terminal MSYS2 UCRT64:  cd firmware/sim  e  make
    pause
    exit /b 1
)
if not exist "%DEST%" mkdir "%DEST%"

copy /y "%AQUI%build\portatil_sim.exe" "%DEST%\" >nul || goto erro
copy /y "%AQUI%rodar_simulador.bat" "%DEST%\" >nul || goto erro
if exist "%AQUI%build\SDL2.dll" (
    copy /y "%AQUI%build\SDL2.dll" "%DEST%\" >nul || goto erro
) else (
    copy /y "C:\msys64\ucrt64\bin\SDL2.dll" "%DEST%\" >nul || goto erro
)
if exist "%AQUI%..\..\wad\doom1.wad" (
    copy /y "%AQUI%..\..\wad\doom1.wad" "%DEST%\" >nul || goto erro
) else (
    echo Aviso: wad\doom1.wad nao existe; a pasta so tera o Tetris.
)

echo Pronto: %DEST%
dir /b "%DEST%"
echo Para testar: abra %DEST%\rodar_simulador.bat
endlocal
exit /b 0

:erro
echo Falhou ao copiar para %DEST%
pause
exit /b 1
