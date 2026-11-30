# 键影 KeyShadow

> 用键鼠，玩手机 FPS —— Windows 端的安卓投屏与键鼠映射工具

键影通过 ADB + scrcpy 协议将安卓手机画面低延迟投射到 PC，并把键盘、鼠标操作映射为手机上的触控手势，让你用键鼠精准操控手游（尤其适合 FPS/射击类游戏）。全程免 root，即插即用。

当前版本：**v26.11.16**

---

## 界面预览

### 设备连接

打开开发者选项 → 开启 USB 调试 → 数据线连接电脑 → 手机上点「允许」，即可一键连接。

![设备连接](img/connect.png)

### 投屏与画面增强

支持 1080p / 原生分辨率、最高 120FPS、最高 32Mbps 码率，实时显示解码 FPS 与端到端延迟；PRO 版提供亮度、对比度、饱和度、阴影、锐化（CAS）等画面增强。

![投屏画面](img/scene.png)

### 键位编辑

在视频画布上直接拖拽编辑键位：摇轮（WASD 移动）、视角触发区、点按/按住/滑动/双击四种操作模式，支持鼠标侧键与滚轮绑定，方案可新建、导入、导出。

![键位编辑](img/keyBinding.png)

### 全屏游戏

全屏沉浸游玩，顶部信息条实时显示解码 FPS、码率与延迟；鼠标模式通过呼出键切换，ESC 双击或 F11 退出全屏。

![全屏游戏](img/game.png)

---

## 核心特性

### 低延迟投屏
- 基于 scrcpy v5.0.1 协议，server 端已内置于程序资源，连接后自动推送到设备，**免 root、免安装额外 APK**
- H.264 硬件解码（D3D11VA），硬件不可用时自动降级软解
- D3D11 与 OpenGL 互操作零拷贝渲染路径，失败时自动回退 CPU 解码路径
- 帧池 + 最新帧槽 + 渲染节流 + 智能帧率保护的高帧率延迟优化
- 音频经 WASAPI 共享模式播放，低延迟同步声音

### 键鼠操控
- **键位编辑器**：直接在投屏画布上点选、拖拽、缩放每个键位触点
- **四种操作模式**：点按、按住、滑动、双击——在鼠标被视角控制占用、键盘仅提供上下沿事件的物理限制下，补足轨迹、双击语义与时长确定性
- **摇轮移动**：WASD 直接接线摇杆引擎，大小双圆轮盘可独立调整位置与大小
- **视角控制**：状态机驱动的视角触发区，边界回中带延迟保护，单帧步长上限平滑消费剩余位移，避免视角突变
- **鼠标模式**：直接用鼠标点击/滑动操作手机内容，普通版即可使用；支持自定义呼出按键（切换/按住两种方式）
- 支持绑定鼠标侧键、滚轮上/下滚；Shift/Ctrl/Alt 左右修饰键自动归一化
- 键位方案自动保存，下次启动自动加载上次使用的方案

### 画面增强（PRO）
- 亮度、对比度、饱和度、阴影、锐化实时调节
- 锐化采用亮度通道反锐化掩模 + AMD FidelityFX CAS 混合实现
- 长按对比原图预览效果

### 拟人化输入（PRO）
- 摇轮抖动：仅随机化每次激活的推进力度（97%~100%），不改变方向
- 视角抖动：±6% 中心偏移，避免固定轨迹被检测

### 授权
- 离线激活码授权：RSA-2048 + SHA-256 验签，每次启动重新验签，不依赖网络

---

## 版本对比

| 功能 | 基础版 | PRO |
|---|---|---|
| 投屏 + 键鼠映射 + 鼠标模式 | ✅ | ✅ |
| 帧率上限 | 60 FPS | 90 / 120 FPS |
| 原生分辨率投屏 | ❌（回退 1080p） | ✅ |
| 画面增强 | ❌ | ✅ |
| 拟人化抖动 | ❌ | ✅ |

---

## 技术架构

```
src/
├── core/                 # 核心层
│   ├── adb/              #   ADB 进程管理与设备通信
│   ├── scrcpy/           #   scrcpy 协议（视频流/控制通道）
│   ├── video/            #   FFmpeg 解码、D3D11VA、零拷贝转换、渲染策略
│   ├── audio/            #   音频解码与 WASAPI 播放
│   ├── input/            #   Raw Input 独立线程、240Hz 注入线程（QPC 高精度计时）
│   ├── engine/           #   摇轮/视角等输入引擎
│   └── profile/          #   键位方案存储
├── license/              # RSA 激活码验签
├── ui/                   # UI 层
│   ├── pages/            #   设备页 / 投屏控制台 / 设置页
│   └── *.cpp             #   视频控件、键位叠加层、主题等
├── app/                  # 程序入口与会话管理
theme/                    # tokens.json 主题配置 → QSS
resources/                # scrcpy-server.jar、图标资源
installer/                # Inno Setup 安装包脚本
```

技术栈：**C++17 · Qt 6（Widgets/OpenGL）· FFmpeg（共享库）· Win32（D3D11 / WASAPI / Raw Input）**

---

## 构建（Windows）

### 依赖
- Visual Studio 2022（MSVC，C++17）
- CMake ≥ 3.21
- Qt 6（Core / Gui / Widgets / OpenGL / OpenGLWidgets / Network / Concurrent）
- FFmpeg 预编译共享库（含 avcodec / avutil / swscale / swresample）

> Qt、FFmpeg 等运行环境安装在项目外部，不污染代码仓库。

### 步骤

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" `
      -DQt6_DIR="C:/Qt/6.x/msvc2022_64/lib/cmake/Qt6" `
      -DFFMPEG_ROOT="D:/dev/ffmpeg-pkg/ffmpeg-x.x-full_build-shared"
cmake --build build --config Release
```

产物位于 `build/bin/`。正式发布包仅包含 `KeyShadow.exe`、FFmpeg DLL 与 Qt 运行库（可用 `windeployqt` 收集）。

---

## 使用前提

1. 手机开启「开发者选项」→「USB 调试」
2. 数据线连接电脑，首次连接时在手机上点「允许 USB 调试」
3. 运行 KeyShadow，在设备页选中设备并点击「开始连接」

---

## 第三方组件

本项目使用了以下开源组件，详见 [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)：

- [scrcpy](https://github.com/Genymobile/scrcpy) server（Apache-2.0）
- [FFmpeg](https://ffmpeg.org/)（LGPL/GPL）
- [Qt 6](https://www.qt.io/)（LGPL）
- [AMD FidelityFX CAS](https://github.com/GPUOpen-Effects/FidelityFX-CAS)（MIT）
