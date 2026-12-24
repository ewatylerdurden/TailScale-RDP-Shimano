#Requires -Version 7.6
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$OutputRoot,
    [string]$CompilerBin = 'C:\msys64\ucrt64\bin',
    [string]$Archive
)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$env:PATH = "$CompilerBin;$env:PATH"
$stamp = Get-Date -Format 'dd-MM_HHmm'
$root = (New-Item -ItemType Directory -Path (Join-Path $OutputRoot "Build_$stamp")).FullName
$src = (Resolve-Path "$PSScriptRoot/..").Path
if (!$Archive) {
    $archive = "$root/mbedtls-3.6.4.tar.bz2"
    curl.exe -fsSL --retry 2 -o $archive https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-3.6.4/mbedtls-3.6.4.tar.bz2
}
if ((Get-FileHash -LiteralPath $archive).Hash -ne 'ec35b18a6c593cf98c3e30db8b98ff93e8940a8c4e690e66b41dfc011d678110') { throw 'Unexpected Mbed TLS hash' }
tar.exe -xjf $archive -C $root
$tls = "$root/mbedtls-3.6.4"
$vendor = "$src/tailrtc/third_party"
Copy-Item "$vendor/mbedtls_tailrtc_config.h" "$tls/include/mbedtls/mbedtls_config.h" -Force
Copy-Item "$vendor/cng_alt/*.h" "$tls/include/mbedtls/" -Force
$prefix = "$src/tailrtc/.deps/mbedtls-min"
cmake -S $tls -B "$root/tls" -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel -DENABLE_TESTING=OFF -DENABLE_PROGRAMS=OFF -DMBEDTLS_FATAL_WARNINGS=OFF "-DCMAKE_INSTALL_PREFIX=$prefix"
cmake --build "$root/tls" --parallel 6
cmake --install "$root/tls"
cmake -S "$src/windows" -B "$root/app" -G Ninja -DCMAKE_BUILD_TYPE=Release "-DTAILREMOTE_VERSION=2.2.0-shimano" -DTAILREMOTE_BUILD_TESTS=ON
cmake --build "$root/app" --parallel 6 --target TailRemote test_input
& "$root/app/test_input.exe"
$meta = (Get-Item "$root/app/TailRemote.exe").VersionInfo
if ($meta.ProductVersion -ne '2.2.0' -or $meta.ProductName -ne 'TailScale RDP Shimano') {
    throw 'Unexpected product metadata'
}
$dest = (New-Item -ItemType Directory -Path "$OutputRoot/TailScale-RDP-Shimano-Windows_$stamp").FullName
Copy-Item "$root/app/TailRemote.exe","$src/LICENSE","$src/THIRD_PARTY_LICENSES.md" $dest
Copy-Item "$src/web" "$dest/Web" -Recurse
Copy-Item "$src/README.md","$src/docs/Shimano-Neon_16-12_2313.html" $dest
Copy-Item "$src/docs/Shimano-MacBook_17-12_0010.html" $dest
# The second run checks that a trailing space, as Windows PowerShell 5.1 adds, still works.
foreach ($mode in '--controls-test', '--controls-test ') {
    $test = Start-Process "$dest/TailRemote.exe" -ArgumentList $mode -WindowStyle Hidden -PassThru
    if (!$test.WaitForExit(10000) -or $test.ExitCode -ne 0) { throw "Controls smoke failed for '$mode'" }
}
Write-Output "PASS controls smoke $dest"
Get-FileHash "$dest/TailRemote.exe"
