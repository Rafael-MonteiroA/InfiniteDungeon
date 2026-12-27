param([Parameter(Mandatory=$true)][string]$OutputDirectory)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$oldFlags = $env:CARGO_ENCODED_RUSTFLAGS
$oldStrip = $env:CARGO_PROFILE_RELEASE_STRIP
$prefixes = @($root, $env:USERPROFILE) | Where-Object { $_ }
$flags = @()
foreach ($prefix in $prefixes) {
    $flags += "--remap-path-prefix=$prefix=/build"
    $flags += "--remap-path-prefix=$($prefix.Replace('\','/'))=/build"
}
try {
    $env:CARGO_ENCODED_RUSTFLAGS = $flags -join [char]0x1f
    $env:CARGO_PROFILE_RELEASE_STRIP = 'symbols'
    Push-Location (Join-Path $root 'companion')
    try {
        npm run tauri -- build --no-bundle
        if ($LASTEXITCODE -ne 0) { throw 'Companion build failed.' }
    } finally { Pop-Location }
    $exe = Join-Path $root 'companion/src-tauri/target/release/infinite-dungeon-companion.exe'
    $bytes = [IO.File]::ReadAllBytes($exe)
    $ascii = [Text.Encoding]::UTF8.GetString($bytes)
    $wide = [Text.Encoding]::Unicode.GetString($bytes)
    if (($env:USERPROFILE -and ($ascii.Contains($env:USERPROFILE) -or $wide.Contains($env:USERPROFILE))) -or
        ($env:USERNAME -and ($ascii.Contains($env:USERNAME) -or $wide.Contains($env:USERNAME)))) {
        throw 'The executable contains a local user identifier. Do not publish it.'
    }
    New-Item -ItemType Directory -Path $OutputDirectory -Force | Out-Null
    $stage = Join-Path $OutputDirectory ('package-' + [guid]::NewGuid().ToString())
    New-Item -ItemType Directory -Path $stage | Out-Null
    try {
        Copy-Item -LiteralPath $exe -Destination $stage
        @'
Extraia o ZIP e abra infinite-dungeon-companion.exe.
Feche qualquer minerador USB antigo, conecte a LilyGO e selecione A.
O Microsoft WebView2 Runtime é necessário.
Consulte o README do projeto para configuração e documentação.
'@ | Set-Content -LiteralPath (Join-Path $stage 'LEIA-ME.txt') -Encoding UTF8
        $version = (Get-Content (Join-Path $root 'companion/package.json') -Raw | ConvertFrom-Json).version
        $zip = Join-Path $OutputDirectory "Infinite-Dungeon-Companion-$version-windows-x64.zip"
        Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip -Force
        Write-Output $zip
    } finally {
        $resolvedStage = (Resolve-Path -LiteralPath $stage).Path
        $resolvedOutput = (Resolve-Path -LiteralPath $OutputDirectory).Path
        if ((Split-Path -Parent $resolvedStage) -eq $resolvedOutput -and
            (Split-Path -Leaf $resolvedStage) -like 'package-*') {
            Remove-Item -LiteralPath $resolvedStage -Recurse -Force
        }
    }
} finally {
    $env:CARGO_ENCODED_RUSTFLAGS = $oldFlags
    $env:CARGO_PROFILE_RELEASE_STRIP = $oldStrip
}
