<#
 Builds, tests and packages RatOS on Windows x64.  Output: dist\out\
   RatOS-<v>-windows-x64-portable.zip, RatOS-<v>-windows-x64-setup.exe
   (if Inno Setup is installed) and SHA256SUMS.txt.
 Needs: CMake, a C compiler (Visual Studio Build Tools), Git, Python 3.
 Usage: powershell -File scripts\build-local.ps1 [-SkipTests] [-NoInstaller]
#>
param([switch]$SkipTests, [switch]$NoInstaller)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root
function Run($cmd) { & $cmd[0] $cmd[1..($cmd.Length - 1)]; if ($LASTEXITCODE -ne 0) { throw "failed: $($cmd -join ' ')" } }

$version = [regex]::Match((Get-Content CMakeLists.txt -Raw), 'project\(RatOS\s+VERSION\s+(\d+\.\d+\.\d+)').Groups[1].Value
if (-not $version) { throw "version not found in CMakeLists.txt" }
Write-Host "RatOS $version"

Run @("cmake", "-S", ".", "-B", "build")
Run @("cmake", "--build", "build", "--config", "Release", "-j")
if (-not $SkipTests) { Run @("ctest", "--test-dir", "build", "-C", "Release", "--output-on-failure") }

Remove-Item -Recurse -Force dist -ErrorAction SilentlyContinue
Run @("python", "scripts\package.py", "stage", "--platform", "windows", "--build-dir", "build", "--out", "dist\stage", "--version", $version)
Run @("python", "scripts\package.py", "archive", "--platform", "windows", "--stage", "dist\stage", "--version", $version, "--out", "dist\out")

if (-not $NoInstaller) {
    $iscc = (Get-Command ISCC.exe -ErrorAction SilentlyContinue).Source
    foreach ($p in "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe", "$env:ProgramFiles\Inno Setup 6\ISCC.exe", "$env:LOCALAPPDATA\Programs\Inno Setup 6\ISCC.exe") {
        if (-not $iscc -and (Test-Path $p)) { $iscc = $p }
    }
    if ($iscc) {
        Run @($iscc, "/DAppVersion=$version", "/DStageDir=$root\dist\stage", "/DOutDir=$root\dist\out", "packaging\windows\ratos.iss")
    } else {
        Write-Warning "Inno Setup 6 not found: installer skipped (https://jrsoftware.org/isdl.php)"
    }
}

Remove-Item -Recurse -Force dist\smoke -ErrorAction SilentlyContinue
Expand-Archive (Get-ChildItem dist\out\*-portable.zip).FullName -DestinationPath dist\smoke
Run @("python", "scripts\smoke_test.py", "--dir", "dist\smoke\RatOS", "--version", $version)
Run @("python", "scripts\package.py", "checksums", "dist\out")
Write-Host "Done: $root\dist\out"
