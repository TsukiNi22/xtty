<#
Edition:
##  24/12/2026 by Tsukini

File Name:
##  smoke_windows.ps1

File Description:
##  Test of the setup on a real Windows (CI): silent install, --version, --help, --doctor, an import from a path
##  with accents, the daemon, a window opening a shell in a ConPTY kept by the daemon, silent uninstall, nothing left
##  of it. A folder holding something else is refused, a file of the user in the folder outlives the uninstall
#>
[CmdletBinding()]
param([Parameter(Mandatory = $true)][string]$Setup)
$ErrorActionPreference = "Stop"

$folder = Join-Path $env:ProgramFiles "xtty"
$exe = Join-Path $folder "xtty.exe"
$menu = Join-Path $env:ProgramData "Microsoft\Windows\Start Menu\Programs\xtty"
$keys = "HKLM:\Software\Microsoft\Windows\CurrentVersion\Uninstall\xtty", "HKLM:\Software\xtty"
# No space in this path: it is written in a command of cmd.exe
$temp = if ($env:RUNNER_TEMP) { $env:RUNNER_TEMP } else { $env:TEMP }
$marker = Join-Path $temp "xtty-smoke-marker.txt"
# Folders of xtty moved to a path with accents and spaces: the runner is left as it was
$env:XTTY_HOME = Join-Path $temp "xtty éè smoke"

function InPath {
    $path = (Get-Item "HKLM:\SYSTEM\CurrentControlSet\Control\Session Manager\Environment").GetValue("Path", "", "DoNotExpandEnvironmentNames")
    return ($path -split ";") -contains $folder
}
function Run([string[]]$Arguments) {
    & $exe @Arguments
    if ($LASTEXITCODE -ne 0) { throw "xtty $Arguments failed ($LASTEXITCODE)" }
}
function Sessions {
    $text = & $exe sessions --json | Out-String
    if ($LASTEXITCODE -ne 0) { throw "xtty sessions failed ($LASTEXITCODE)" }
    return @($text | ConvertFrom-Json)
}

# A folder holding something else is refused, nothing is written there
$other = Join-Path $temp "xtty smoke occupied"
New-Item -ItemType Directory -Force $other | Out-Null
Set-Content -Path (Join-Path $other "keep.txt") -Value "not of xtty"
$refused = Start-Process -FilePath $Setup -ArgumentList "/S", "/D=$other" -Wait -PassThru
if ($refused.ExitCode -ne 2) { throw "an occupied folder was not refused ($($refused.ExitCode))" }
$content = @(Get-ChildItem -Force $other | ForEach-Object Name)
if (($content -join ",") -ne "keep.txt") { throw "the occupied folder was changed: $($content -join ', ')" }
if (InPath) { throw "a refused setup changed the PATH" }
Remove-Item -Recurse -Force $other

# The second run is an update over the first one
foreach ($run in "install", "update") {
    $install = Start-Process -FilePath $Setup -ArgumentList "/S" -Wait -PassThru
    if ($install.ExitCode -ne 0) { throw "the setup failed ($run, $($install.ExitCode))" }
}
if (-not (Test-Path $exe)) { throw "not installed: $exe" }
if (-not (InPath)) { throw "not in the PATH: $folder" }
Remove-Item -Force -ErrorAction SilentlyContinue $marker

try {
    Run "--version"
    Run "--help"
    Run "--doctor"

    # A fixture, never a real connection: an ssh configuration read from a path with accents
    New-Item -ItemType Directory -Force $env:XTTY_HOME | Out-Null
    $config = Join-Path $env:XTTY_HOME "ssh config éè"
    Set-Content -Path $config -Encoding utf8 -Value "Host fixture", "    HostName example.invalid", "    User nobody"
    Run "import", $config
    $hosts = & $exe host list | Out-String
    if ($hosts -notmatch "fixture") { throw "the imported host is not listed: $hosts" }

    Run "daemon", "start"
    Run "daemon", "status"
    if ((Sessions).Count -ne 0) { throw "a session exists before any was opened" }

    # The window opens a local shell: the daemon runs it in a ConPTY, the file proves that the command ran
    Run "host", "add", "smoke", "--local", "--persist", "--command", "echo xtty>$marker & ping -n 120 127.0.0.1"
    $window = Start-Process -FilePath $exe -ArgumentList "connect", "smoke", "--gui" -PassThru
    for ($i = 0; $i -lt 60 -and -not (Test-Path $marker); ++$i) { Start-Sleep -Milliseconds 500 }
    if (-not (Test-Path $marker)) { throw "no shell ran in the ConPTY: $marker missing" }
    Start-Sleep -Seconds 5
    if ($window.HasExited) { throw "the window closed by itself ($($window.ExitCode))" }
    $sessions = Sessions
    if ($sessions.Count -ne 1) { throw "one session expected with the window open, got $($sessions.Count)" }

    # The session outlives the window: what xtty is for
    Stop-Process -Id $window.Id -Force
    $window.WaitForExit()
    Start-Sleep -Seconds 2
    if ((Sessions).Count -ne 1) { throw "the session ended with its window" }
    Run "kill", $sessions[0].name
    Run "daemon", "stop"
    for ($i = 0; $i -lt 30; ++$i) {
        & $exe daemon status
        if ($LASTEXITCODE -ne 0) { break }
        Start-Sleep -Seconds 1
    }
    if ($LASTEXITCODE -ne 1) { throw "the daemon still runs ($LASTEXITCODE)" }
} finally {
    # A failed step must not leave a daemon holding the output of the job
    Get-Process -Name xtty -ErrorAction SilentlyContinue | Stop-Process -Force
}

# A file of the user in the folder of xtty: kept, with its folder, and nothing else
$kept = Join-Path $folder "keep.txt"
Set-Content -Path $kept -Value "not of xtty"
Start-Process -FilePath (Join-Path $folder "uninstall.exe") -ArgumentList "/S" -Wait
# The uninstaller runs from a copy of itself and returns at once: its last step is waited for
for ($i = 0; $i -lt 60 -and (Test-Path $keys[1]); ++$i) { Start-Sleep -Seconds 1 }
Start-Sleep -Seconds 2
$left = @(@($menu) + $keys | Where-Object { Test-Path $_ })
if ($left) { throw "left after the uninstall: $($left -join ', ')" }
if (-not (Test-Path $kept)) { throw "the uninstall removed a file which is not of xtty" }
$content = @(Get-ChildItem -Recurse -Force $folder | ForEach-Object Name)
if (($content -join ",") -ne "keep.txt") { throw "left in the folder after the uninstall: $($content -join ', ')" }
Remove-Item -Recurse -Force $folder
if (InPath) { throw "left in the PATH: $folder" }
Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $env:XTTY_HOME, $marker
Write-Host "setup ok: install, run, ConPTY session, uninstall"
exit 0 # else the step takes the code of the last program run (the stopped daemon: 1)
