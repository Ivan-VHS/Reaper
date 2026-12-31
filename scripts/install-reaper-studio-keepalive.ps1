[CmdletBinding()]
param(
    [string]$RepoRoot = (Split-Path -Parent $PSScriptRoot)
)

$ErrorActionPreference = "Stop"
$TaskName = "Reaper Studio Keepalive"
$RepoRoot = (Resolve-Path -LiteralPath $RepoRoot).Path
$Venv = Join-Path $RepoRoot ".venv"
$Python = Join-Path $Venv "Scripts\python.exe"
$Pythonw = Join-Path $Venv "Scripts\pythonw.exe"
$StudioEntry = Join-Path $RepoRoot "reaper_desktop.py"
$Watchdog = Join-Path $PSScriptRoot "reaper-studio-watchdog.ps1"
$StateRoot = Join-Path $env:LOCALAPPDATA "Reaper"
$StopFile = Join-Path $StateRoot "stop-studio-watchdog"

if (-not (Get-Command py -ErrorAction SilentlyContinue)) {
    throw "Python 3.12 and the Windows py launcher are required."
}
if (-not (Test-Path -LiteralPath $StudioEntry -PathType Leaf)) {
    throw "Reaper desktop entry point was not found: $StudioEntry"
}

New-Item -ItemType Directory -Path $StateRoot -Force | Out-Null
Remove-Item -LiteralPath $StopFile -Force -ErrorAction SilentlyContinue

if (-not (Test-Path -LiteralPath $Python -PathType Leaf)) {
    & py -3.12 -m venv $Venv
    if ($LASTEXITCODE -ne 0) {
        throw "Python virtual-environment creation failed."
    }
}

& $Python -m pip install --disable-pip-version-check --upgrade pip setuptools
if ($LASTEXITCODE -ne 0) {
    throw "pip/setuptools bootstrap failed."
}

& $Python -m pip install --disable-pip-version-check --no-deps --editable $RepoRoot
if ($LASTEXITCODE -ne 0) {
    throw "Reaper package installation failed."
}

& $Python -m reaper --check (Join-Path $RepoRoot "examples\flow.rpr")
if ($LASTEXITCODE -ne 0) {
    throw "Reaper language runtime smoke check failed."
}

& $Python -c "from reaper.desktop import APP_TITLE; print(APP_TITLE)"
if ($LASTEXITCODE -ne 0 -or -not (Test-Path -LiteralPath $Pythonw -PathType Leaf)) {
    throw "Reaper Studio desktop package could not be loaded."
}

$Identity = [System.Security.Principal.WindowsIdentity]::GetCurrent().Name
$PowerShellExe = Join-Path $PSHOME "powershell.exe"
$ActionArguments = '-NoLogo -NoProfile -NonInteractive -WindowStyle Hidden -ExecutionPolicy Bypass -File "{0}" -RepoRoot "{1}"' -f $Watchdog, $RepoRoot

$ExistingTask = Get-ScheduledTask -TaskName $TaskName -ErrorAction SilentlyContinue
if ($ExistingTask) {
    Stop-ScheduledTask -TaskName $TaskName -ErrorAction SilentlyContinue
    Unregister-ScheduledTask -TaskName $TaskName -Confirm:$false
}

$Action = New-ScheduledTaskAction -Execute $PowerShellExe -Argument $ActionArguments -WorkingDirectory $RepoRoot
$Trigger = New-ScheduledTaskTrigger -AtLogOn -User $Identity
$Principal = New-ScheduledTaskPrincipal -UserId $Identity -LogonType Interactive -RunLevel Limited
$Settings = New-ScheduledTaskSettingsSet -MultipleInstances IgnoreNew -StartWhenAvailable -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -ExecutionTimeLimit ([TimeSpan]::Zero)

Register-ScheduledTask -TaskName $TaskName -Action $Action -Trigger $Trigger -Principal $Principal -Settings $Settings -Description "Keeps Reaper Studio open in the signed-in Windows desktop session." -Force | Out-Null
Start-ScheduledTask -TaskName $TaskName

Write-Host "Reaper Studio keepalive is installed for $Identity."
Write-Host "It starts at sign-in and relaunches Studio after an exit or crash."
Write-Host "Watchdog log: $(Join-Path $StateRoot 'logs\studio-watchdog.log')"
Write-Host "Remove it with: .\scripts\remove-reaper-studio-keepalive.ps1"
