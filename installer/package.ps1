# Build in a fresh directory. Never consume an existing application, user state or CLI profile.
[CmdletBinding()]
param(
    [string]$QtDir = $env:QTDIR,
    [string]$Compiler = $env:ISCC,
    [string]$CrtDir = $env:BOZHOU_CRT
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (!$QtDir) { $QtDir = Join-Path $root 'tools\Qt\6.8.3\msvc2022_64' }
if (!$Compiler) { $Compiler = (Get-Command ISCC.exe -ErrorAction Stop).Source }
if (!$CrtDir) {
    $vs = 'C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Redist\MSVC'
    $latest = Get-ChildItem -LiteralPath $vs -Directory |
        Where-Object { $_.Name -match '^14\.\d+\.\d+$' } |
        Sort-Object { [version]$_.Name } -Descending | Select-Object -First 1
    $CrtDir = Join-Path $latest.FullName 'x64\Microsoft.VC143.CRT'
}
$Compiler = (Resolve-Path -LiteralPath $Compiler).Path
$QtDir = (Resolve-Path -LiteralPath $QtDir).Path
$CrtDir = (Resolve-Path -LiteralPath $CrtDir).Path
$stage = Join-Path $root ("build\pack-" + [Guid]::NewGuid().ToString('N'))
$out = Join-Path $root 'build\release'
$null = New-Item -ItemType Directory -Path $stage,$out -Force
$previousQt = $env:QTDIR
$previousChecks = $env:BOZHOU_CHECKS
try {
    $env:QTDIR = $QtDir
    $env:BOZHOU_CHECKS = 'OFF'
    Copy-Item -LiteralPath (Join-Path $root 'src') -Destination $stage -Recurse
    & "$stage\src\build.cmd"
    if ($LASTEXITCODE) { throw "C++ build failed ($LASTEXITCODE)" }
} finally {
    $env:QTDIR = $previousQt
    $env:BOZHOU_CHECKS = $previousChecks
}
$payload = Join-Path $stage 'app'
foreach ($dll in @('msvcp140', 'msvcp140_1', 'msvcp140_2', 'msvcp140_atomic_wait',
                    'vcruntime140', 'vcruntime140_1', 'concrt140')) {
    Copy-Item -LiteralPath (Join-Path $CrtDir "$dll.dll") -Destination $payload
}
$exe = Join-Path $payload 'Bozhou.exe'
$version = (Get-Item -LiteralPath $exe).VersionInfo.ProductVersion
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Invalid executable version.' }
$art = Join-Path $stage 'art'
$render = Start-Process -FilePath $exe -ArgumentList ('--render-installer "' + $art + '"') -PassThru -Wait -WindowStyle Hidden
if ($render.ExitCode) { throw "Rendering wizard assets failed ($($render.ExitCode))" }
$language = Join-Path $stage 'ChineseSimplified.isl'
$url = 'https://raw.githubusercontent.com/jrsoftware/issrc/is-6_7_3/Files/Languages/Unofficial/ChineseSimplified.isl'
$localLang = Join-Path (Split-Path -Parent $Compiler) 'Languages\ChineseSimplified.isl'
if (Test-Path -LiteralPath $localLang) {
    Copy-Item -LiteralPath $localLang -Destination $language
} else {
    Invoke-WebRequest -Uri $url -OutFile $language -UseBasicParsing
}
if ((Get-FileHash -LiteralPath $language).Hash -ne '7D544B9BB1D142CFA11F2E5D3CC8ABE2E55F8E066C5124E3772675AA236E1278') {
    throw 'Use the ChineseSimplified.isl translation from Inno Setup 6.7.3.'
}
$name = "Bozhou-Setup-$version-x64"
& $Compiler "/DStage=$stage" "/DVersion=$version" "/O$out" "/F$name" "$PSScriptRoot\Bozhou.iss"
if ($LASTEXITCODE) { throw "Setup compilation failed ($LASTEXITCODE)" }
$file = Join-Path $out "$name.exe"
$sha = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant()
[IO.File]::WriteAllText("$file.sha256", "$sha  $name.exe" + [Environment]::NewLine, [Text.Encoding]::ASCII)
Write-Output "Stage: $stage"
Write-Output "Installer: $file"
Write-Output "SHA256: $sha"
