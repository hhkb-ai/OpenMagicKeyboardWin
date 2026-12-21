# OpenMagic Lite · 给用户和 AI 的安装说明

本页适用于 **0.1.0 Preview 1**，Windows x64，Apple Magic Keyboard A2450。OpenMagic Lite 是托盘软件。不要把仓库中实验性的 .sys 驱动、旧版抓包程序或 GitHub 的 Source code 当成安装包。

## 我自己安装

1. **准备**　先插 USB 数据线，尽量直连电脑。需要安装并运行 [USBPcap](https://desowin.org/usbpcap/)。已安装的不用重复装。没有这个组件时，按官方说明安装并重启，再继续。无需安装开发工具。
2. **下载**　打开 [GitHub 版本页](https://github.com/hhkb-ai/OpenMagicKeyboardWin/releases/tag/lite-v0.1.0-preview.1)，在 Assets 选择 [OpenMagicLite-0.1.0-preview.1-win-x64.zip](https://github.com/hhkb-ai/OpenMagicKeyboardWin/releases/download/lite-v0.1.0-preview.1/OpenMagicLite-0.1.0-preview.1-win-x64.zip)，右键选择“全部解压”。程序尚未商业签名。请核实来源与校验值，遵守电脑安全策略。
3. **先试用**　双击解压出的 `OpenMagicLite.exe`，确认管理员提示。选“否”只用 USB，选“是”允许 USB 和蓝牙，选“取消”退出。它没有常驻大窗口，点任务栏右下角的上箭头，找到“妙控键盘”托盘图标。
4. **试地球键**　打开记事本，用英文输入 abc，按住左下角 🌐，依次按 A、C，松开地球键。按一下右方向键，再按 🌐+V，应看到 abcabc。松开地球键后按 V，应能输入普通 v。这会把剪贴板替换为测试文本。
5. **需要自启时**　从托盘选择“退出本次运行”，双击 `Install.cmd`，选择连接模式。设置成功后无需手动启动。安装按当前管理员账户生效，使用电池时也运行。保留解压目录以便卸载。
6. **需要停用时**　临时停用可点托盘“暂停映射”。彻底移除需先退出托盘，再运行同一版本的 `Uninstall.cmd`。USBPcap 单独保留。升级前先使用旧包卸载旧版本。

**蓝牙限制**　此版只适配 Intel 8087:0032 内置 USB 蓝牙控制器和一把可识别的经典蓝牙键盘。先在 Windows 中配对，拔线等待连接，必要时关开键盘或点托盘“重新连接”。蓝牙耳机可以一起测试。其他控制器、多个蓝牙键盘、外接扩展坞不保证能用。

**权限和数据**　管理员权限用于 USBPcap。它在内存中读取 USB 数据；蓝牙模式可能包含耳机等其他设备的数据片段。每包含头部最多 48 字节，不保存按键或上传数据。有键盘钩子和模拟右 Ctrl，时间匹配可能误判。若异常，松开地球键，退出托盘，按下再松开右 Ctrl。不要同时运行其他同类映射程序。不要为此关闭安全启动、驱动签名验证或防病毒保护。

## 复制给 AI 的一句话

> 请按 hhkb-ai/OpenMagicKeyboardWin 的 OpenMagic Lite 0.1.0 Preview 1 安装说明操作。先只读核对键盘 A2450、Windows x64、USBPcap 和蓝牙型号，检查是否已有正常运行的版本。下载并校验官方 Release 中的 win-x64 ZIP，完整解压，不碰实验内核驱动。先用真实地球键测试 Fn+C、Fn+V、普通 v 和另一把键盘的 Ctrl+V。根据我的授权决定是否启用蓝牙和登录自启。不要读取私人剪贴板或上传抓包。告诉我实际测到了什么、哪些没测、怎样退出和卸载。

## AI 安装和验收流程

### 1. 只读检查

以普通权限运行以下 PowerShell。只输出匹配结果和状态，不保存或发送完整设备实例 ID、用户 SID 或蓝牙地址。若键盘由虚拟机独占，应先让用户确认归还主机。

~~~powershell
[Environment]::Is64BitOperatingSystem
(Get-CimInstance Win32_Processor | Select-Object -First 1).Architecture  # x64 = 9
$devices = Get-PnpDevice -PresentOnly
[pscustomobject]@{
  USB = [bool]($devices | Where-Object InstanceId -like 'HID\VID_05AC&PID_029C&MI_01&COL01\*')
  BluetoothKeyboard = [bool]($devices | Where-Object InstanceId -like 'HID\{00001124-0000-1000-8000-00805F9B34FB}_VID&0001004C_PID&029C&COL01\*')
  IntelAdapter = [bool]($devices | Where-Object InstanceId -like 'USB\VID_8087&PID_0032\*')
}
Get-CimInstance Win32_SystemDriver -Filter "Name='USBPcap'" | Select-Object Name,State
Get-Process OpenMagicLite,MagicAuto,MagicKeyboard,A2450 -ErrorAction SilentlyContinue |
  Select-Object ProcessName,Id
Get-ScheduledTask -TaskName OpenMagicLite-A2450 -ErrorAction SilentlyContinue |
  Select-Object TaskName,State
~~~

如果已有可用版本，先告诉用户，不替用户卸载。驱动依赖缺失、USB 不匹配、其他程序占用或策略限制时，报告具体原因。别为尝试解决问题直接开启测试签名模式、导入未知证书、抢占蓝牙适配器或清除配对。

### 2. 只下载、验证和解压

以下命令在当前目录新建独立文件夹，不安装、不提权、不启动程序。核对版本页中的 SHA-256。校验值用于识别文件是否一致，不能代替发布者代码签名。

~~~powershell
$ErrorActionPreference = 'Stop'
$folder = New-Item -ItemType Directory -Path (Join-Path (Get-Location) ('OpenMagic-' + [guid]::NewGuid().ToString('N')))
$zip = Join-Path $folder.FullName 'OpenMagicLite.zip'
Invoke-WebRequest -UseBasicParsing -Uri 'https://github.com/hhkb-ai/OpenMagicKeyboardWin/releases/download/lite-v0.1.0-preview.1/OpenMagicLite-0.1.0-preview.1-win-x64.zip' -OutFile $zip
if ((Get-FileHash $zip -Algorithm SHA256).Hash -ne '9F34E5CEDAFC4EB6E31C9A5764AF44473757752D3907E70EE170C452EAAEB6EE') { throw 'ZIP hash mismatch' }
Expand-Archive -LiteralPath $zip -DestinationPath $folder.FullName
$app = Join-Path $folder.FullName 'OpenMagicLite'
if ((Get-FileHash (Join-Path $app 'OpenMagicLite.exe') -Algorithm SHA256).Hash -ne '3DC4D823823C47CEA42FCBCC574C789CF9EFAE9CE96A8E75BDAF8E997E8EB30E') { throw 'EXE hash mismatch' }
Get-ChildItem -LiteralPath $app | Select-Object Name,Length
~~~

### 3. 试用和自动启动

按用户授权进行。若只要 USB，就选“否”。蓝牙模式会读取适配器上的数据片段，需要事先告知。管理员提示由用户确认。若脚本策略阻止安装，保留可用的手动试用方式，不修改执行策略。安装目录是 `C:\Program Files\OpenMagicLite`（系统盘路径以实际值为准）。登录任务为 `OpenMagicLite-A2450`。自启安装后核对任务指向该目录的 EXE，启动参数应为 `/usb` 或 `/both`，并且只有一个进程。

### 4. 分项验收

| 场景 | 怎样判断 |
|---|---|
| 地球键 | 按上文使用 🌐+C、🌐+V。普通 Control+C 只验证系统 Ctrl，不计入 Fn 成功。 |
| 另一把键盘 | 妙控键盘保持连接且松开 Fn，另一把键盘 Ctrl+V 后单按 v，均正常。 |
| 媒体与标准 F 键 | 直接按 F11、F12 应先降后升。原左 Control 加顶排，松开 Control 才发送标准 F 键。F1/F2 只控制兼容的内置屏，F6 打开通知中心。 |
| 蓝牙与耳机 | 在耳机播放时拔线，确认键盘实际在蓝牙模式，再试地球键和音量。区分“显示已配对”和“实际播放不中断”。 |
| 登录与恢复 | 计划任务显示 Running 不等于已通过重启测试。未经同意不重启用户电脑。下次登录及睡眠恢复后分别复验。 |

最终交付说明要标记实测、用户反馈、未测项及退出方式。不打印用户键入的内容、剪贴板或私有设备信息。
