# Ditto 快捷键增强版 · Windows x64

这是 [moriro/Ditto](https://github.com/moriro/Ditto/tree/codex/shortcut-workflow) 的非官方分支，基于上游 `a80fd35`。[下载 3.25.113.4 安装版和便携版](https://github.com/moriro/Ditto/actions/runs/49637515098/artifacts/16925268017)（GitHub Actions 临时制品，需要登录）。[查看同一制品的复测结果](https://github.com/moriro/Ditto/actions/runs/49638935520)。本分支的程序和安装包未签名。下方原版介绍中的下载、签名信息仅适用于上游。

- **便携版**。将 `DittoPortable_moriro_x64_*.zip` 完整解压到可写目录，打开 `Ditto\Ditto.exe`。保留同目录下的 `portable` 文件。设置会写入 `Ditto.Settings`。
- **安装版**。运行 `DittoSetup_moriro_x64_*.exe`。沿用原版安装目录和配置。已有 Ditto 时，建议先备份数据库和设置，再退出旧版本。

### 设置快捷键

在“选项 → 键盘快捷键”里设置全局唤出和粘贴键。新组合重复或 Windows 拒绝注册时会提示冲突并回退本页的快捷键。

在“选项 → 快速粘贴按键”里编辑窗口内命令。

1. 按 **Ctrl+F** 搜索命令或组合键，如 `查看完整说明` 或 `Ctrl+1`。搜索框内按 **Esc** 清空，按 **↓** 或 **Enter** 进入列表。
2. 选择已有绑定进行替换，或点击“添加”保留原绑定。录制框内的 **Enter** 和 **Esc** 会作为快捷键录入。
3. 若要设置连续按键，勾选“启用第二组按键”，分别录入两组。例如先按 F9，再按 F10。可在任一步选择鼠标点击。
4. 点击“分配”，再点“确定”保存。重复绑定会显示占用命令。若要改绑，请先移除原命令上的组合。
5. “重置所选命令”只恢复当前命令。“重置全部”经确认后恢复所有快速粘贴命令，包括筛选结果之外的命令，并清除脚本快捷键。

### 构建与验证

[工作流](.github/workflows/packages.yml) 在 Windows Server 2022 上用 MSBuild、v143、MFC 和 Inno Setup 6 构建。测试会在临时目录静默安装、比对两版文件、卸载，再用全新的中文便携配置操作快捷键页。测试只应在一次性 GitHub 托管环境中运行。

---

## 上游项目介绍

# [Ditto - Clipboard Manager](https://github.com/sabrogden/Ditto/releases/download/3.25.113.0/DittoSetup_3_25_113_0.exe)

![GitHub Downloads (all assets, latest release)](https://img.shields.io/github/downloads/sabrogden/Ditto/latest/total) ![GitHub commits since latest release](https://img.shields.io/github/commits-since/sabrogden/Ditto/latest) ![GitHub contributors](https://img.shields.io/github/contributors/sabrogden/Ditto)



[Help/Wiki](https://github.com/sabrogden/Ditto/wiki)&nbsp; &nbsp; &nbsp; &nbsp; &nbsp;&nbsp; &nbsp; &nbsp; &nbsp; &nbsp;[Forums](https://github.com/sabrogden/Ditto/issues)&nbsp; &nbsp; &nbsp; &nbsp; &nbsp;&nbsp; &nbsp; &nbsp; &nbsp; &nbsp;[Donate](https://www.paypal.com/donate/?item_name=Donation+to+Ditto&cmd=_donations&business=sabrogden%40gmail.com&Z3JncnB0=)&nbsp; &nbsp; &nbsp; &nbsp; &nbsp;&nbsp; &nbsp; &nbsp; &nbsp; &nbsp;[Beta](https://ditto-cp.sourceforge.io/beta/)&nbsp; &nbsp; &nbsp; &nbsp; &nbsp;&nbsp; &nbsp; &nbsp; &nbsp; &nbsp;[Source](https://github.com/sabrogden/Ditto)&nbsp; &nbsp; &nbsp; &nbsp; &nbsp;&nbsp; &nbsp; &nbsp; &nbsp; &nbsp;[History](https://github.com/sabrogden/Ditto/releases)

Ditto is an extension to the standard windows clipboard. It saves each item placed on the clipboard allowing you access to any of those items at a later time. Ditto allows you to save any type of information that can be put on the clipboard, text, images, html, custom formats.


1. [Installer](https://github.com/sabrogden/Ditto/releases/download/3.25.113.0/DittoSetup_3_25_113_0.exe)
2. [Portable](https://github.com/sabrogden/Ditto/releases/download/3.25.113.0/DittoPortable_3_25_113_0.zip)
3. [Chocolatey](https://chocolatey.org/packages/ditto/3.23.124.0) choco install ditto
4. [Chocolatey Portable](https://chocolatey.org/packages/ditto.portable/3.23.124.0) choco install ditto.portable
5. [Winget](https://winget.run/pkg/Ditto/Ditto) winget install -e --id Ditto.Ditto
6. [Windows Store App](https://www.microsoft.com/en-us/store/p/ditto-cp/9nblggh3zbjq)  


## Basic Usage

1. Run Ditto
2. Copy things to the clipboard, e.g. using Ctrl-C with text selected in a text editor.
3. Open Ditto by clicking its icon in the system tray or by pressing its Hot Key which defaults to Ctrl + ` – i.e. hold down Ctrl and press the back-quote (tilde ~) key.
4. Double click or press enter on the item to paste it to the previous window.

## Local First
- No login
- No cloud
- No telemetry

## Windows Code-Signing Policy
Free code signing on Windows binaries provided by SignPath.io, certificate by SignPath Foundation.
<br>
<br>

<img src="ditto.gif">

