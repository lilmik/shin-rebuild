# 当前维护状态（2026-12-21）

0.3.39 新增 iOS 和 iPadOS，0.3.38 更新 HarmonyOS NEXT，macOS 沿用 0.3.37，其余平台沿用 0.3.36。下载与运行方式见 [README](README.md)。

本轮源码修复的编译命令、测试结果、未验证平台和后续工作见[编译与验证记录](docs/BUILD_REVIEW_0.3.39.md)。下表记录已发布版本的验证范围。

| 平台 | 发布格式 | 验证范围与限制 |
| --- | --- | --- |
| iOS / iPadOS | ARM64 未签名 IPA | iPhone XR 和 iPad A16 真机测试，iPhone Duo 模拟器验证折叠、展开及触控布局，未逐关测试 |
| Windows x64 | ZIP | 原生 GUI 程序，保留关卡与小游戏调试入口 |
| Switch | NRO / NSP | 校验程序与安装包结构，待 0.3.36 实机测试 |
| Linux | 两个 AppImage | 分别面向 x86_64 与 aarch64，使用静态 SDL 库 |
| macOS | Universal ZIP | x86_64 和 arm64 双架构，临时签名，无 Apple 公证 |
| Android | ARM64 APK | 沿用测试签名，触控操作需继续实机验证 |
| 3DS | 3DSX / CIA | Azahar 短测与 RomFS 文件比对，实机未验证 |
| HarmonyOS NEXT | ARM64 未签名 HAP | 本地签名后通过无线调试验证启动、音频初始化、2232×1320 全屏菜单、退出和重启，尚未逐关测试 |

## 金手指、触控与启动修复

操作方法见[官方金手指](README.md#官方金手指)。弹窗使用同一套居中布局，打开时暂停游戏。全部解锁会写入进度，加命分数只影响当前运行。第 3、4 关在菜单和游戏逻辑中都禁止变身。

- 第一关地图回归测试确认公鸡原地和跑动跳跃的高度均为 105 个游戏像素，与普通跳跃一致。空中松开再按跳跃键可拍翅。Android 15 模拟器已检查触屏起跳、落地、空中拍翅、金手指数字和 SPACE 闪电图标。金手指中的闪电已改为与其他图标一致的 11×11 像素图，通过了渲染测试。
- Android 15 模拟器在 1600×720、2400×1080、3200×1440 下验证了弹窗分辨率切换和触控位置。用系统按键事件验证了方向键、Enter、小键盘 Enter、方向键中心、F9、返回键、长按和触屏交替输入。仍需外接实体设备复测。
- macOS 使用 ASan 和 UBSan 运行 79 项测试，全部通过。另有 1 项 SDL 输入测试通过。macOS 通用程序编译通过。Android 0.3.36、HarmonyOS NEXT 0.3.38 和 iOS 0.3.39 测试版均已签名并通过无线调试覆盖安装到真机，安装后已核对版本，完整游玩体验待验证。Android 离线构建跳过了发布版 Lint 检查。
- Android 15 模拟器验证了小白入口、隐藏按键、解锁存档、分数切换、连续添加武器、两种变身及飞行和太空舱限制。已修复系统重建窗口时旧 SDL 线程导致游戏退回桌面的问题。全新安装、覆盖安装、连续两次重建窗口和主动退出通过。重建窗口会重新启动游戏流程，未保存的场景不会恢复。
- Windows、Switch 和 3DS 只做了宿主机模拟按键测试，仍需原生构建和设备验证。移动端还需在真机上检查不同屏幕比例、外接手柄、来电或切后台后的恢复，以及低端设备的弹窗响应。

移动镜头、跳跃和图形渲染的测试数据及剩余问题见 [Android 流畅度排查记录](docs/ANDROID_FRAME_REVIEW.md)。

## Android 最近变更

- 0.3.28：优化原生构建、缓存触控贴图、由 GPU 修正纹理颜色通道，固定横屏。
- 0.3.30—0.3.32：多轮布局调整；最终保留左侧方向键、左上 Esc / DISPLAY、右侧 ENTER / JUMP / SPACE。删除 BAG 与常驻数字武器键；移除 Space 同时触发 Enter 的错误映射。
- 0.3.33：恢复全宽画面；普通移动相机提前跟随。Jump 使用独立触控标识，公鸡空中状态允许 Jump 拍翅；与 Space 保持独立。变身、飞行关卡、小游戏及地图边缘仍需实机覆盖验证。
- 0.3.34：统一按钮尺寸、文字字号，按可见字形居中；ATTACK 更名 SPACE。三种横屏比例的居中检查通过。

ENTER 对应原有武器选择操作；SPACE 对应 Windows 空格。移动端映射位于 platforms/desktop/main.cpp，触控布局位于 src/platform/touch_controls.hpp。不得把触控按钮高亮与底层键盘动作混为一谈。

## 源码与构建入口

- 桌面：platforms/desktop/README.md、build_macos.sh；GitHub Actions 的 desktop-ports.yml 构建包含运行素材的桌面包。
- 移动端：platforms/MOBILE_README.md、platforms/android/build.ps1、platforms/harmony/build.ps1。
- tools/prepare_mobile.py：从本地运行素材目录生成移动资源清单与缓存输入；生成内容不上传仓库。
- tools/：保留素材查看、音频检查、打包及源码维护工具；tests/ 保留回归和快速验证源代码。
- 移动端源码已更新为毛玻璃十字键，无论是否连接手柄，均可点 DISPLAY 下方的 HIDE 隐藏触控层。操作方法见 [移动端说明](platforms/MOBILE_README.md)。tests/touch_layout_test.cpp、touch_controls_test.cpp 和 ios_touch_test.cpp 覆盖分区、显隐及安全边距，仍需真机验证手柄热插拔和 GPU 性能。

经项目作者确认，运行所需 RESOURCE.RES、图像、无损音乐与 overrides 已补充到 assets/。安装包、解码缓存、个人存档和签名密钥仍排除。客厅图标由项目作者提供。源码 GPL 许可证不重新授权原版素材。
