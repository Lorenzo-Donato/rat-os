# Repeat seeded battles inside one process and sample its memory on Windows.
param(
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
$clock = [Diagnostics.Stopwatch]::StartNew()
$p = Start-Process -FilePath $binary -WorkingDirectory $root -WindowStyle Hidden -PassThru `
    -ArgumentList "csv 1 $Size 0 $Seeds tools/players $Profiles 2 $First 0 rival:$Rival" `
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
$matchesPlayed = Import-Csv -Path $results
$summary = $matchesPlayed | Measure-Object turns -Sum
if ($summary.Count -ne (2 * $Profiles - 1) * $Seeds) { throw "Incomplete output in $dest" }
$unexpected = 0
foreach ($game in $matchesPlayed) {
    if ([int]$game.home -ne 0) { $unexpected += [int]$game.a_errors }
    if ([int]$game.away -ne 0) { $unexpected += [int]$game.b_errors }
}
if ($unexpected) { throw "$unexpected script errors outside profile 0 in $dest" }
$samples = @(if (Test-Path -LiteralPath $memory) { Import-Csv -Path $memory })
$seconds = $clock.Elapsed.TotalSeconds
[pscustomobject]@{
    Rival = $Rival
    Profiles = $Profiles
    First = $First
    Size = $Size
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
