# Терминал проекта: PowerShell с подключённым MSYS2 (g++, CMake, Ninja, VTK)
# и кодировкой UTF-8 для вывода русского текста. Запускается из terminal.cmd.
# Файл сохранён в UTF-8 с BOM, чтобы Windows PowerShell 5.1 корректно читал кириллицу.

$msys = "C:\msys64\mingw64\bin"
$root = Split-Path -Parent $PSScriptRoot

$env:PATH = "$msys;$env:PATH"

$utf8 = New-Object System.Text.UTF8Encoding $false
[Console]::OutputEncoding = $utf8
$OutputEncoding = $utf8

# Показывать русские имена файлов в git буквами, а не кодами.
$env:GIT_CONFIG_COUNT = "1"
$env:GIT_CONFIG_KEY_0 = "core.quotepath"
$env:GIT_CONFIG_VALUE_0 = "false"

Set-Location $root
function global:prompt { "(mv-3d) PS $($executionContext.SessionState.Path.CurrentLocation)> " }

Write-Host "Терминал проекта: $root"
if (-not (Test-Path (Join-Path $msys "cmake.exe"))) {
    Write-Host "Не найден CMake в $msys — проверьте установку MSYS2 и пакетов (см. README.md)." -ForegroundColor Yellow
}
