param(
    [Parameter(Mandatory = $true)][string]$WorkDirectory,
    [string]$Tag = '',
    [switch]$IncludeHardwareTests
)
$ErrorActionPreference = 'Stop'
$source = [System.IO.Path]::GetFullPath((Join-Path $PSScriptRoot '../..'))
$project = [System.IO.File]::ReadAllText((Join-Path $source 'CMakeLists.txt'))
$versionMatch = [regex]::Match($project, 'project\(MeldraUI VERSION ([0-9]+\.[0-9]+\.[0-9]+)')
if (-not $versionMatch.Success) { throw 'Cannot read the workspace version' }
$version = $versionMatch.Groups[1].Value
if ($Tag) {
    $tagMatch = [regex]::Match($Tag, '^v([0-9]+\.[0-9]+\.[0-9]+)(-[0-9A-Za-z]+(?:[.-][0-9A-Za-z]+)*)?$')
    if (-not $tagMatch.Success -or $tagMatch.Groups[1].Value -cne $version) {
        throw "Release tag must match the workspace version v$version (an optional prerelease suffix is allowed)"
    }
}
$work = [System.IO.Path]::GetFullPath($WorkDirectory)
if ($work -eq $source -or $work.StartsWith($source + [System.IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
    throw 'Use an external work directory for independent package validation'
}
if (Test-Path -LiteralPath $work) { throw 'WorkDirectory must not exist; use a fresh path' }
function Invoke-Checked([string]$Program, [string[]]$Arguments) {
    & $Program @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Program failed with exit code $LASTEXITCODE" }
}
New-Item -ItemType Directory -Path $work | Out-Null
Start-Transcript -LiteralPath (Join-Path $work 'build.log') | Out-Null
try {
    $commit = (& git -C $source rev-parse HEAD).Trim()
    if ($LASTEXITCODE -ne 0 -or $commit -notmatch '^[a-f0-9]{40}$') { throw 'Cannot read the source commit' }
    $sourceChanges = @(& git -C $source status --porcelain --untracked-files=normal)
    if ($LASTEXITCODE -ne 0) { throw 'Cannot inspect the source worktree' }
    $sourceDirty = $sourceChanges.Count -gt 0
    if ($env:GITHUB_ACTIONS -eq 'true' -and $sourceDirty) { throw 'Cloud builds require an unmodified checkout' }
    Invoke-Checked 'python' @('-B', (Join-Path $PSScriptRoot 'VerifyDocs.py'))
    foreach ($script in @('tools/UpdateUsageSkills.py', 'tools/UpdateReadmeGallery.py', 'tools/shaders/Generate.py')) {
        Invoke-Checked 'python' @('-B', (Join-Path $source $script), '--check')
    }
    $contractBuild = Join-Path $work 'contract-build'
    $runtime = '-DCMAKE_MSVC_RUNTIME_LIBRARY=MultiThreaded$<$<CONFIG:Debug>:Debug>DLL'
    Invoke-Checked 'cmake' @('-S', $source, '-B', $contractBuild, '-G', 'Visual Studio 17 2022', '-A', 'x64',
        '-DBUILD_TESTING=ON', '-DMELDRA_UI_BUILD_DEMOS=ON', '-DMELDRA_UI_BUILD_INTEGRATIONS=ON',
        '-DMELDRA_UI_BUILD_SAMPLES=ON', '-DMELDRA_UI_DEMO_VULKAN=ON',
        "-DPython3_EXECUTABLE=$((Get-Command python).Source)", $runtime)
    foreach ($configuration in @('Debug', 'Release')) {
        Invoke-Checked 'cmake' @('--build', $contractBuild, '--config', $configuration, '--parallel', '8')
        $tests = @('--test-dir', $contractBuild, '-C', $configuration, '--output-on-failure', '--no-tests=error',
            '--timeout', '120', '--output-junit', (Join-Path $work "$configuration-contract-results.xml"))
        if (-not $IncludeHardwareTests) {
            # Compile every renderer, but do not assume a desktop GPU or Vulkan driver on hosted runners.
            # Explicit DX11/DX12 WARP and shader-compatibility tests remain mandatory.
            $tests += @('-E', '(^VioletUI[.]Demo[.](Dx9|Dx11|Dx12|Vulkan)[.]Smoke$|^VioletUI[.]Canvas[.]Dx11[.]Smoke$|^SlateUI[.]Demo[.]Dx11[.]Smoke$|^Renderer[.]VulkanSources$|^Hosting[.]Win32Overlay([.]D3D12)?([.]VioletE2E)?$)')
        }
        Invoke-Checked 'ctest' $tests
    }
    $artifacts = Join-Path $work 'artifacts'
    New-Item -ItemType Directory -Path $artifacts | Out-Null
    $violetVersion = (Get-Content (Join-Path $source 'products/VioletUI/product.json') -Raw | ConvertFrom-Json).version
    $slateVersion = (Get-Content (Join-Path $source 'products/SlateUI/product.json') -Raw | ConvertFrom-Json).version
    $metadata = [ordered]@{
        schema = 1; product = 'MeldraUI'; version = $version; tag = $Tag; commit = $commit; source_dirty = $sourceDirty
        platform = 'windows-x64'; toolset = 'MSVC 2022'; language_minimum = 'C++20'; license = 'MIT'
        products = @{ VioletUI = $violetVersion; SlateUI = $slateVersion }
        binary_sdk = 'VioletUI + DX11 + execution adapters'
        configurations = @{ Debug = '/MDd'; Release = '/MD' }
        demo_bundle = 'Ten standalone Release /MT EXEs and one injected overlay DLL with font, notices and overlay launchers'
        hardware_tests_requested = [bool]$IncludeHardwareTests
    }
    $metadataJson = $metadata | ConvertTo-Json -Depth 5
    [System.IO.File]::WriteAllText((Join-Path $artifacts 'release-info.json'), $metadataJson, [System.Text.UTF8Encoding]::new($false))
    & (Join-Path $PSScriptRoot 'BuildDemoPackage.ps1') -WorkDirectory (Join-Path $work 'standalone-demos') `
        -MetadataPath (Join-Path $artifacts 'release-info.json') -OutputDirectory $artifacts `
        -IncludeHardwareTests:$IncludeHardwareTests
    if ($LASTEXITCODE -ne 0) { throw 'Standalone demo packaging failed' }
    $packageName = "VioletUI-$violetVersion-windows-x64-msvc2022-md"
    $package = Join-Path $work "package/$packageName"
    & (Join-Path $source 'tools/binary-package/Build.ps1') -Output $package -BuildDirectory (Join-Path $work 'sdk-build')
    if ($LASTEXITCODE -ne 0) { throw 'SDK packaging failed' }
    if ((Get-FileHash -LiteralPath (Join-Path $package 'LICENSE')).Hash -cne
        (Get-FileHash -LiteralPath (Join-Path $source 'LICENSE')).Hash) { throw 'SDK license mismatch' }
    foreach ($suffix in @('.md', '.en.md')) {
        $readme = [System.IO.File]::ReadAllText((Join-Path $source "tools/binary-package/README$suffix"))
        $readme = $readme.Replace('](../../integration/execution/', '](docs/execution/').Replace('](../../docs/', '](docs/')
        [System.IO.File]::WriteAllText((Join-Path $package "README$suffix"), $readme, [System.Text.UTF8Encoding]::new($false))
    }
    [System.IO.File]::WriteAllText((Join-Path $package 'release-info.json'), $metadataJson, [System.Text.UTF8Encoding]::new($false))
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    $archive = Join-Path $artifacts "$packageName.zip"
    [System.IO.Compression.ZipFile]::CreateFromDirectory($package, $archive,
        [System.IO.Compression.CompressionLevel]::Optimal, $true)
    $extracted = Join-Path $work 'extracted-sdk'
    [System.IO.Compression.ZipFile]::ExtractToDirectory($archive, $extracted)
    $consumerBuild = Join-Path $work 'sdk-consumer-build'
    Invoke-Checked 'cmake' @('-S', (Join-Path $source 'tools/ci/consumer'), '-B', $consumerBuild,
        '-G', 'Visual Studio 17 2022', '-A', 'x64', "-DMELDRA_UI_SDK_ROOT=$extracted/$packageName", $runtime)
    foreach ($configuration in @('Debug', 'Release')) {
        Invoke-Checked 'cmake' @('--build', $consumerBuild, '--config', $configuration, '--parallel', '8')
        Invoke-Checked 'ctest' @('--test-dir', $consumerBuild, '-C', $configuration, '--output-on-failure',
            '--no-tests=error', '--timeout', '60', '--output-junit', (Join-Path $work "$configuration-sdk-consumer-results.xml"))
    }
    foreach ($productName in @('VioletUI', 'SlateUI')) {
        $productVersion = $metadata.products[$productName]
        $sourcePackage = Join-Path $work "source-packages/$productName-$productVersion-integrations-source"
        Invoke-Checked 'python' @('-B', (Join-Path $source 'tools/ExportProduct.py'), $productName,
            '--with-integrations', '--output', $sourcePackage)
        $sourceArchive = "$sourcePackage.zip"
        Invoke-Checked 'python' @('-B', (Join-Path $PSScriptRoot 'VerifySourceArchive.py'), $sourceArchive,
            '--license', (Join-Path $source 'LICENSE'))
        $extractedSource = Join-Path $work "extracted-$productName"
        [System.IO.Compression.ZipFile]::ExtractToDirectory($sourceArchive, $extractedSource)
        $packageRoot = Join-Path $extractedSource ([System.IO.Path]::GetFileName($sourcePackage))
        $sourceConsumerBuild = Join-Path $work "$productName-source-consumer-build"
        Invoke-Checked 'cmake' @('-S', $packageRoot, '-B', $sourceConsumerBuild, '-G', 'Visual Studio 17 2022', '-A', 'x64',
            '-DMELDRA_UI_BUILD_SAMPLES=ON', '-DMELDRA_UI_BUILD_INTEGRATIONS=OFF', $runtime)
        foreach ($configuration in @('Debug', 'Release')) {
            Invoke-Checked 'cmake' @('--build', $sourceConsumerBuild, '--config', $configuration, '--parallel', '8')
            foreach ($program in @('Sample', 'Recipes')) {
                Invoke-Checked (Join-Path $sourceConsumerBuild "bin/$configuration/$productName.$program.exe") @()
            }
        }
        Copy-Item -LiteralPath $sourceArchive -Destination $artifacts
    }
    $sums = Get-ChildItem -LiteralPath $artifacts -File | Sort-Object Name | ForEach-Object {
        (Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256).Hash.ToLowerInvariant() + '  ' + $_.Name
    }
    [System.IO.File]::WriteAllLines((Join-Path $artifacts 'SHA256SUMS.txt'), $sums, [System.Text.UTF8Encoding]::new($false))
    Write-Output "Validated UI packages: $artifacts"
} finally {
    Stop-Transcript | Out-Null
}
