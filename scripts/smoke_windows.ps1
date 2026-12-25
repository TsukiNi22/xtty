<#
Edition:
##  25/12/2026 by Tsukini

File Name:
##  smoke_windows.ps1

File Description:
##  What xtty itself does on a real Windows (CI), run by the windows-smoke step of x-packages on the installed
##  program (SMOKE_EXE): --doctor, an import from a path with accents, the daemon, a window opening a shell in a
##  ConPTY kept by the daemon. The install, the update and the uninstall are checked by the setup smoke of libx
#>
$ErrorActionPreference = "Stop"

$exe = $env:SMOKE_EXE
if (-not $exe -or -not (Test-Path $exe)) { throw "SMOKE_EXE is not the installed xtty.exe: $exe" }
# No space in this path: it is written in a command of cmd.exe
$temp = if ($env:RUNNER_TEMP) { $env:RUNNER_TEMP } else { $env:TEMP }
$marker = Join-Path $temp "xtty-smoke-marker.txt"
# Folders of xtty moved to a path with accents and spaces: the runner is left as it was
$env:XTTY_HOME = Join-Path $temp "xtty éè smoke"

function Run([string[]]$Arguments) {
    & $exe @Arguments
    if ($LASTEXITCODE -ne 0) { throw "xtty $Arguments failed ($LASTEXITCODE)" }
}
function Sessions {
    $text = & $exe sessions --json | Out-String
    if ($LASTEXITCODE -ne 0) { throw "xtty sessions failed ($LASTEXITCODE)" }
    return @($text | ConvertFrom-Json)
}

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

Remove-Item -Recurse -Force -ErrorAction SilentlyContinue $env:XTTY_HOME, $marker
Write-Host "smoke ok: doctor, import, daemon, ConPTY session"
exit 0 # else the step takes the code of the last program run (the stopped daemon: 1)
