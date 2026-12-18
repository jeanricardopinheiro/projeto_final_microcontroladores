$ErrorActionPreference = "Stop"

Set-Location -LiteralPath $PSScriptRoot

Write-Host "========================================" -ForegroundColor Cyan
Write-Host " Upload - Arduino Uno" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan

if (-not (Test-Path "temp_control.hex")) {
    Write-Host "ERRO: temp_control.hex nao encontrado!" -ForegroundColor Red
    Read-Host "Pressione ENTER para sair"
    exit 1
}

Write-Host ""
Write-Host "Enviando firmware para Arduino Uno..."

& arduino-cli upload -p COM5 -b arduino:avr:uno --input-file "temp_control.hex"

if ($LASTEXITCODE -ne 0) {
    Write-Host "ERRO: falha no upload!" -ForegroundColor Red
    Read-Host "Pressione ENTER para sair"
    exit 1
}

Write-Host ""
Write-Host "UPLOAD CONCLUIDO!" -ForegroundColor Green
Read-Host "Pressione ENTER para sair"
