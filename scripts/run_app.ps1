[CmdletBinding()]
param(
    [string]$BuildDir,
    [switch]$WithFakeTelemetry,
    [switch]$SmokeTest,
    [switch]$Wait,
    [int]$StartupTimeoutSec = 5
)

Set-StrictMode -Version Latest
$ErrorActionPreference = "Stop"

function Resolve-AppPath {
    param(
        [string]$RepoRoot,
        [string]$RequestedBuildDir
    )

    if ($RequestedBuildDir) {
        $candidateExe = Join-Path $RequestedBuildDir "appuntitled.exe"
        if (Test-Path $candidateExe) {
            return (Resolve-Path $candidateExe).Path
        }

        throw "appuntitled.exe was not found in the requested build directory: $RequestedBuildDir"
    }

    $preferredExe = Join-Path $RepoRoot "build\check-build\appuntitled.exe"
    if (Test-Path $preferredExe) {
        return (Resolve-Path $preferredExe).Path
    }

    $allExecutables = Get-ChildItem -Path (Join-Path $RepoRoot "build") -Recurse -Filter "appuntitled.exe" -File |
        Sort-Object LastWriteTime -Descending

    if ($allExecutables.Count -gt 0) {
        return $allExecutables[0].FullName
    }

    throw "appuntitled.exe was not found under the build directory. Build the project first."
}

function Start-FakeTelemetrySender {
    param([string]$RepoRoot)

    $pythonCommand = Get-Command python -ErrorAction SilentlyContinue
    if (-not $pythonCommand) {
        throw "Python is required to run fake_telemetry_sender.py, but 'python' was not found in PATH."
    }

    $senderScript = Join-Path $RepoRoot "scripts\fake_telemetry_sender.py"
    if (-not (Test-Path $senderScript)) {
        throw "Fake telemetry sender script was not found: $senderScript"
    }

    return Start-Process -FilePath $pythonCommand.Source `
        -ArgumentList $senderScript `
        -WorkingDirectory $RepoRoot `
        -PassThru
}

$repoRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$appPath = Resolve-AppPath -RepoRoot $repoRoot -RequestedBuildDir $BuildDir
$appWorkingDir = Split-Path -Path $appPath -Parent

$appProcess = $null
$senderProcess = $null

try {
    if ($WithFakeTelemetry) {
        $senderProcess = Start-FakeTelemetrySender -RepoRoot $repoRoot
        Write-Host "Started fake telemetry sender (PID $($senderProcess.Id))."
    }

    $appProcess = Start-Process -FilePath $appPath `
        -WorkingDirectory $appWorkingDir `
        -PassThru

    Write-Host "Started app: $appPath"
    Write-Host "App PID: $($appProcess.Id)"

    if ($SmokeTest) {
        Start-Sleep -Seconds $StartupTimeoutSec
        $appProcess.Refresh()

        if ($appProcess.HasExited) {
            throw "Smoke test failed: the app exited early with code $($appProcess.ExitCode)."
        }

        Write-Host "Smoke test passed: the app stayed alive for $StartupTimeoutSec second(s)."
        Stop-Process -Id $appProcess.Id -Force
        $appProcess.WaitForExit()
        $appProcess = $null

        if ($senderProcess) {
            Stop-Process -Id $senderProcess.Id -Force
            $senderProcess.WaitForExit()
            $senderProcess = $null
        }

        exit 0
    }

    if ($Wait) {
        $appProcess.WaitForExit()
        exit $appProcess.ExitCode
    }
}
finally {
    if ($senderProcess -and -not $senderProcess.HasExited) {
        Stop-Process -Id $senderProcess.Id -Force
        $senderProcess.WaitForExit()
    }
}
