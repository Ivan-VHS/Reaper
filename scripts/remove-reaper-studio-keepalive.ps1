[CmdletBinding()]
param()

$ErrorActionPreference = "Stop"
$TaskName = "Reaper Studio Keepalive"
$StateRoot = Join-Path $env:LOCALAPPDATA "Reaper"
$StopFile = Join-Path $StateRoot "stop-studio-watchdog"

New-Item -ItemType Directory -Path $StateRoot -Force | Out-Null
New-Item -ItemType File -Path $StopFile -Force | Out-Null

$Task = Get-ScheduledTask -TaskName $TaskName -ErrorAction SilentlyContinue
if ($Task) {
    Stop-ScheduledTask -TaskName $TaskName -ErrorAction SilentlyContinue
    Unregister-ScheduledTask -TaskName $TaskName -Confirm:$false
}

Write-Host "Reaper Studio keepalive has been removed."
Write-Host "The current Studio window is left open; it will not be restarted."
