# OpenMagicKeyboardWin

## 想直接使用？下载 OpenMagic Lite

**[下载 Windows x64 压缩包 · Lite 0.1.0 预览版](https://github.com/hhkb-ai/OpenMagicKeyboardWin/releases/download/lite-v0.1.0-preview.1/OpenMagicLite-0.1.0-preview.1-win-x64.zip)**　[使用说明与兼容性](src/OpenMagicKeyboard.Lite/README.md)　[版本说明和 SHA-256](https://github.com/hhkb-ai/OpenMagicKeyboardWin/releases/tag/lite-v0.1.0-preview.1)

**[新手步骤与 AI 安装指南](src/OpenMagicKeyboard.Lite/INSTALL.zh-CN.md)** · 可以把这段话直接交给 AI

> 请按本仓库 OpenMagic Lite 的 INSTALL.zh-CN.md 帮我安装。检查设备与 USBPcap，下载并核验 Release 的 win-x64 ZIP，先用地球键 Fn+C、Fn+V 验收，再按我的授权决定是否自启。不要安装实验内核驱动。

苹果妙控键盘 A2450 的地球键可用作 Ctrl，顶排控制亮度和媒体。需要 [USBPcap](https://desowin.org/usbpcap/) 和管理员权限。USB 请直连，蓝牙目前只适配 Intel 8087:0032。启用蓝牙会在内存中处理适配器数据片段。请先阅读使用说明。

1. 完整解压，双击 **OpenMagicLite.exe** 试用，右下角托盘可暂停、重连或退出。
2. 试用正常后，先退出托盘，再双击 **Install.cmd** 设置登录自启。退出后可用 **Uninstall.cmd** 卸载。
3. 请下载上方 ZIP，GitHub 的 Source code 压缩包只供开发者使用。

Lite 是独立的用户态工具，无需安装下方实验内核驱动。请勿同时运行两个版本。

## Kernel driver research

OpenMagicKeyboardWin is an independent open-source Windows utility and driver research project for Apple Magic Keyboard.

The first target device is **Apple Magic Keyboard A2450**. The current core goal is **Fn ↔ Left Ctrl behavior** on Windows 10/11.

> **Current stage:** MVP-A Pre-VM hardening completed. The driver targets **USB mode only** (`VID_05AC&PID_029C`). The `.sys` is unsigned, not installed, not loaded, not production ready. Bluetooth support is a future goal (MVP-D).

## Goals

- Detect Apple Magic Keyboard A2450 on Windows (USB mode).
- Collect A2450 HID / Raw Input reports safely.
- Implement a clean-room Windows solution for Fn and Left Ctrl behavior.
- Support Fn-layer shortcuts such as Delete, Home, End, Page Up, and Page Down.
- Add a tray app for connection status, battery status, and configuration.
- Keep the project independent from proprietary commercial software.

**Note:** The current driver implementation targets USB mode only. Bluetooth support (MVP-D) is a separate future phase that requires additional HID report analysis.

## Non-goals

- This project does not crack, patch, bypass, or repackage any paid software.
- This project does not include proprietary drivers, icons, UI assets, license logic, or binaries from commercial software.
- Touch ID support is not planned for the first version.
- The first version focuses on A2450 only. Other models can be added later.

## Roadmap

### Phase 0 — Repository scaffold

- Project structure
- Documentation
- Clean-room policy
- A2450 HID logger scaffold
- Driver design notes

### Phase 1 — A2450 HID Logger

Build a Windows tool to collect non-textual key and HID data:

- Device path
- VID / PID
- Product string
- Manufacturer string
- Bluetooth / USB transport hint
- Raw Input key events
- Fn / Ctrl / F-row / arrow / Backspace test matrix

### Phase 2 — A2450 driver MVP

Build a minimal driver prototype:

- Target A2450 only
- Fn → Left Ctrl
- Left Ctrl → internal FnLayer
- FnLayer + Backspace / arrows / F-row mappings

### Phase 3 — Tray app

- Connection status
- Battery status
- Fn/Ctrl swap toggle
- F-row mode toggle
- Export diagnostics

## Safety and privacy

The logger must not record text content. It only records device metadata, virtual keys, scan codes, make/break state, and raw report bytes needed for driver development.

## Repository creation

If this folder is local, create the GitHub repository with:

```powershell
gh repo create hhkb-ai/OpenMagicKeyboardWin --public --source . --remote origin --push
```

Or manually create an empty repository named `OpenMagicKeyboardWin` under `hhkb-ai`, then run:

```powershell
git init
git add .
git commit -m "Initial clean-room project scaffold"
git branch -M main
git remote add origin https://github.com/hhkb-ai/OpenMagicKeyboardWin.git
git push -u origin main
```
