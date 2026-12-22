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
- 移动端源码已更新为毛玻璃十字键，手柄接入后可点 DISPLAY 下方的 HIDE 隐藏触控层。操作方法见 [移动端说明](platforms/MOBILE_README.md)。tests/touch_layout_test.cpp、touch_controls_test.cpp 和 ios_touch_test.cpp 覆盖分区、显隐及安全边距，仍需真机验证手柄热插拔和 GPU 性能。

经项目作者确认，运行所需 RESOURCE.RES、图像、无损音乐与 overrides 已补充到 assets/。安装包、解码缓存、个人存档和签名密钥仍排除。客厅图标由项目作者提供。源码 GPL 许可证不重新授权原版素材。
