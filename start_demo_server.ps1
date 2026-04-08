param(
    [int]$Port = 8000
)

$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot

Push-Location $projectRoot
Write-Host "Serving demo at http://localhost:$Port/frontend/"
python -m http.server $Port
Pop-Location
