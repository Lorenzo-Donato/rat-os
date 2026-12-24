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

function Build-Object($source) {
    $object = [IO.Path]::ChangeExtension($source, ".o")
    & $clang @flags -c $source -o $object
    if ($LASTEXITCODE) { exit $LASTEXITCODE }
    return $object
}

# @pt disk_* é o carregador, que mora no disco e não faz parte do kernel.
# @en disk_* is the loader, which lives on the disk and is not part of the kernel.
$objects = @()
foreach ($source in (Get-ChildItem *.S, *.c -Exclude disk_*).Name) { $objects += Build-Object $source }
& $lld -m elf_i386 -T kernel.ld -z noexecstack -o ratkernel.elf @objects
if ($LASTEXITCODE) { exit $LASTEXITCODE }
Write-Host "ratkernel.elf"

# @pt O carregador usa estas peças do kernel, e o kernel vai dentro da imagem.
# @en The loader uses these parts of the kernel, and the kernel goes in the image.
$objects = @("disk.o", "celula.o", "escreve.o", "spare.o", "support.o")
foreach ($part in "pedido", "carrega") { if (Test-Path "$part.c") { $objects += "$part.o" } }
foreach ($source in (Get-ChildItem disk_*.S, disk_*.c).Name) { $objects += Build-Object $source }
& $lld -m elf_i386 -T disk.ld -z noexecstack --oformat binary -o ratkernel.img @objects
if ($LASTEXITCODE) { exit $LASTEXITCODE }
Write-Host "ratkernel.img"
if ($BuildOnly) { exit 0 }

# @pt Com as suas duas peças do disco, a máquina inicia por ele. Sem elas, ou
# @pt com -Append, que só o QEMU sabe entregar, o QEMU carrega o kernel.
# @en With your two parts of the disk, the machine starts from it. Without them,
# @en or with -Append, which only QEMU can deliver, QEMU loads the kernel.
$qemu = Find-Tool "qemu-system-i386" "qemu"
$extra = @()
if ($Append -or -not ((Test-Path pedido.c) -and (Test-Path carrega.c))) { $extra += @("-kernel", "ratkernel.elf") }
if ($Append) { $extra += @("-append", $Append) }
& $qemu -drive "file=ratkernel.img,format=raw,if=ide" -serial stdio @extra
