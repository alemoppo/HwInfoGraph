$ErrorActionPreference='Stop'
$out=Join-Path $env:ProgramFiles 'HwInfoGraph'
$logs=Join-Path $PSScriptRoot 'logs'
$user=[Security.Principal.WindowsIdentity]::GetCurrent().Name
if($user -ne 'PC_INTEL\alemo'){throw 'Account inatteso'}
New-Item $out -ItemType Directory -Force | Out-Null
if((Get-Item $out).Attributes -band [IO.FileAttributes]::ReparsePoint){throw 'Percorso non valido'}
$exe=Join-Path $out 'AutoLog.exe'
Copy-Item "$PSScriptRoot\AutoLog.exe" $exe -Force
$act=New-ScheduledTaskAction -Execute $exe -Argument $logs -WorkingDirectory $out
$trigger=New-ScheduledTaskTrigger -AtLogOn -User $user
$principal=New-ScheduledTaskPrincipal -UserId $user -RunLevel Highest -LogonType Interactive
$settings=New-ScheduledTaskSettingsSet -ExecutionTimeLimit (New-TimeSpan -Minutes 5) -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -MultipleInstances IgnoreNew
$name='HwInfoGraph-AutoLog'
Register-ScheduledTask -TaskName $name -Action $act -Trigger $trigger -Settings $settings -Principal $principal -Force | Out-Null
Start-ScheduledTask -TaskName $name
