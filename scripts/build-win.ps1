param([string]$Zig='zig',[string]$Output="$PSScriptRoot\..\build")
$ErrorActionPreference='Stop'
if($env:PROCESSOR_ARCHITECTURE -ne 'AMD64'){throw 'Use x64 PowerShell for this build'}
$Zig=(Get-Command $Zig).Source
$root=(Resolve-Path "$PSScriptRoot\..").Path
$out=(New-Item -ItemType Directory -Path $Output -Force).FullName
$pkg=(New-Item -ItemType Directory -Path "$out\windows" -Force).FullName
Push-Location $out
try {
    & $Zig cc "$root\tests\test.c" -O2 -ffp-contract=off -o test.exe
    if($LASTEXITCODE){throw 'Test compile failed'}
    & .\test.exe
    if($LASTEXITCODE){throw 'DSP checks failed'}
    Set-Location "$root\src\windows"
    & $Zig cc windows.c velora.rc -ffp-contract=off -O2 -s -lole32 -luuid -ladvapi32 -lshell32 -lcomctl32 -lcomdlg32 -lgdi32 -luser32 '-Wl,--subsystem,windows' -o "$pkg\Velora.exe"
    if($LASTEXITCODE){throw 'Windows build failed'}
    Set-Location $root
    $files='LICENSE','licenses','README.md','README.en.md','CHANGELOG.md','CONTRIBUTING.md','THIRD_PARTY_NOTICES.md','assets','presets'
    Copy-Item -Path $files -Destination $pkg -Force -Recurse
    Compress-Archive -Path (@("$pkg\Velora.exe")+@($files | ForEach-Object { "$pkg\$_" })) -DestinationPath "$out\VELORA-Desktop-1.0.0-beta.1-windows-x64.zip" -Force
} finally {Pop-Location}
