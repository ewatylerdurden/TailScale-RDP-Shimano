#Requires -Version 7.6
[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
Push-Location (Resolve-Path "$PSScriptRoot/..")
try {
    git diff --check
    git diff --cached --check
    $tests = (Get-ChildItem 'tests/*.test.mjs' -File).FullName
    if (!$tests) { throw 'No browser tests found' }
    node --test @tests
    foreach ($module in Get-ChildItem web -File -Filter '*.js') {
        node --check $module.FullName
    }
    $name = 'TailScale RDP Shimano'
    $manifest = Get-Content -Raw 'web/viewer.webmanifest' | ConvertFrom-Json
    [xml]$info = Get-Content -Raw 'macos/Packaging/Info.plist'
    $bundle = $info.SelectSingleNode("//key[.='CFBundleDisplayName']/following-sibling::string[1]")
    if ($manifest.name -cne $name -or $bundle.InnerText -cne $name) {
        throw 'Bundle and viewer display names must agree'
    }
    foreach ($svg in Get-ChildItem 'docs/assets/shimano-*.svg') {
        [xml]$doc = Get-Content -LiteralPath $svg.FullName -Raw
        if ($doc.DocumentElement.LocalName -ne 'svg') { throw "Invalid diagram $svg" }
    }
    # The host, browser and Mac bundle use a single original skyline.
    $banner = [IO.File]::ReadAllBytes((Resolve-Path 'web/night-city.png').Path)
    if ($banner.Length -lt 24 -or [Convert]::ToHexString($banner[0..7]) -ne '89504E470D0A1A0A' -or
        [Convert]::ToHexString($banner[16..23]) -ne '0000066800000170') {
        throw 'Expected the 1640 x 368 Night City PNG'
    }
    [xml]$icon = Get-Content -LiteralPath 'web/icon.svg' -Raw
    if ($icon.DocumentElement.LocalName -ne 'svg') { throw 'Invalid Shimano icon' }
    $rawUrl = 'https://github.com/ewatylerdurden/TailScale-RDP-Shimano/raw/refs/heads/main/'
    foreach ($guide in Get-Item 'README.md','docs/MACBOOK-NL.md','docs/SHIMANO.md') {
        $content = Get-Content -LiteralPath $guide.FullName -Raw
        foreach ($m in [regex]::Matches($content, '(?:\]\(|src=")([^"\)]+)')) {
            $path = $m.Groups[1].Value.Split('#')[0]
            if ($path.StartsWith($rawUrl)) {
                $path = $path.Substring($rawUrl.Length)
            } elseif ($path -and !$path.StartsWith('https://')) {
                $path = Join-Path $guide.DirectoryName $path
            } else {
                continue
            }
            if (!(Test-Path -LiteralPath $path)) { throw "Missing $path in $($guide.Name)" }
        }
    }
    $check = Get-Content -Raw 'docs/Shimano-MacBook_17-12_0010.html'
    if (!$check.Contains("connect-src 'none'") -or !$check.Contains([Convert]::ToBase64String($banner))) {
        throw 'The offline MacBook check must embed the shared banner and block connections'
    }
    $scriptText = [regex]::Match($check, '(?s)<script>(.+?)</script>').Groups[1].Value
    if (!$scriptText) { throw 'Browser check script is missing' }
    $scriptText | node --check -
    $demo = Get-Item 'docs/Shimano-Neon_16-12_2313.html'
    if (!(Select-String -LiteralPath $demo.FullName -SimpleMatch "connect-src 'none'" -Quiet)) {
        throw 'The demo must remain offline'
    }
    Write-Output 'PASS viewer, project metadata, diagrams, guide links, MacBook check and offline demo policy'
} finally {
    Pop-Location
}
