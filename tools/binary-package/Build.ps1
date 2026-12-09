param(
    [Parameter(Mandatory = $true)][string]$Output,
    [string]$BuildDirectory = ''
)
$ErrorActionPreference = 'Stop'
$source = $PSScriptRoot
if (-not $BuildDirectory) { $BuildDirectory = Join-Path $source 'build' }
$outputPath = [System.IO.Path]::GetFullPath($Output)
if (Test-Path -LiteralPath $outputPath) { throw "Output already exists: $outputPath" }
$stagingPath = $outputPath + '.staging-' + [Guid]::NewGuid().ToString('N')
function Invoke-Checked([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed with exit code $LASTEXITCODE" }
}
Invoke-Checked 'cmake' @('-S', $source, '-B', $BuildDirectory, '-G', 'Visual Studio 17 2022', '-A', 'x64')
foreach ($configuration in @('Debug', 'Release')) {
    Invoke-Checked 'cmake' @('--build', $BuildDirectory, '--config', $configuration, '--target', 'VioletUI', 'MeldraUI.Renderer.Dx11', 'MeldraUI.Execution.SerialWorker', '--parallel', '8')
    Invoke-Checked 'cmake' @('--install', $BuildDirectory, '--config', $configuration, '--prefix', $stagingPath)
}

Move-Item -LiteralPath $stagingPath -Destination $outputPath
