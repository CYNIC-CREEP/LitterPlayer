# LitterPlayer V0.1.0 · 第三方组件与源码

应用自有代码使用 [GPL-3.0-only](https://github.com/CYNIC-CREEP/LitterPlayer/blob/v0.1.0/LICENSE)。本说明列出 Windows x64 发行包的主要第三方组件及获取入口。第三方库保留各自的版权、许可和贡献者声明。

**项目源代码**可从 [v0.1.0 标签](https://github.com/CYNIC-CREEP/LitterPlayer/tree/v0.1.0) 或 [Source.zip](https://github.com/CYNIC-CREEP/LitterPlayer/releases/download/v0.1.0/LitterPlayer-V0.1.0-Source.zip) 获取。项目源码包包含播放器、安装器、构建与测试脚本、图标和示例素材。第三方 SDK 及运行库的上游代码单独获取。

## Qt 6.8.3

Windows 版本动态链接 Qt 的 MSVC 2022 x64 构建。运行时涉及 Qt Base、Qt Declarative 和 Qt SVG。构建阶段还用到 Shader Tools 和 Qt Tools。

- [Qt 6.8.3 官方源代码目录和校验值](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/)
- [qtbase](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtbase-everywhere-src-6.8.3.zip) · [qtdeclarative](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtdeclarative-everywhere-src-6.8.3.zip) · [qtsvg](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtsvg-everywhere-src-6.8.3.zip) · [qtshadertools](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qtshadertools-everywhere-src-6.8.3.zip) · [qttools](https://download.qt.io/archive/qt/6.8/6.8.3/submodules/qttools-everywhere-src-6.8.3.zip)
- [Qt 许可说明](https://doc.qt.io/qt-6.8/licensing.html) · [Qt Windows 源码构建指南](https://doc.qt.io/qt-6.8/windows-building.html)

## libmpv 和 FFmpeg

本版使用 [mpv-winbuild-cmake 20261210](https://github.com/shinchiro/mpv-winbuild-cmake/releases/tag/20261210) 提供的 Windows x64 预编译开发包，应用动态加载其中的 `libmpv-2.dll`。构建配方包含 GPL 组件。各组件的具体许可可在对应项目的源码及发行包内查看。

| 内容 | 版本与来源 |
| --- | --- |
| mpv | [afd386480c](https://github.com/mpv-player/mpv/tree/afd386480c) · [版权声明](https://github.com/mpv-player/mpv/blob/afd386480c/Copyright) |
| FFmpeg | [a08586ab6](https://github.com/FFmpeg/FFmpeg/tree/a08586ab6) · [许可证](https://github.com/FFmpeg/FFmpeg/blob/a08586ab6/LICENSE.md) |
| 构建环境 | [同版本构建脚本](https://github.com/shinchiro/mpv-winbuild-cmake/tree/20261210) · [依赖配方及各库来源](https://github.com/shinchiro/mpv-winbuild-cmake/tree/20261210/packages) · [FFmpeg 配置](https://github.com/shinchiro/mpv-winbuild-cmake/blob/20261210/packages/ffmpeg.cmake) |
| Windows SDK 压缩包 | [mpv-dev-x86_64-20261210-git-afd386480c.7z](https://github.com/shinchiro/mpv-winbuild-cmake/releases/download/20261210/mpv-dev-x86_64-20261210-git-afd386480c.7z) |

开发包 SHA-256 为 `9f7cb0c52e4e1297aa5ab2e33fe59273b81646a8d93b9361042d8d4c875d3af5`。运行库 SHA-256 为 `0cdea144d82472c0fa7b74e6184d30cbea123d2bcad9f4f8dec9bded4fccb62a`。

## 其他运行时与工具

- Windows 发行包使用 Microsoft Visual C++ x64 运行库。该运行库的许可归 Microsoft 所有，详见 [Microsoft 运行库分发说明](https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files)。
- 安装器使用 Windows .NET Framework / WPF 与 [NSIS](https://nsis.sourceforge.io/License)。构建工具的许可由各自项目规定。

V0.1.0 原始安装包和免安装包内的 `licenses/NOTICE.txt` 保留了构建时的本地测试标识。发布用的组件版本、获取地址及校验值见本文件。再分发时请核对所用二进制、各依赖的许可与对应源码。
