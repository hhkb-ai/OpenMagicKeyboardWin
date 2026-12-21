param([ValidateSet('Install','Remove','Check')][string]$Action='Install')
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
function Show-Result([string]$Message) {
    [void][Windows.Forms.MessageBox]::Show($Message,'OpenMagic Lite')
}
$taskName='OpenMagicLite-A2450'
$root=Join-Path ([Environment]::GetFolderPath([Environment+SpecialFolder]::ProgramFiles)) 'OpenMagicLite'
$target=Join-Path $root 'OpenMagicLite.exe'
$source=Join-Path $PSScriptRoot 'OpenMagicLite.exe'
$expected='@BINARY_HASH@'
function Confirm-Binary([string]$Path) {
    if ((Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash -ne $expected) {
        throw '文件校验失败或有其他版本。请使用原版安装包，勿覆盖其他程序。'
    }
}
try {
    if (-not [Environment]::Is64BitProcess) { throw '请在 Windows x64 上使用 64 位 Windows PowerShell。' }
    if ($Action -ne 'Remove') { Confirm-Binary $source }
    if ($Action -eq 'Check') { Write-Output 'Package integrity OK'; return }
    $user=[Security.Principal.WindowsIdentity]::GetCurrent()
    if (-not ([Security.Principal.WindowsPrincipal]$user).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
        $arguments='-NoProfile -File "' + $PSCommandPath + '" -Action ' + $Action
        $p=Start-Process -FilePath "$PSHOME\powershell.exe" -Verb RunAs -WorkingDirectory $env:SystemRoot -ArgumentList $arguments -Wait -PassThru
        exit $p.ExitCode
    }
    $prev=Get-ScheduledTask -TaskName $taskName -TaskPath '\' -ErrorAction SilentlyContinue
    if ($prev -and ($prev.Actions.Count -ne 1 -or $prev.Actions[0].Execute -ne $target -or $prev.Actions[0].Arguments -notin @('/usb','/both'))) {
        throw '已有同名任务。请用原版本的卸载工具处理，当前操作已取消。'
    }
    if (Test-Path -LiteralPath $root) {
        if ((Get-Item -LiteralPath $root -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw '不支持重定向目录。' }
        if ((Get-Acl -LiteralPath $root).GetOwner([Security.Principal.SecurityIdentifier]).Value -notin @('S-1-5-32-544','S-1-5-18')) { throw '目录所有者不符合要求。' }
    }
    if (Test-Path -LiteralPath $target) {
        if ((Get-Item -LiteralPath $target -Force).Attributes -band [IO.FileAttributes]::ReparsePoint) { throw '不支持重定向文件。' }
        Confirm-Binary $target
    }
    if (Get-Process -Name OpenMagicLite -ErrorAction SilentlyContinue) { throw '请先在任务栏托盘点 OpenMagic Lite，选择「退出本次运行」，再试一次。' }
    if ($Action -eq 'Remove') {
        if ([Windows.Forms.MessageBox]::Show("移除当前版本的登录任务和已安装的应用？USBPcap 不受影响。",'OpenMagic Lite','YesNo') -ne 'Yes') { return }
        if ($prev) { Unregister-ScheduledTask -TaskName $taskName -TaskPath '\' -Confirm:$false }
        if (Test-Path -LiteralPath $target) { Remove-Item -LiteralPath $target }
        Show-Result '已移除本版本登录任务和已安装的应用。'
        return
    }
    if (!(Get-CimInstance Win32_SystemDriver -Filter "Name='USBPcap'" | Where-Object State -eq 'Running')) {
        throw '需要运行中的 USBPcap。请从 https://desowin.org/usbpcap/ 获取并按说明安装、重启。'
    }
    $question=@"
请选择登录自启的连接模式。将为 $($user.Name) 安装，并以管理员权限运行。
程序使用 USBPcap 处理按键。蓝牙模式会读取适配器的数据片段，可能含其他设备流量。不保存或上传。

是 = USB 和蓝牙
否 = 仅 USB
取消 = 不安装
"@
    $answer=[Windows.Forms.MessageBox]::Show($question,'OpenMagic Lite','YesNoCancel','Information','Button2')
    if ($answer -eq 'Cancel') { return }
    $mode=if ($answer -eq 'Yes') {'/both'}else{'/usb'}
    if (!(Test-Path -LiteralPath $root)) { New-Item -ItemType Directory -Path $root | Out-Null }
    $newFile=!(Test-Path -LiteralPath $target)
    if ($newFile) { [IO.File]::Copy($source,$target,$false) }
    Confirm-Binary $target
    $act=New-ScheduledTaskAction -Execute $target -Argument $mode -WorkingDirectory $root
    $at=New-ScheduledTaskTrigger -AtLogOn -User $user.Name
    $settings=New-ScheduledTaskSettingsSet -AllowStartIfOnBatteries -DontStopIfGoingOnBatteries -StartWhenAvailable -ExecutionTimeLimit ([TimeSpan]::Zero) -MultipleInstances IgnoreNew
    $principal=New-ScheduledTaskPrincipal -UserId $user.Name -LogonType Interactive -RunLevel Highest
    $registered=$false
    try {
        Register-ScheduledTask -TaskName $taskName -TaskPath '\' -Action $act -Trigger $at -Settings $settings -Principal $principal -Description 'OpenMagic Lite A2450' -Force | Out-Null
        $registered=$true
        Start-ScheduledTask -TaskName $taskName -TaskPath '\'
        Start-Sleep -Seconds 3
        if (!(Get-Process -Name OpenMagicLite -ErrorAction SilentlyContinue | Where-Object Path -eq $target)) {throw '任务未启动。可先直接试用 EXE。'}
    } catch {
        if (!$prev -and $registered) { Unregister-ScheduledTask -TaskName $taskName -TaskPath '\' -Confirm:$false }
        if ($newFile -and !$prev) { Confirm-Binary $target; Remove-Item -LiteralPath $target }
        throw
    }
    Show-Result '已启动。请查看任务栏右下角的隐藏图标。请保留解压目录用于卸载。'
} catch { Show-Result $_.Exception.Message; exit 1 }
