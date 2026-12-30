param(
    [Parameter(Mandatory=$true)]
    [string]$PackageDirectory,
    [switch]$UpdateRootLauncher
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$package = (Resolve-Path -LiteralPath $PackageDirectory).Path
$rootPath = [IO.Path]::GetFullPath($root)
$distribution = (Join-Path $rootPath 'Distribution') + [IO.Path]::DirectorySeparatorChar
if (!$package.StartsWith($distribution, [StringComparison]::OrdinalIgnoreCase) -or
    !(Test-Path -LiteralPath (Join-Path $package 'DarkCloudRebirth.exe') -PathType Leaf) -or
    !(Test-Path -LiteralPath (Join-Path $package 'DarkCloudRebirth/Binaries/Win64') -PathType Container)) {
    throw 'Select an extracted Windows game package inside Distribution.'
}
$runtime = Join-Path $root 'vc_redist.x64.exe'
$signature = Get-AuthenticodeSignature -LiteralPath $runtime
if ($signature.Status -ne 'Valid' -or $signature.SignerCertificate.Subject -notmatch 'CN=Microsoft Corporation,') {
    throw 'The Visual C++ installer must carry a valid Microsoft Corporation signature.'
}
if ($UpdateRootLauncher) {
    $expected = Join-Path $root 'Distribution/Latest Game/Windows'
    if ($package -ne $expected) {
        throw 'Update LatestPackage in Tools/PlayLatestGame.cs and the corresponding package check before switching releases.'
    }
}
$csc = Join-Path $env:WINDIR 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
$source = Join-Path $PSScriptRoot 'PlayLatestGame.cs'
$entry = Join-Path $package 'Play DarkCloudRebirth.exe'
& $csc /nologo /target:winexe /platform:x64 /reference:System.Windows.Forms.dll "/out:$entry" $source
if ($LASTEXITCODE -ne 0) { throw 'The launcher failed to compile.' }

Copy-Item -LiteralPath $runtime -Destination (Join-Path $package 'vc_redist.x64.exe') -Force
Copy-Item -LiteralPath (Join-Path $root 'Docs/Windows Preview README.txt') -Destination (Join-Path $package 'README.txt') -Force
Copy-Item -LiteralPath (Join-Path $root 'CREDITS.txt') -Destination (Join-Path $package 'CREDITS.txt') -Force
if ($UpdateRootLauncher) {
    $active = Join-Path $root 'DarkCloudRebirth.exe'
    $history = Join-Path $root 'BuildLogs/History/Launchers'
    $null = New-Item -ItemType Directory -Force -Path $history
    $candidate = Join-Path $history 'DarkCloudRebirth-SetupLauncher.exe'
    $backup = Join-Path $history ('DarkCloudRebirth-BeforePrerequisites-' + (Get-Date -Format yyyyMMddHHmmssfff) + '.exe')
    Copy-Item -LiteralPath $entry -Destination $candidate -Force
    [IO.File]::Replace($candidate, $active, $backup)
}
Write-Output "Windows setup ready at $package"
