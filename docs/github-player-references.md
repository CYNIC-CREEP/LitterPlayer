# 个人轻量视频播放器 · GitHub 参考清单

首轮按 Windows 桌面、本地视频和录屏回放筛选。下表把界面框架与播放内核分开列出，方便独立选型。项目和源码链接指向 GitHub，推荐顺序按录屏场景的相关性排列。尚未在同一台机器上运行这些播放器，无法按性能或体积排名。

## 先看这三处

1. **看清操作细节**。从 [Flyleaf 的逐帧实现](https://github.com/SuRGeoNix/Flyleaf/blob/7dada316764f4dc698540872d4a60eec43364b83/FlyleafLib/MediaPlayer/Player.Extra.cs) 入手，搜索 `ShowFrameNext` 和 `ShowFramePrev`。检验录屏里的点击、弹窗和短暂闪烁时，这两个操作很实用。
2. **让录屏软件打开成片**。看 [mpv.net 的命令行和 JSON IPC 支持](https://github.com/mpvnet-player/mpv.net#features-that-mpv-and-mpvnet-have-in-common)。第一步只需让录屏软件在文件写完后把路径传给播放器。需要控制已经打开的窗口时，再考虑进程间通信。
3. **减少遮挡**。参考 [Screenbox 播放页](https://github.com/huynhsontung/Screenbox/blob/16175c31e04011d80b34003f8a02c26998cad68b/Screenbox/Pages/PlayerPage.xaml) 的控件布局和 [uosc](https://github.com/tomasklaen/uosc) 的鼠标靠近显示策略。特别注意录屏底部常有任务栏、终端输出或状态栏。

## 9 个播放器项目

| 项目 | 主要语言 | 界面框架 | 播放内核或媒体组件 | 适合借鉴的功能与源码入口 |
| --- | --- | --- | --- | --- |
| [Flyleaf](https://github.com/SuRGeoNix/Flyleaf) | C# | .NET、WPF，另有 WinForms 和 WinUI 控件 | FlyleafLib，基于 FFmpeg 与 DirectX | [逐帧与跳转](https://github.com/SuRGeoNix/Flyleaf/blob/7dada316764f4dc698540872d4a60eec43364b83/FlyleafLib/MediaPlayer/Player.Extra.cs)、[WPF 视频控件](https://github.com/SuRGeoNix/Flyleaf/blob/7dada316764f4dc698540872d4a60eec43364b83/FlyleafLib/Controls/WPF/FlyleafHost.cs)，适合自定义画面上的工具栏 |
| [Rise Player](https://github.com/raynedotstudio/rise-player-windows) | C#、XAML | WinUI 3、Windows App SDK | libmpv | 对照 [播放服务](https://github.com/raynedotstudio/rise-player-windows/blob/85972e074eb0760bf3763e556c31c0488f908dd4/apps/Rise.Player.App/Player/Playback/MpvPlaybackService.cs) 与 [原生接口声明](https://github.com/raynedotstudio/rise-player-windows/blob/85972e074eb0760bf3763e556c31c0488f908dd4/apps/Rise.Player.App/Player/Playback/MpvNative.cs)，了解如何隔离界面与底层调用 |
| [mpv.net](https://github.com/mpvnet-player/mpv.net) | C# | .NET、WinForms、WPF | libmpv | [播放器初始化和事件处理](https://github.com/mpvnet-player/mpv.net/blob/ef45baecbdd8e0a249eca9a621fe608143f75c4b/src/MpvNet/Player.cs)、快捷键、外部程序控制 |
| [Screenbox](https://github.com/huynhsontung/Screenbox) | C#、XAML | UWP、Fluent Design | LibVLCSharp 调用 LibVLC | [播放控制栏](https://github.com/huynhsontung/Screenbox/blob/16175c31e04011d80b34003f8a02c26998cad68b/Screenbox/Controls/PlayerControls.xaml)、画中画、保存当前帧 |
| [MPC-HC](https://github.com/clsid2/mpc-hc) | C++ | Win32、MFC | DirectShow、LAV Filters | [进度条拖动与画面同步](https://github.com/clsid2/mpc-hc/blob/develop/src/mpc-hc/PlayerSeekBar.cpp)、断点续播、A–B 区间循环 |
| [Haruna](https://github.com/KDE/haruna) | C++、QML | Qt 6、KDE Frameworks | libmpv | [悬停预览](https://github.com/KDE/haruna/blob/b78c7122500ffebcacd93b6f059817006b0e9edc/src/mpv/mpvpreview.cpp) 单独关闭音频和字幕，还可设置预览精度。适合参考浮层播放列表 |
| [ImPlay](https://github.com/tsl0922/ImPlay) | C++ | Dear ImGui、GLFW | libmpv | [播放器事件处理](https://github.com/tsl0922/ImPlay/blob/3f001390bb88bd48bf09dc03cb0ed89ec80d2142/source/mpv.cpp)、右键菜单与命令搜索，适合工具型桌面界面 |
| [Patina](https://github.com/jzbz/patina) | Rust、Slint | Slint | libmpv | [缩略图生成与磁盘缓存](https://github.com/jzbz/patina/blob/7c299a91c8458a5d6320a4841d2dd8ffdc0c4270/src/thumbnails.rs)、可拖动的悬浮控制栏、章节标记 |
| [IRIS](https://github.com/nini22P/iris) | Dart | Flutter | media_kit、fvp | [media_kit 接入](https://github.com/nini22P/iris/blob/30f54182ae8a91ead764f06e182103023ab815c9/lib/hooks/player/use_media_kit_player.dart)、音轨与字幕切换、手势和播放队列 |

## 4 个可单独研究的组件或示例

| 参考 | 语言和框架 | 用途 |
| --- | --- | --- |
| [mpv / libmpv](https://github.com/mpv-player/mpv) | C、FFmpeg、libass | [嵌入式播放接口](https://github.com/mpv-player/mpv/blob/58b912f0c0eeb94e29d81883a1859aa8f42feeaf/include/mpv/client.h) 解释了宿主应用如何创建播放器、发送命令和接收事件 |
| [WinUI Gallery 播放示例](https://github.com/microsoft/WinUI-Gallery/blob/4b8855ba14c7c971feefae91abd5d2c86dfd9b5e/WinUIGallery/Samples/MediaPlayerElement/MediaPlayerElementPage.xaml) | C#、XAML、WinUI 3 | 用 Windows 自带的 [MediaPlayerElement](https://learn.microsoft.com/en-us/windows/apps/develop/ui/controls/media-playback) 快速验证自家录屏，检查实际编码、音轨和拖动表现 |
| [uosc](https://github.com/tomasklaen/uosc) | Lua、mpv 脚本 | [根据鼠标距离控制显隐](https://github.com/tomasklaen/uosc/blob/c6dc810842ab2b5c857831afdd31cb2d38f8e2bf/src/uosc/elements/Element.lua)，减少移动鼠标时对画面的遮挡 |
| [thumbfast](https://github.com/po5/thumbfast) | Lua、mpv 脚本 | [按需生成缩略图](https://github.com/po5/thumbfast/blob/330d25ff55c749046051370a2afe5cd045e8f9fe/thumbfast.lua)。需要界面配合显示，嵌入 libmpv 的应用还要考虑独立 mpv 进程的部署 |

## 选型建议

- **优先复查录屏细节**。先试 C# + WPF + FlyleafLib。现成控件与逐帧接口能让原型尽早验证点击定位、局部放大、截图和快捷键。
- **优先 Windows 11 风格与通用播放**。先试 C# + WinUI 3 + libmpv。参考 Rise Player 的分层，按自己的录屏软件统一窗口、图标和操作习惯。
- **优先减少随包分发的依赖**。如果录屏输出格式固定，先用 WinUI 3 + MediaPlayerElement 在目标电脑播放真实成片。重点检查目标系统对实际编码的支持，再决定是否携带第三方播放内核。

## 用真实录屏验证轻量程度

| 要验证的体验 | 怎么比较 |
| --- | --- |
| 录完即看 | 从录屏软件确认文件写完并启动播放器，到首帧可见。冷启动和已打开窗口分别计时 |
| 拖动跟手 | 对同一段长录屏选定几个相同时间点，比较松开进度条到目标画面出现的延迟。预览与正式跳转分别记录 |
| 定位准确 | 找一处只出现很短时间的菜单，暂停后前后逐帧检查。若有可变帧率录屏，单独验证 |
| 资源占用 | 固定分辨率、窗口尺寸与硬件解码设置，比较安装体积、播放和暂停时的内存、CPU、GPU 与掉帧情况，包含辅助进程 |
| 预览成本 | 对照 thumbfast 的按需生成与 Patina 的后台缓存，比较首次悬停延迟、额外解码负载和磁盘占用 |

建议先让“录制结束 → 打开成片 → 找到操作瞬间 → 保存当前帧”顺畅可用。后续如果录屏软件能记录时间标记，可以让播放器在进度条上显示这些标记，点击即可跳回对应片段。
