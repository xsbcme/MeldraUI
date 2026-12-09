param(
    [Parameter(Mandatory = $true)][string]$WorkDirectory,
    [Parameter(Mandatory = $true)][string]$MetadataPath,
    [Parameter(Mandatory = $true)][string]$OutputDirectory
)
$ErrorActionPreference = 'Stop'
$source = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$work = [System.IO.Path]::GetFullPath($WorkDirectory)
if (Test-Path -LiteralPath $work) { throw 'Demo WorkDirectory must not exist' }
if ($work -eq $source -or $work.StartsWith($source + [System.IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Demo WorkDirectory must be outside the source tree'
}
$metadata = Get-Content -LiteralPath $MetadataPath -Raw | ConvertFrom-Json
function Invoke-DemoChecked([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed with exit code $LASTEXITCODE" }
}
New-Item -ItemType Directory -Path $work | Out-Null
$build = Join-Path $work 'build'
# A separate, internally consistent /MT build; SDKs continue to use /MD and /MDd.
Invoke-DemoChecked 'cmake' @('-S', $source, '-B', $build, '-G', 'Visual Studio 17 2022', '-A', 'x64',
    '-DBUILD_TESTING=OFF', '-DMELDRA_UI_BUILD_DEMOS=ON', '-DMELDRA_UI_BUILD_SAMPLES=OFF',
    '-DMELDRA_UI_BUILD_INTEGRATIONS=ON', '-DMELDRA_UI_DEMO_VULKAN=ON',
    '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded')
Invoke-DemoChecked 'cmake' @('--build', $build, '--config', 'Release', '--parallel', '8', '--target',
    'VioletUI.Demo.Dx9', 'VioletUI.Demo.Dx11', 'VioletUI.Demo.Dx12', 'VioletUI.Demo.Vulkan',
    'VioletUI.Canvas.Dx11', 'SlateUI.Demo.Dx11')
$name = "MeldraUI-$($metadata.version)-demos-windows-x64"
$archive = Join-Path $work "$name.zip"
Invoke-DemoChecked 'python' @('-B', (Join-Path $PSScriptRoot 'PackageDemos.py'),
    '--binary-directory', (Join-Path $build 'bin/Release'), '--metadata', $MetadataPath, '--output', $archive)
Add-Type -AssemblyName System.IO.Compression.FileSystem
$extracted = Join-Path $work 'extracted'
[System.IO.Compression.ZipFile]::ExtractToDirectory($archive, $extracted)
$root = Join-Path $extracted $name
$unrelated = Join-Path $work 'unrelated working directory'
New-Item -ItemType Directory -Path $unrelated | Out-Null
$manifest = Get-Content -LiteralPath (Join-Path $root 'release-info.json') -Raw | ConvertFrom-Json
if ($manifest.commit -cne $metadata.commit -or $manifest.tag -cne $metadata.tag -or
    $manifest.demo_bundle.runtime -cne '/MT') { throw 'Demo source identity/runtime mismatch' }
$runs = @(
    @{ Name = 'VioletUI.Demo.Dx11'; Frames = 0 },
    @{ Name = 'VioletUI.Demo.Dx12'; Frames = 0 },
    @{ Name = 'VioletUI.Canvas.Dx11'; Frames = 48 },
    @{ Name = 'SlateUI.Demo.Dx11'; Frames = 48 }
)
foreach ($run in $runs) {
    $program = $run.Name
    $stdout = Join-Path $work "$program.stdout.log"
    $stderr = Join-Path $work "$program.stderr.log"
    # Test the extracted program, with an unrelated cwd and no developer PATH.
    $previousPath = $env:PATH
    try {
        $env:PATH = "$env:SystemRoot/System32;$env:SystemRoot"
        $arguments = @('--smoke-test', '--warp')
        if ($run.Frames) { $arguments += "--frames=$($run.Frames)" }
        $process = Start-Process -FilePath (Join-Path $root "$program.exe") -WorkingDirectory $unrelated -WindowStyle Hidden `
            -ArgumentList $arguments `
            -PassThru -RedirectStandardOutput $stdout -RedirectStandardError $stderr
        if (-not $process.WaitForExit(120000)) {
            $process.Kill()
            throw "Extracted demo timed out: $program"
        }
        $process.WaitForExit()
        $result = Get-Content -LiteralPath $stdout -Raw
        $completion = [regex]::Match($result, '(?m)^Demo completed: ([1-9][0-9]*) frames, resize smoke passed\r?$')
        if ($process.ExitCode -ne 0 -or -not $completion.Success -or
            ($run.Frames -and [int]$completion.Groups[1].Value -ne $run.Frames)) {
            Get-Content -LiteralPath $stderr | Write-Output
            throw "Extracted demo failed: $program (exit $($process.ExitCode))"
        }
        Write-Output "Extracted WARP demo passed: $program ($($completion.Groups[1].Value) frames)"
    } finally { $env:PATH = $previousPath }
}
New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
# Copy without replacing an existing release payload.
[System.IO.File]::Copy($archive, (Join-Path $OutputDirectory "$name.zip"), $false)
Write-Output "Validated runnable demo package: $name.zip"
