<p align="center">
  <img src="assets/app.png" width="96" alt="LitterPlayer 落日播放图标">
</p>

<h1 align="center">LitterPlayer</h1>

<p align="center">一款为 Windows 设计的本地视频播放器。接着看昨天的课程，也可以逐帧检查刚录好的视频。</p>

<p align="center">
  <a href="https://github.com/CYNIC-CREEP/LitterPlayer/releases/download/v0.1.0/LitterPlayer-V0.1.0-Windows-x64-Setup.exe"><strong>下载安装版</strong></a> ·
  <a href="https://github.com/CYNIC-CREEP/LitterPlayer/releases/download/v0.1.0/LitterPlayer-V0.1.0-Windows-x64.zip">免安装版</a> ·
  <a href="https://github.com/CYNIC-CREEP/LitterPlayer/releases/tag/v0.1.0">V0.1.0 发布页</a> ·
  <a href="docs/BUILD.md">从源码构建</a>
</p>

![LitterPlayer 播放窗口，内置示例短片《落日航线》](docs/release-player.png)

## 从一个视频开始

把视频拖进窗口，或按 **Ctrl + O** 打开。单击画面，标题栏和控制栏会一起收起，窗口留在原位。再点一次，按钮重新出现。按空格暂停，按 **F** 或 **F11** 全屏。

- **接着看课。** 打开「第 2 讲」后，播放器会按文件名的自然顺序列出同一目录的视频。按 Ctrl + L 可以直接选集。开启续播后，重新启动会回到上次未看完的位置。
- **逐帧检查录屏。** 用英文逗号、句号向前或向后查看一帧，按 S 把当前画面保存到系统图片目录下的 `LitterPlayer` 文件夹。
- **边看边操作。** 点击右上角的图钉置顶窗口。倍速、音量和进度都在底栏，字幕和音轨在「更多」菜单里。

<table>
  <tr>
    <td width="42%"><img src="docs/release-menu.png" alt="更多菜单"></td>
    <td><img src="docs/release-settings.png" alt="续播、连播、循环及控制栏设置"></td>
  </tr>
</table>

## 选择安装方式

| Windows x64 | 使用方式 |
| --- | --- |
| [安装版 EXE](https://github.com/CYNIC-CREEP/LitterPlayer/releases/download/v0.1.0/LitterPlayer-V0.1.0-Windows-x64-Setup.exe) | 安装到当前用户目录，登记到 Windows「打开方式」。可覆盖更新旧版本。 |
| [免安装 ZIP](https://github.com/CYNIC-CREEP/LitterPlayer/releases/download/v0.1.0/LitterPlayer-V0.1.0-Windows-x64.zip) | 完整解压，运行目录中的 `LitterPlayer.exe`。无需注册文件关联。 |

首版尚未进行代码签名。[发布页](https://github.com/CYNIC-CREEP/LitterPlayer/releases/tag/v0.1.0)提供 SHA-256 校验值。两种版本共用本机设置和最近播放记录，卸载会保留它们。

默认播放器由你决定。安装后，进入 **更多 → 设置 → 关于 → 默认播放器**，在 Windows 设置中选择希望关联的格式。

## 视频格式

播放器识别 [36 种视频扩展名](src/formats.txt)，包括 MP4、MKV、MOV、AVI、WebM、M4V、FLV、WMV、TS 和 MXF。实际能否播放还取决于文件内的编码、加密方式和文件完整性。

## 常用操作

| 操作 | 快捷键 | 操作 | 快捷键 |
| --- | --- | --- | --- |
| 打开视频 | Ctrl + O | 播放或暂停 | 空格 |
| 进退 5 秒 | ← / → | 上一条或下一条 | Ctrl + ← / → |
| 逐帧查看 | `,` / `.` | 保存当前帧 | S |
| 增减音量 | ↑ / ↓ 或滚轮 | 静音 | M |
| 播放列表 | Ctrl + L | 最近播放 | Ctrl + H |
| 切换全屏 | F / F11 | 关闭面板或退出全屏 | Esc |
| 打开设置 | Ctrl + , | 显示或收起控件 | 单击画面 |

## 接入录屏软件

录屏文件写入完成后，将完整路径作为第一个参数传给播放器。显式传入的文件优先于上次播放记录。

```powershell
& .\LitterPlayer.exe 'D:\Videos\操作演示.mp4'
```

本机设置和最多 24 条最近记录保存在 `%APPDATA%\LitterPlayer\LitterPlayer.ini`。在最近播放列表中移除一项，磁盘上的原视频会保留。

## 开发与反馈

播放器采用 C++17、Qt 6 Quick / QML 和 libmpv。首版提供 Windows x64 构建。macOS 尚未完成打包和真机验证。

[构建与测试](docs/BUILD.md) · [首版说明](docs/release-0.1.0.md) · [复测报告](docs/TEST-0.1.0.md) · [全屏首帧排查](docs/fullscreen-investigation.md) · [反馈问题](https://github.com/CYNIC-CREEP/LitterPlayer/issues)

反馈播放问题时，请附上系统版本、显示缩放、视频封装和编码，以及最短复现步骤。截图或日志中的私人路径请先打码。

## 开源许可

LitterPlayer 自有代码以 [GNU GPL v3.0](LICENSE)（`GPL-3.0-only`）发布。Qt、mpv、FFmpeg 等第三方组件遵循各自的许可证。请参阅[组件版本、构建脚本与上游源码](THIRD_PARTY.md)。
