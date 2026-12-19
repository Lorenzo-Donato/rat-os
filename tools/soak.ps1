# Repeat seeded battles inside one process and sample its memory on Windows.
param(
    [ValidateRange(1,10000)][int]$Seeds = 20,
    [ValidateSet(12,32,64)][int]$Size = 32,
    [ValidateRange(1,1000000000)][int]$First = 1291
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$binary = Join-Path $root 'build/Release/balance.exe'
if (!(Test-Path -LiteralPath $binary)) { throw 'cmake --build build --config Release --target balance' }
$dest = Join-Path $root ('build/soak-' + [guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $dest | Out-Null
$results = Join-Path $dest 'matches.csv'
$memory = Join-Path $dest 'memory.csv'
$clock = [Diagnostics.Stopwatch]::StartNew()
$p = Start-Process -FilePath $binary -WorkingDirectory $root -WindowStyle Hidden -PassThru `
    -ArgumentList "csv 1 $Size 0 $Seeds tools/players 8 2 $First 0 rival:7" `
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
$summary = Import-Csv -Path $results | Measure-Object turns -Sum
if ($summary.Count -ne 15 * $Seeds) { throw "Incomplete output in $dest" }
$samples = @(if (Test-Path -LiteralPath $memory) { Import-Csv -Path $memory })
$seconds = $clock.Elapsed.TotalSeconds
[pscustomobject]@{
    Matches = $summary.Count
    Turns = $summary.Sum
    Seconds = $seconds
    TurnsPerSecond = [math]::Round($summary.Sum / $seconds, 2)
    Samples = $samples.Count
    PeakPrivateBytes = ($samples | Measure-Object PrivateBytes -Maximum).Maximum
    PeakWorkingSet = ($samples | Measure-Object WorkingSet -Maximum).Maximum
    PrivateDeltaBytes = if ($samples) { [long]$samples[-1].PrivateBytes - [long]$samples[0].PrivateBytes }
    Folder = $dest
}
