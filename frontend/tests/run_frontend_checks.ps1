$ErrorActionPreference = 'Stop'
$projectRoot = Split-Path $PSScriptRoot -Parent

Push-Location $projectRoot

if (-not (Get-Command node -ErrorAction SilentlyContinue)) {
    Pop-Location
    throw 'Node.js is required to run frontend checks.'
}

$requiredFiles = @(
    '.\index.html'
    '.\app.js'
    '.\styles.css'
)

foreach ($file in $requiredFiles) {
    if (-not (Test-Path $file)) {
        Pop-Location
        throw "Missing frontend file: $file"
    }
}

node --check .\app.js
if ($LASTEXITCODE -ne 0) {
    Pop-Location
    throw 'JavaScript syntax check failed.'
}

$html = Get-Content .\index.html -Raw
$requiredSnippets = @(
    'INSERT 데모'
    'SELECT * 데모'
    'SELECT 컬럼 데모'
    'SQL 실행'
    '샘플 데이터 채우기'
    'engine/db/users.csv'
    'engine\sql_processor.exe'
)

foreach ($snippet in $requiredSnippets) {
    if ($html -notmatch [regex]::Escape($snippet)) {
        Pop-Location
        throw "Missing expected frontend content: $snippet"
    }
}

Write-Host 'Frontend demo checks passed.'
Pop-Location
