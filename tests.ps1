param([string]$Game)
$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
$tool = Join-Path $PSScriptRoot 'dist\FreeFlight.exe'
function Test-FreeFlightExit([int]$Expected, [string[]]$Arguments) {
    $result = & $tool @Arguments 2>&1
    if ($LASTEXITCODE -ne $Expected) { throw "Unexpected exit $LASTEXITCODE for $Arguments. $result" }
    Write-Output "Pass  $Arguments"
}
Test-FreeFlightExit 1 @('--check', $tool)
Test-FreeFlightExit 1 @('--check', (Join-Path $PSScriptRoot 'build\missing.exe'))
Test-FreeFlightExit 1 @('--seconds', '0')
Test-FreeFlightExit 1 @('--seconds', '3601')
Test-FreeFlightExit 1 @('--seconds', '15s')
Test-FreeFlightExit 2 @('--unknown')
if (!$Game) {
    Write-Output 'CLI checks passed. Supply -Game with the path to AssettoCorsaEVO.exe for the game-specific checks.'
    return
}
Test-FreeFlightExit 0 @('--check', $Game)

# Resolve the three RIP-relative references independently from the installed PE.
# Verify the gate jumps past the clamp to the same point as the in-range branch.
$bytes = [IO.File]::ReadAllBytes($Game)
function Read-Int32At([int]$Offset) { [BitConverter]::ToInt32($bytes, $Offset) }
$pe = Read-Int32At 0x3c
$count = [BitConverter]::ToUInt16($bytes, $pe + 6)
$table = $pe + 24 + [BitConverter]::ToUInt16($bytes, $pe + 20)
function Get-EvoFileOffset([int]$Rva) {
    for ($i = 0; $i -lt $count; $i++) {
        $section = $table + 40 * $i
        $delta = $Rva - (Read-Int32At ($section + 12))
        if ($delta -ge 0 -and $delta -lt (Read-Int32At ($section + 16))) {
            return (Read-Int32At ($section + 20)) + $delta
        }
    }
    throw "No raw section for RVA $Rva"
}
function Test-EvoReference([int]$Next, [int]$Target, [int]$Trailing = 0) {
    $offset = Get-EvoFileOffset ($Next - 4 - $Trailing)
    if ($Next + (Read-Int32At $offset) -ne $Target) { throw "Unexpected camera reference at $offset" }
}
Test-EvoReference 0x1db603d 0x72241fc
Test-EvoReference 0x1db6045 0x6750e74
Test-EvoReference 0x1db604c 0x72241fb 1
Test-EvoReference 0x1db6052 0x1db613b
Test-EvoReference 0x1db605c 0x1db613b
Test-EvoReference 0x1dadb19 0x72241fb
if ([BitConverter]::ToSingle($bytes, (Get-EvoFileOffset 0x6750e74)) -ne 50) { throw 'Unexpected radius' }
Write-Output 'Pass  Camera references, skip branches, initialization and stock radius'
