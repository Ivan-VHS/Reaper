$ErrorActionPreference = "Stop"

$Root = Split-Path -Parent $PSScriptRoot
$Python = if ($env:PYTHON) { $env:PYTHON } else { "python" }
$VenvPath = if ($env:REAPER_VENV) { $env:REAPER_VENV } else { Join-Path $Root ".venv" }
$VenvPython = Join-Path $VenvPath "Scripts\python.exe"
$Reaper = Join-Path $VenvPath "Scripts\reaper.exe"

& $Python -m venv $VenvPath
if ($LASTEXITCODE -ne 0) { throw "Python virtual-environment creation failed" }

& $VenvPython -m pip install --upgrade pip setuptools
if ($LASTEXITCODE -ne 0) { throw "pip/setuptools bootstrap failed" }

& $VenvPython -m pip install --no-deps $Root
if ($LASTEXITCODE -ne 0) { throw "Reaper package installation failed" }

& $Reaper --version
if ($LASTEXITCODE -ne 0) { throw "Reaper CLI did not start" }

& $Reaper --check (Join-Path $Root "examples/flow.rpr")
if ($LASTEXITCODE -ne 0) { throw "Reaper source check failed" }

& $Reaper (Join-Path $Root "examples/flow.rpr")
if ($LASTEXITCODE -ne 0) { throw "Tree-walk smoke test failed" }

& $Reaper --engine vm (Join-Path $Root "examples/flow.rpr")
if ($LASTEXITCODE -ne 0) { throw "VM smoke test failed" }

Write-Host ""
Write-Host "Reaper Runtime is installed in: $VenvPath"
Write-Host "Activate it with: & '$VenvPath\Scripts\Activate.ps1'"
