# Compila (e opcionalmente grava) o firmware para o ESP32 classico (WROOM-32U), sem o Doom.
# Usa build_esp32\ e sdkconfig.esp32: o build do S3 (build\ e sdkconfig) fica intacto.
#
#   .\compilar_esp32.ps1                 so compila
#   .\compilar_esp32.ps1 -Porta COM6     compila, grava e abre o monitor serial (Ctrl+] sai)

param([string]$Porta = "")

$ErrorActionPreference = "Stop"
. "C:\Espressif\tools\Microsoft.v6.0.3.PowerShell_profile.ps1"
Set-Location $PSScriptRoot

$env:PORTATIL_SEM_DOOM = "1"
$args_idf = @("-B", "build_esp32", "-D", "SDKCONFIG=sdkconfig.esp32", "-D", "IDF_TARGET=esp32")
if ($Porta -eq "") {
    idf.py @args_idf build
} else {
    idf.py @args_idf -p $Porta flash monitor
}
