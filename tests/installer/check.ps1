# Installs, pretends that Windows shuts down, reinstalls and uninstalls.
# Meant for the build server: it replaces an installed vcpilot.
param([Parameter(Mandatory)][string]$Setup)
$ErrorActionPreference = 'Stop'

$programs = "$env:LOCALAPPDATA\Programs\vcpilot"
$data = "$env:LOCALAPPDATA\vcpilot"
$run = 'HKCU:\Software\Microsoft\Windows\CurrentVersion\Run'

Add-Type -Namespace Win -Name Api -MemberDefinition @'
[DllImport("user32.dll", CharSet = CharSet.Unicode)]
public static extern IntPtr FindWindowW(string type, IntPtr title);
[DllImport("user32.dll")]
public static extern IntPtr SendMessageW(IntPtr window, uint message, IntPtr wide, IntPtr narrow);
'@

function Check($what, $passed) {
    if (-not $passed) { throw "FAILED: $what" }
    Write-Host "passed: $what"
}
function Wait-Until([scriptblock]$condition) {
    foreach ($i in 1..60) {
        if (& $condition) { return $true }
        Start-Sleep -Milliseconds 500
    }
    return $false
}
# Start-Process -Wait would also wait for the agent, which never ends.
function Install { (Start-Process $Setup /S -PassThru).WaitForExit() }
function Agent { Get-Process vcpilot-agent -ErrorAction SilentlyContinue }
function Window { [Win.Api]::FindWindowW('vcpilot-agent', [IntPtr]::Zero) }
function Log { Get-Content "$data\agent.log" -Raw -ErrorAction SilentlyContinue }

Install
Check 'the agent runs after installing' (Wait-Until { (Window) -ne [IntPtr]::Zero })
Check 'the agent starts at sign-in' ((Get-ItemProperty $run).vcpilot -eq "`"$programs\vcpilot-agent.exe`"")

$first = (Agent).Id
Install
Check 'installing again replaces the agent' (Wait-Until { (Window) -ne [IntPtr]::Zero -and (Agent).Id -ne $first })

$logoff = [IntPtr]::new(0x80000000L)
$yes = [IntPtr]::new(1)
[void][Win.Api]::SendMessageW((Window), 0x16, $yes, $logoff)
Check 'signing out does nothing' ((Log) -notmatch 'shutdown handled')
Check 'the agent agrees to a shutdown' ([Win.Api]::SendMessageW((Window), 0x11, [IntPtr]::Zero, [IntPtr]::Zero) -eq $yes)
[void][Win.Api]::SendMessageW((Window), 0x16, [IntPtr]::Zero, [IntPtr]::Zero)
Check 'a cancelled shutdown does nothing' ((Log) -notmatch 'shutdown handled')
[void][Win.Api]::SendMessageW((Window), 0x16, $yes, [IntPtr]::Zero)
Check 'a shutdown is handled' ((Log) -match 'shutdown handled')
Write-Host (Log)

Start-Process "$programs\uninstall.exe" /S
Check 'uninstalling removes the programs' (Wait-Until { -not (Test-Path $programs) })
Check 'uninstalling stops the agent' (-not (Agent))
Check 'uninstalling removes the saved data' (Wait-Until { -not (Test-Path $data) })
Check 'uninstalling removes the sign-in entry' (-not (Get-ItemProperty $run).vcpilot)
