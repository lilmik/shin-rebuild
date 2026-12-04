# 当前维护状态（2026-12-04）

当前源码包含桌面跨平台与移动端适配。各平台版本并未同步发布，请以对应产物版本为准。

| 平台 | 最新交付 | 完成及验证情况 |
| --- | --- | --- |
| Windows / Switch | 0.3.25 | 此后的共用源码含相机改动，尚未重新交付对应安装包 |
| Linux | 0.3.29 AppImage | SDL/混音库静态链接，用户确认启动 Esc、关内 Esc、相机问题已解决 |
| macOS | 0.3.29 Universal | Intel + Apple Silicon；用户确认测试正常；未做 Apple 公证 |
| Android | 0.3.34 ARM64 | 优化构建、强制横屏、触控和 GLES3；仍处于人工测试迭代阶段 |
| HarmonyOS NEXT | 原生工程准备 | 尚无 SDK、调试签名及 HAP 运行验证，不能视为已发布 |

## Android 最近变更

- 0.3.28：优化原生构建、缓存触控贴图、由 GPU 修正纹理颜色通道，固定横屏。
- 0.3.30—0.3.32：多轮布局调整；最终保留左侧方向键、左上 Esc / DISPLAY、右侧 ENTER / JUMP / SPACE。删除 BAG 与常驻数字武器键；移除 Space 同时触发 Enter 的错误映射。
- 0.3.33：恢复全宽画面；普通移动相机提前跟随。Jump 使用独立触控标识，公鸡空中状态允许 Jump 拍翅；与 Space 保持独立。变身、飞行关卡、小游戏及地图边缘仍需实机覆盖验证。
- 0.3.34：统一按钮尺寸、文字字号，按可见字形居中；ATTACK 更名 SPACE。三种横屏比例的居中检查通过。

ENTER 对应原有武器选择操作；SPACE 对应 Windows 空格。移动端映射位于 platforms/desktop/main.cpp，触控布局位于 src/platform/touch_controls.hpp。不得把触控按钮高亮与底层键盘动作混为一谈。

## 源码与构建入口

- 桌面：platforms/desktop/README.md、build_macos.sh；GitHub Actions 的 desktop-ports.yml 仅构建无原版素材产物。
- 移动端：platforms/MOBILE_README.md、platforms/android/build.ps1、platforms/harmony/build.ps1。
- tools/prepare_mobile.py：从本地运行素材目录生成移动资源清单与缓存输入；生成内容不上传仓库。
- tools/：保留素材查看、音频检查、打包及源码维护工具；tests/ 保留回归和快速验证源代码。
- tests/touch_layout_test.cpp：字号及文字/方向符号居中；tests/touch_controls_test.cpp：触控状态。部分旧布局断言需随布局变化更新，不能把旧测试全部通过作为当前发布依据。

经项目作者确认，运行所需 RESOURCE.RES、图像、无损音乐与 overrides 已补充到 assets/。安装包、解码缓存、个人存档和签名密钥仍排除。客厅图标由项目作者提供。源码 GPL 许可证不重新授权原版素材。
