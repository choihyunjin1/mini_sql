$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot

Push-Location $projectRoot
& .\engine\tests\run_minimal_checks.ps1
& .\frontend\tests\run_frontend_checks.ps1
Pop-Location
