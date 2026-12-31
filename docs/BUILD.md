# Windows x64 构建和测试

LitterPlayer 使用 C++17、Qt Quick / QML 和 libmpv。播放器以 OpenGL 渲染视频。安装界面采用 WPF。以下流程基于 Windows x64，macOS 打包与签名尚未完成。

## 准备工具

| 依赖 | 本版使用的配置 |
| --- | --- |
| Qt | 6.8.3，MSVC 2022 x64，包含 Qt Base、Declarative、SVG、Shader Tools、Tools，测试另需 Qt Test |
| libmpv | [mpv-dev Windows x64](../THIRD_PARTY.md)，需提供 DLL 和头文件 |
| 编译 | MSVC x64 Build Tools、Windows SDK、CMake 3.24 或更高版本、Ninja |
| 打包 | PowerShell 7、NSIS、FFmpeg、.NET Framework 4.8、x64 MSVC 可再分发运行库 |
| 测试素材 | FFmpeg 与 ffprobe，部分格式需要相应编码器 |

## 构建

在 **x64 Native Tools Command Prompt** 打开 PowerShell 7，进入仓库根目录。按实际路径设置以下环境变量。已有开发环境可直接使用，不需要把 SDK 放入仓库。

```powershell
$env:QT_ROOT = 'C:\Qt\6.8.3\msvc2022_64'
$env:MPV_DIR = 'C:\SDK\mpv'
$env:PATH = "$env:QT_ROOT\bin;$env:PATH"
$env:QML_IMPORT_PATH = "$env:QT_ROOT\qml"
$env:QT_PLUGIN_PATH = "$env:QT_ROOT\plugins"

.\tools\build.cmd
if ($LASTEXITCODE) { throw 'Build failed' }
.\build\LitterPlayer.exe
```

`MPV_DIR` 下应有 `libmpv-2.dll` 和 `include/mpv/client.h`。如未初始化编译器，可用 `VC_SETUP` 指向 Visual Studio 的 `VsDevCmd.bat`。未设置 SDK 路径时，项目默认查找 `.tools` 和 `.tools/mpv`。

`VERSION` 是程序及安装包的版本来源。V0.1.0 对应 `0.1.0`、Windows 数值版本 `0.1.0.30000` 和标签 `v0.1.0`。

## 打包

将 `makensis.exe`、`windeployqt.exe` 和 `ffmpeg.exe` 加入 PATH。指定包含 `msvcp140.dll` 的 x64 可再分发运行库目录。

```powershell
$env:VC_REDIST = 'C:\SDK\redist\x64\Microsoft.VC143.CRT'
.\tools\stage.ps1
.\tools\pack.ps1
```

生成的 ZIP 和安装包位于 `dist`。只预览安装器时使用 `stage.ps1 -StageOnly` 和 `pack.ps1 -PreviewOnly`。正式发布前请核对 [第三方许可与依赖来源](../THIRD_PARTY.md)。

## 运行验证

先运行 `tools/test.ps1`。它会编译 QA 版本，在 `build-qa` 生成测试素材，并在独立 Windows 桌面中运行集成测试。不同测试共用日志路径，请逐项运行。

| 命令 | 检查内容 |
| --- | --- |
| `tools/test-formats.ps1` | 从清单生成 36 个视频样本，核对播放、画面与队列 |
| `tools/test-restart.ps1` | 关闭恢复、暂停、文件移走和显式文件优先 |
| `tools/test-presentation.ps1` | 首次显示、静态画面与运动色条 |
| `tools/test-fit.ps1` | 超宽、竖屏、非方形像素和旋转标记 |
| `tools/test-exit.ps1` | 升级时正常退出，保留另一目录下的程序 |
| `tools/test-install.ps1` | 打包后验证安装、覆盖、卸载和注册表清理 |

`tools/qa-desktop.ps1` 可配合独立测试开关使用。在新的 PowerShell 会话中，每次只选择所需的一组。

```powershell
$env:LITTER_COLD_SWITCH = '1'
.\tools\qa-desktop.ps1
```

`LITTER_SCREEN_ONLY` 检查全屏边界，`LITTER_VOLUME_TIME` 检查音量停留时间，`LITTER_RESIZE_PROBE` 检查切换帧。首帧测试细节见[实测记录](fullscreen-investigation.md)。

## 素材与源码

`src` 是播放和窗口逻辑，`ui` 是 QML、图标几何及着色器，`setup` 包含安装引导界面和 NSIS 脚本。示例片《落日航线》由 `tools/sea.py` 生成，重绘时需要 Python、NumPy、Pillow 和 FFmpeg。图标原始设计与生成说明见 [design/icons](../design/icons/)。重新生成应用图标可运行 `tools/icon.ps1`。
