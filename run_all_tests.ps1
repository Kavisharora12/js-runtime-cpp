param(
    [switch]$Benchmark
)

$ErrorActionPreference = "Stop"
Set-Location $PSScriptRoot

if (-not (Test-Path "build\jsruntime.exe")) {
    & .\build.bat
    if ($LASTEXITCODE -ne 0) { exit 1 }
}

$exe = Resolve-Path "build\jsruntime.exe"
$passed = 0
$failed = 0
$failures = @()

function Run-Test {
    param(
        [string]$Name,
        [string]$ScriptPath,
        [string]$ExpectedPath
    )

    $actual = & $exe $ScriptPath 2>&1 | Out-String
    $actual = ($actual -replace "`r`n", "`n").TrimEnd("`n")

    if (-not (Test-Path $ExpectedPath)) {
        Write-Host "[MISSING EXPECTED] $Name" -ForegroundColor Yellow
        $script:failed++
        $script:failures += $Name
        return
    }

    $expected = ((Get-Content $ExpectedPath -Raw) -replace "`r`n", "`n").TrimEnd("`n")

    if ($actual -eq $expected) {
        Write-Host "[PASS] $Name" -ForegroundColor Green
        $script:passed++
    } else {
        Write-Host "[FAIL] $Name" -ForegroundColor Red
        Write-Host "  Expected:"
        $expected -split "`n" | ForEach-Object { Write-Host "    $_" }
        Write-Host "  Actual:"
        $actual -split "`n" | ForEach-Object { Write-Host "    $_" }
        $script:failed++
        $script:failures += $Name
    }
}

Write-Host "=== Official Test Cases ===" -ForegroundColor Cyan
1..5 | ForEach-Object {
    $n = "tc$_"
    Run-Test $n "tests\$n.js" "tests\expected\$n.txt"
}

Write-Host "`n=== Edge / Hidden-Style Tests ===" -ForegroundColor Cyan
Get-ChildItem "tests\edge\*.js" | Sort-Object Name | ForEach-Object {
    $name = $_.BaseName
    Run-Test $name $_.FullName "tests\expected\$name.txt"
}

if ($Benchmark) {
    Write-Host "`n=== Benchmark (tc1 x 1000) ===" -ForegroundColor Cyan
    $sw = [System.Diagnostics.Stopwatch]::StartNew()
    for ($i = 0; $i -lt 1000; $i++) {
        & $exe "tests\tc1.js" | Out-Null
    }
    $sw.Stop()
    Write-Host ("  {0} runs in {1} ms ({2:N2} ms/run)" -f 1000, $sw.ElapsedMilliseconds, ($sw.ElapsedMilliseconds / 1000.0))
}

Write-Host "`n=== Summary ===" -ForegroundColor Cyan
Write-Host "Passed: $passed"
Write-Host "Failed: $failed"

if ($failed -gt 0) {
    Write-Host "Failures: $($failures -join ', ')" -ForegroundColor Red
    exit 1
}

exit 0
