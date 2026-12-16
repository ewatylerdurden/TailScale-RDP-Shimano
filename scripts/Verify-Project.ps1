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
    $readme = Get-Content -Raw 'README.md'
    foreach ($m in [regex]::Matches($readme, '(?:\]\(|src=")([^"\)]+)')) {
        $path = $m.Groups[1].Value.Split('#')[0]
        if ($path -and !$path.StartsWith('https://') -and !(Test-Path -LiteralPath $path)) {
            throw "Missing documentation target $path"
        }
    }
    $demo = Get-Item 'docs/Shimano-Neon_16-12_2313.html'
    if (!(Select-String -LiteralPath $demo.FullName -SimpleMatch "connect-src 'none'" -Quiet)) {
        throw 'The demo must remain offline'
    }
    Write-Output 'PASS viewer, project metadata, diagrams, README targets and offline demo policy'
} finally {
    Pop-Location
}
