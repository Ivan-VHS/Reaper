[CmdletBinding()]
param(
    [Parameter(Mandatory = $true)]
    [string]$RepoRoot
)

$ErrorActionPreference = "Stop"
$RepoRoot = (Resolve-Path -LiteralPath $RepoRoot).Path
$Pythonw = Join-Path $RepoRoot ".venv\Scripts\pythonw.exe"
$StudioEntry = Join-Path $RepoRoot "reaper_desktop.py"
$StateRoot = Join-Path $env:LOCALAPPDATA "Reaper"
$StopFile = Join-Path $StateRoot "stop-studio-watchdog"
$LogRoot = Join-Path $StateRoot "logs"
$LogFile = Join-Path $LogRoot "studio-watchdog.log"

New-Item -ItemType Directory -Path $LogRoot -Force | Out-Null

function Write-WatchdogLog {
    param([string]$Message)
    $line = "{0:O} {1}" -f [DateTimeOffset]::Now, $Message
    Add-Content -LiteralPath $LogFile -Value $line -Encoding UTF8
}

if (-not (Test-Path -LiteralPath $Pythonw -PathType Leaf)) {
    Write-WatchdogLog "pythonw.exe is missing; install the runtime again."
    exit 2
}
if (-not (Test-Path -LiteralPath $StudioEntry -PathType Leaf)) {
    Write-WatchdogLog "reaper_desktop.py is missing; refusing to start."
    exit 2
}

Write-WatchdogLog "Reaper Studio watchdog started for $RepoRoot."

while (-not (Test-Path -LiteralPath $StopFile)) {
    $StudioProcess = $null

    try {
        $Existing = $null
        try {
            $Existing = Get-CimInstance Win32_Process -Filter "Name = 'pythonw.exe'" |
                Where-Object {
                    $_.CommandLine -and
                    $_.CommandLine.IndexOf($StudioEntry, [StringComparison]::OrdinalIgnoreCase) -ge 0
                } |
                Select-Object -First 1
        }
        catch {
            Write-WatchdogLog "Could not inspect existing Python processes: $($_.Exception.Message)"
        }

        if ($Existing) {
            $StudioProcess = Get-Process -Id $Existing.ProcessId -ErrorAction SilentlyContinue
        }

        if (-not $StudioProcess) {
            $StudioProcess = Start-Process -FilePath $Pythonw -ArgumentList ('"{0}"' -f $StudioEntry) -WorkingDirectory $RepoRoot -PassThru
            Write-WatchdogLog "Started Reaper Studio (PID $($StudioProcess.Id))."
        }
        else {
            Write-WatchdogLog "Attached to existing Reaper Studio (PID $($StudioProcess.Id))."
        }

        while (-not $StudioProcess.HasExited -and -not (Test-Path -LiteralPath $StopFile)) {
            Start-Sleep -Seconds 3
            $StudioProcess.Refresh()
        }

        if (Test-Path -LiteralPath $StopFile) {
            break
        }

        $ExitCode = "unknown"
        try {
            $ExitCode = $StudioProcess.ExitCode
        }
        catch {
            # The process may have exited between Refresh and the status read.
        }
        Write-WatchdogLog "Reaper Studio exited (code $ExitCode); restarting in 5 seconds."
    }
    catch {
        Write-WatchdogLog "Launch or supervision failed: $($_.Exception.Message)"
    }

    if (-not (Test-Path -LiteralPath $StopFile)) {
        Start-Sleep -Seconds 5
    }
}

Write-WatchdogLog "Reaper Studio watchdog stopped."
