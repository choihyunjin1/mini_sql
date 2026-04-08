$ErrorActionPreference = 'Stop'
$projectRoot = $PSScriptRoot

$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'

if (-not (Test-Path $vswhere)) {
    throw 'vswhere.exe was not found.'
}

$installPath = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath

if (-not $installPath) {
    throw 'Visual Studio C compiler tools were not found.'
}

$vsDevCmd = Join-Path $installPath 'Common7\Tools\VsDevCmd.bat'

if (-not (Test-Path $vsDevCmd)) {
    throw 'VsDevCmd.bat was not found.'
}

$sources = @(
    'sql_processor.c'
    'src\\common.c'
    'src\\parser.c'
    'src\\storage.c'
    'src\\executor.c'
    'src\\file_io.c'
) -join ' '

$command = "`"$vsDevCmd`" -arch=x64 >nul && cl /nologo /W4 /TC /D_CRT_SECURE_NO_WARNINGS /I include $sources /Fe:sql_processor.exe"
Push-Location $projectRoot
cmd /c $command
Pop-Location

if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}
