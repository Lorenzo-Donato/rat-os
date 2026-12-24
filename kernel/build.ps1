# @pt Compila o RatKernel e o inicia no QEMU. Com -BuildOnly, só compila.
# @pt O que vier em -Append chega ao kernel: tente -Append panic.
# @pt Precisa do LLVM (clang e ld.lld) e do QEMU. Para instalar:
# @en Compiles RatKernel and starts it in QEMU. With -BuildOnly, only compiles.
# @en What comes in -Append reaches the kernel: try -Append panic.
# @en Needs LLVM (clang and ld.lld) and QEMU. To install them:
#   winget install LLVM.LLVM
#   winget install SoftwareFreedomConservancy.QEMU
param([switch]$BuildOnly, [string]$Append)
$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

# @pt Os instaladores nem sempre põem os programas no PATH.
# @en The installers do not always put the programs on the PATH.
function Find-Tool($name, $folder) {
    $found = Get-Command $name -ErrorAction SilentlyContinue
    if ($found) { return $found.Source }
    $path = Join-Path $env:ProgramFiles "$folder\$name.exe"
    if (Test-Path $path) { return $path }
    Write-Host "RatKernel: $name ?" -ForegroundColor Red
    exit 1
}

$clang = Find-Tool "clang" "LLVM\bin"
$lld = Find-Tool "ld.lld" "LLVM\bin"

# @pt Sem biblioteca, sem SSE (o kernel ainda não o ligou) e sem endereços móveis.
# @en No library, no SSE (the kernel has not turned it on) and no movable addresses.
$flags = @("--target=i386-unknown-none-elf", "-std=c17", "-Wall", "-Wextra", "-O2", "-march=i686", "-mno-sse", "-mno-mmx",
           "-ffreestanding", "-fno-stack-protector", "-fno-pic", "-fno-pie")

$objects = @()
foreach ($source in @("boot.S") + (Get-ChildItem *.c).Name) {
    $object = [IO.Path]::ChangeExtension($source, ".o")
    & $clang @flags -c $source -o $object
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
    $objects += $object
}
& $lld -m elf_i386 -T kernel.ld -z noexecstack -o ratkernel.elf @objects
if ($LASTEXITCODE) { exit $LASTEXITCODE }
Write-Host "ratkernel.elf"
if ($BuildOnly) { exit 0 }

$qemu = Find-Tool "qemu-system-i386" "qemu"
$extra = if ($Append) { @("-append", $Append) } else { @() }
& $qemu -kernel ratkernel.elf -serial stdio @extra
