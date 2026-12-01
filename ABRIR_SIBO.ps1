$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
cmake -S . -B build-sibo -G "MinGW Makefiles"
if ($LASTEXITCODE -ne 0) { throw 'Falha na configuracao do CMake.' }
cmake --build build-sibo
if ($LASTEXITCODE -ne 0) { throw 'Falha na compilacao.' }
& "$PSScriptRoot\build-sibo\SIBO.exe"
