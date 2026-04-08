$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent

Push-Location $projectRoot

Set-Content -Path '.\db\users.csv' -Value 'id,name,age'

& .\build.ps1

.\sql_processor.exe .\sql\insert_user.sql > .\tests\insert_output.txt 2>&1
if ($LASTEXITCODE -ne 0) {
    Pop-Location
    throw 'INSERT command returned a non-zero exit code.'
}
$insertOutput = Get-Content .\tests\insert_output.txt -Raw
if ($insertOutput -notmatch '1 row inserted into users') {
    Pop-Location
    throw 'INSERT check failed.'
}

.\sql_processor.exe .\sql\select_all.sql > .\tests\select_all_output.txt 2>&1
if ($LASTEXITCODE -ne 0) {
    Pop-Location
    throw 'SELECT * command returned a non-zero exit code.'
}
$selectAllOutput = Get-Content .\tests\select_all_output.txt -Raw
if ($selectAllOutput -notmatch '(?m)^id \| name \| age\r?$') {
    Pop-Location
    throw 'SELECT * header check failed.'
}
if ($selectAllOutput -notmatch '(?m)^1 \| Kim \| 20\r?$') {
    Pop-Location
    throw 'SELECT * row check failed.'
}

.\sql_processor.exe .\sql\select_name_age.sql > .\tests\select_columns_output.txt 2>&1
if ($LASTEXITCODE -ne 0) {
    Pop-Location
    throw 'SELECT columns command returned a non-zero exit code.'
}
$selectColumnsOutput = Get-Content .\tests\select_columns_output.txt -Raw
if ($selectColumnsOutput -notmatch '(?m)^name \| age\r?$') {
    Pop-Location
    throw 'SELECT column header check failed.'
}
if ($selectColumnsOutput -notmatch '(?m)^Kim \| 20\r?$') {
    Pop-Location
    throw 'SELECT column row check failed.'
}

Write-Host 'Minimal SQL processor checks passed.'
Pop-Location
