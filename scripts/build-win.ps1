param([string]$Zig='zig',[string]$Output="$PSScriptRoot\..\build")
$ErrorActionPreference='Stop'
if($env:PROCESSOR_ARCHITECTURE -ne 'AMD64'){throw 'Use x64 PowerShell for this build'}
$Zig=(Get-Command $Zig).Source
$root=(Resolve-Path "$PSScriptRoot\..").Path
$out=(New-Item -ItemType Directory -Path $Output -Force).FullName
$pkg=(New-Item -ItemType Directory -Path "$out\windows" -Force).FullName
Push-Location $out
try {
# Use Blood 0.0.30 from PATH, or fetch the pinned official toolchain in CI.
if (!(Get-Command blood -ErrorAction SilentlyContinue)) {
 if (!$env:GITHUB_ACTIONS){ throw 'Install Blood 0.0.30 first' }
 Invoke-WebRequest 'https://github.com/anomalyco/blood/releases/download/v0.0.30/blood-0.0.30-windows-x86_64.zip' -OutFile blood.zip
 if ((Get-FileHash blood.zip).Hash -ne 'CD2AFE5AEEB4A63D72CF7800B27BB349A99B069DDBAE7592852778DBF9FDDBEC'){throw 'Blood checksum'}
 New-Item -ItemType Directory tool -Force | Out-Null
 tar -xf blood.zip -C tool
 $env:Path="$PWD/tool/bin;$env:Path"
}
Copy-Item "$root/scripts/fast.c","$root/scripts/shim.c","$root/scripts/jump.def","$root/core" -Destination . -Recurse -Force
$env:TMP=$env:TEMP=$env:LOCALAPPDATA=$env:HOME=$env:USERPROFILE=$PWD.Path
$env:ZIG_GLOBAL_CACHE_DIR="$PWD/zc"
$env:ZIG_LOCAL_CACHE_DIR="$PWD/zl"
$env:BLOOD_CPU="none"
$env:BLOOD_OBJ_CACHE="0"
$env:BLOOD_CC="$PWD/fast-clang.exe"
$env:BLOOD_WASM_LD="$PWD/wasm-ld.exe"
$env:PATH="$PWD;$env:PATH"
function Invoke-BuildTool($tool,[string[]]$arguments) {
 & $tool @arguments
 if($LASTEXITCODE -ne 0){throw "$tool failed"}
}
$zigHome=Split-Path -Parent (Get-Command zig).Source
Invoke-BuildTool zig @('cc','shim.c','-o','clang.exe')
Copy-Item clang.exe wasm-ld.exe -Force
Invoke-BuildTool zig @('cc','fast.c','-o','fast-clang.exe')
Invoke-BuildTool zig @('dlltool','-m','i386:x86-64','-d','jump.def','-l','jump.lib')
Invoke-BuildTool zig @('dlltool','-m','i386:x86-64','-d',"$zigHome/lib/libc/mingw/lib-common/api-ms-win-core-synch-l1-2-0.def",'-l','sync.lib')
Push-Location core
try {
 Invoke-BuildTool blood @('check')
 Invoke-BuildTool blood @('test','--engine','vm')
 Invoke-BuildTool blood @('build','core','--release','--opt','3','--lto','full','--emit','cdylib','-o','../core.dll')
} finally { Pop-Location }
Copy-Item core.dll $pkg -Force
    & $Zig cc "$root\tests\test.c" core.lib -O2 -ffp-contract=off -o test.exe
    if($LASTEXITCODE){throw 'Test compile failed'}
    & .\test.exe
    if($LASTEXITCODE){throw 'DSP checks failed'}
    Set-Location "$root\src\windows"
    & $Zig cc windows.c velora.rc "$out/core.lib" -ffp-contract=off -O2 -s -lole32 -luuid -ladvapi32 -lshell32 -lcomctl32 -lcomdlg32 -lgdi32 -luser32 '-Wl,--subsystem,windows' -o "$pkg\Velora.exe"
    if($LASTEXITCODE){throw 'Windows build failed'}
    Set-Location $root
    $files='LICENSE','licenses','README.md','README.en.md','CHANGELOG.md','CONTRIBUTING.md','THIRD_PARTY_NOTICES.md','assets','presets'
    Copy-Item -Path $files -Destination $pkg -Force -Recurse
    Compress-Archive -Path (@("$pkg\Velora.exe","$pkg\core.dll")+@($files | ForEach-Object { "$pkg\$_" })) -DestinationPath "$out\VELORA-Desktop-1.0.0-beta.2-windows-x64.zip" -Force
} finally {Pop-Location}
