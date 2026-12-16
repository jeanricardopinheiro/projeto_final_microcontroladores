$ErrorActionPreference = "Stop"

Write-Host "========================================" -ForegroundColor Cyan
Write-Host " Compilacao AVR - ATmega328P" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan
Write-Host ""

Set-Location -LiteralPath $PSScriptRoot

# Primeiro tenta encontrar as ferramentas no PATH.
$gccCommand = Get-Command "avr-gcc.exe" -ErrorAction SilentlyContinue
$objcopyCommand = Get-Command "avr-objcopy.exe" -ErrorAction SilentlyContinue

# Se nao estiverem no PATH, procura na instalacao do Arduino CLI.
if (-not $gccCommand -or -not $objcopyCommand) {
    $raizes = @(
        (Join-Path $env:LOCALAPPDATA "Arduino15\packages\arduino\tools\avr-gcc"),
        (Join-Path $env:APPDATA "Arduino15\packages\arduino\tools\avr-gcc")
    )

    # Tambem consulta o diretorio de dados configurado no Arduino CLI.
    $cli = Get-Command "arduino-cli.exe" -ErrorAction SilentlyContinue
    if ($cli) {
        $config = & arduino-cli config dump 2>$null
        if ($LASTEXITCODE -eq 0) {
            $dataLine = $config | Select-String '^\s*data:\s*(.+)$' | Select-Object -First 1
            if ($dataLine) {
                $dataPath = $dataLine.Matches[0].Groups[1].Value.Trim().Trim('"', "'")
                if ($dataPath) {
                    $raizes += Join-Path $dataPath "packages\arduino\tools\avr-gcc"
                }
            }
        }
    }

    $gccPath = $null
    foreach ($raiz in ($raizes | Select-Object -Unique)) {
        if (Test-Path -LiteralPath $raiz) {
            $gccEncontrado = Get-ChildItem -LiteralPath $raiz -Filter "avr-gcc.exe" -File -Recurse -ErrorAction SilentlyContinue |
                             Select-Object -First 1
            if ($gccEncontrado) {
                $gccPath = $gccEncontrado.FullName
                break
            }
        }
    }

    if ($gccPath) {
        $binPath = Split-Path -Parent $gccPath
        $objcopyPath = Join-Path $binPath "avr-objcopy.exe"

        if (Test-Path -LiteralPath $objcopyPath) {
            $gccCommand = Get-Item -LiteralPath $gccPath
            $objcopyCommand = Get-Item -LiteralPath $objcopyPath
            Write-Host "AVR-GCC encontrado na instalacao do Arduino CLI:" -ForegroundColor Green
            Write-Host "  $binPath"
        }
    }
}

if (-not $gccCommand -or -not $objcopyCommand) {
    Write-Host "ERRO: nao foi possivel localizar avr-gcc e avr-objcopy." -ForegroundColor Red
    Write-Host "Verifique se o core AVR esta instalado com:"
    Write-Host "  arduino-cli core list"
    Write-Host "Se necessario, instale com:"
    Write-Host "  arduino-cli core install arduino:avr"
    Read-Host "Pressione ENTER para sair"
    exit 1
}

$gccExe = $gccCommand.Source
if (-not $gccExe) { $gccExe = $gccCommand.FullName }
$objcopyExe = $objcopyCommand.Source
if (-not $objcopyExe) { $objcopyExe = $objcopyCommand.FullName }

$arquivosC = @(Get-ChildItem -LiteralPath $PSScriptRoot -Filter "*.c" -File |
               ForEach-Object { $_.FullName })

if ($arquivosC.Count -eq 0) {
    Write-Host "ERRO: nenhum arquivo .c encontrado nesta pasta." -ForegroundColor Red
    Read-Host "Pressione ENTER para sair"
    exit 1
}

Write-Host ""
Write-Host "Arquivos C encontrados:"
$arquivosC | ForEach-Object { Write-Host "  - $([IO.Path]::GetFileName($_))" }
Write-Host ""

$argumentosGcc = @(
    "-mmcu=atmega328p",
    "-DF_CPU=16000000UL",
    "-Os",
    "-Wall"
) + $arquivosC + @(
    "-o", "temp_control.elf",
    "-lm"
)

Write-Host "Compilando com:"
Write-Host "  $gccExe"
& $gccExe @argumentosGcc

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "ERRO: a compilacao falhou. O arquivo HEX nao foi gerado." -ForegroundColor Red
    Read-Host "Pressione ENTER para sair"
    exit 1
}

Write-Host ""
Write-Host "Gerando arquivo Intel HEX..."
& $objcopyExe -O ihex -R .eeprom "temp_control.elf" "temp_control.hex"

if ($LASTEXITCODE -ne 0) {
    Write-Host ""
    Write-Host "ERRO: falha ao gerar o arquivo HEX." -ForegroundColor Red
    Read-Host "Pressione ENTER para sair"
    exit 1
}

Write-Host ""
Write-Host "SUCESSO!" -ForegroundColor Green
Write-Host "Arquivos gerados:"
Write-Host "  temp_control.elf"
Write-Host "  temp_control.hex"
Write-Host ""
Read-Host "Pressione ENTER para sair"
exit 0
