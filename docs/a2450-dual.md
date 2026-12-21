# A2450 双连接驱动实验版

**仅提供 MIT 源码。未签名，未在内核中加载，不能作为日常用驱动安装。** 本页描述本分支，早期 USB 路线图和旧测试记录保留作历史参考。

## 证据和实现

- USB 的 MI_01 / Col01 有历史实机抓包。蓝牙 Col01 的本机配对缓存中，HID 服务的报告描述符声明 ID 1、8 位修饰键、8 位保留区、6 个键位和最后 8 位扩展字段。厂商页 FF01 的用法 03 位于最后一字节的 bit 1。蓝牙实际按键和 Windows 返回的读取长度仍需验证。
- 模板与运行时均只匹配两个具体的 A2450 键盘集合。过滤器位于 kbdhid 下方，串行处理读取请求。只有读取成功、长度恰为 10 且 ID 为 1 时才转换。无抓包依赖，不记录按键，不读写网络。实例各自保存状态。
- Fn 变为左 Ctrl。原左 Ctrl 加退格为 Delete，加方向键为 Home、End、Page Up、Page Down，加顶排使用标准 F1–F12。按下 F 键时确定标准键或快捷键模式。
- 顶排 F1/F2 为亮度，F7–F12 为上一曲、播放暂停、下一曲、静音、音量减、音量加。由虚拟消费者控制设备发出。VHF 初始化失败时保留普通 F 键。外接显示器是否响应取决于系统。
- 单按 F3–F6 分别发出 Win+Tab、Win+S、Win+H、Win+N。F6 打开通知中心，需手动切换勿扰。没有引入 GPL 桌面程序或私有系统接口。与其他键同时按下时，系统快捷键可能回退为普通 F 键。

## 复现

使用 VS 2022 x64 Native Tools 终端及 WDK 10.0.26100.0，仓库根目录执行以下命令。原生测试使用测试目录的最小类型定义，直接编译驱动的 ReportTransform.c，不能模拟 WDF 或 VHF。

~~~bat
tests\native\run.cmd
msbuild driver\OpenMagicKeyboardA2450Filter\OpenMagicKeyboardA2450Filter.vcxproj /p:Configuration=Release /p:Platform=x64 /p:SignMode=Off
~~~

Debug 同样使用 x64。将模板复制为构建目录中的同名 .inf 后用 InfVerif /w 检查。不要上传二进制、个人抓包、私钥或证书。

## 发布前验收

1. 在可回滚的隔离 Windows 环境中准备独立输入设备，关闭其他映射工具。分别核实 USB 直通和蓝牙适配器直通，核查 kbdhid、过滤器、vhf 和集合 PDO 的实际顺序、虚拟设备枚举及卸载恢复。
2. 两种连接逐一验证 Fn 按下和释放、复制粘贴、双修饰键、顶排两种模式、退格和方向键。检查多键切换、长按、媒体键释放和 VHF 提交失败后的恢复。
3. 测试按住 Ctrl 或音量键时拔线、蓝牙重连、休眠唤醒、切换连接和并用其他键盘。任何卡键、漏键、蓝屏或其他设备受影响均阻止发布。
4. 完成 Driver Verifier 和签名流程后才考虑分发。参考 [Microsoft VHF](https://learn.microsoft.com/windows-hardware/drivers/hid/virtual-hid-framework--vhf-) 与 [驱动签名](https://learn.microsoft.com/windows-hardware/drivers/install/driver-signing)。
