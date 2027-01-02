param([string]$Exe, [string[]]$Extra = @())
$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot
$files = @('LICENSE','licenses/COPYING.MinGW-w64-runtime.txt','licenses/winpthreads-COPYING',
           'licenses/COPYING.RUNTIME','licenses/COPYING3') + $Extra
$parts = foreach ($file in $files) {
    $body = [IO.File]::ReadAllText((Join-Path $root $file))
    if (!$body.Trim()) { throw "Empty license: $file" }
    "-------- $file --------`n$body`n"
}
$text = $parts -join "`n"
if (!$Exe) {
    [IO.File]::WriteAllText("$root/build/notices.txt", $text)
    return
}
$path = (Resolve-Path $Exe).Path
$pe = & objdump -p $path
$dlls = $pe | Select-String 'DLL Name:\s*(\S+)'
if (!$dlls) { throw 'Missing imports' }
foreach ($match in $dlls) {
    $dll = $match.Matches[0].Groups[1].Value
    if ($dll -notmatch '^(advapi32|bcrypt|comctl32|comdlg32|dinput8|dwrite|gdi32|imm32|iphlpapi|kernel32|msvcrt|ole32|oleaut32|opengl32|powrprof|rpcrt4|setupapi|shell32|shlwapi|user32|usp10|version|winmm|ws2_32|ucrtbase|api-ms-win-crt-[a-z0-9-]+)\.dll$') { throw "Unexpected import: $dll" }
}
$p = New-Object Diagnostics.Process
$p.StartInfo.FileName = $path
$p.StartInfo.Arguments = '--licenses'
$p.StartInfo.UseShellExecute = $false
$p.StartInfo.RedirectStandardOutput = $true
$p.StartInfo.StandardOutputEncoding = [Text.Encoding]::UTF8
[void]$p.Start()
$actual = $p.StandardOutput.ReadToEnd()
$p.WaitForExit()
if ($p.ExitCode -or $actual -cne $text) { throw "Invalid notices: $Exe" }
Write-Host "Verified: $Exe"
