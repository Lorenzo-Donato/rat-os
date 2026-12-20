# Repeat seeded battles inside one process and sample its memory on Windows.
param(
    [ValidateRange(0,100000)][int]$Seconds = 0,
    [ValidateRange(1,10000)][int]$Seeds = 20,
    [ValidateSet(12,32,64)][int]$Size = 32,
    [ValidateRange(1,1000000000)][int]$First = 1291,
    [ValidateRange(0,9)][int]$Rival = 7,
    [ValidateRange(1,10)][int]$Profiles = 8,
    [string]$BinaryPath = 'build/Release/balance.exe'
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if ($Rival -ge $Profiles) { throw 'Rival must be below Profiles' }
$binary = Join-Path $root $BinaryPath
if (!(Test-Path -LiteralPath $binary)) { throw 'cmake --build build --config Release --target balance' }
$dest = Join-Path $root ('build/soak-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $dest | Out-Null
$results = Join-Path $dest 'matches.csv'
$memory = Join-Path $dest 'memory.csv'
if ($Seconds -and $PSBoundParameters.ContainsKey('Seeds')) { throw 'Choose Seconds or Seeds' }
$mode = if ($Seconds) { 'soak' } else { 'csv' }
$amount = if ($Seconds) { $Seconds } else { $Seeds }
$clock = [Diagnostics.Stopwatch]::StartNew()
$p = Start-Process -FilePath $binary -WorkingDirectory $root -WindowStyle Hidden -PassThru `
    -ArgumentList "$mode 1 $Size 0 $amount tools/players $Profiles 2 $First 0 rival:$Rival" `
    -RedirectStandardOutput $results -RedirectStandardError (Join-Path $dest 'errors.txt')
while (!$p.WaitForExit(1000)) {
    $p.Refresh()
    if ($p.HasExited) { break }
    [pscustomobject]@{
        Seconds = [int]$clock.Elapsed.TotalSeconds
        PrivateBytes = $p.PrivateMemorySize64
        WorkingSet = $p.WorkingSet64
    } | Export-Csv -Path $memory -NoTypeInformation -Append
}
$p.WaitForExit()
if ($p.ExitCode -ne 0) { throw "Balance failed. See $dest" }
$elapsed = $clock.Elapsed.TotalSeconds
if ($elapsed -lt $Seconds) { throw "Ended early in $dest" }
$seen = [System.Collections.Generic.HashSet[string]]::new()
$lastSeed = $First
$unexpected = 0
[long]$turns = 0
Import-Csv -Path $results | ForEach-Object {
    $seed = [int]$_.seed
    $a = [int]$_.home
    $b = [int]$_.away
    if ($seed -lt $First -or $a -lt 0 -or $b -lt 0 -or $a -ge $Profiles -or $b -ge $Profiles -or
        ($a -ne $Rival -and $b -ne $Rival) -or [int]$_.turns -le 0 -or [int]$_.turns -gt [int]$_.limit -or
        !$seen.Add("$seed/$a/$b")) { throw "Invalid or repeated match in $dest" }
    $lastSeed = [math]::Max($lastSeed, $seed)
    $turns += [int]$_.turns
    if ($a -ne 0) { $unexpected += [int]$_.a_errors }
    if ($b -ne 0) { $unexpected += [int]$_.b_errors }
}
if ($Seconds) { $Seeds = $lastSeed - $First + 1 }
if ($seen.Count -ne (2 * $Profiles - 1) * $Seeds -or $lastSeed -ne $First + $Seeds - 1) { throw "Incomplete output in $dest" }
if ($unexpected) { throw "$unexpected script errors outside profile 0 in $dest" }
$samples = @(if (Test-Path -LiteralPath $memory) { Import-Csv -Path $memory })
[pscustomobject]@{
    Rival = $Rival
    Profiles = $Profiles
    First = $First
    Size = $Size
    Seeds = $Seeds
    Matches = $seen.Count
    Turns = $turns
    Seconds = $elapsed
    TurnsPerSecond = [math]::Round($turns / $elapsed, 2)
    Samples = $samples.Count
    PeakPrivateBytes = ($samples | Measure-Object PrivateBytes -Maximum).Maximum
    PeakWorkingSet = ($samples | Measure-Object WorkingSet -Maximum).Maximum
    PrivateDeltaBytes = $(if ($samples) { [long]$samples[-1].PrivateBytes - [long]$samples[0].PrivateBytes })
    Folder = $dest
}
