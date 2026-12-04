# 安卓与原生鸿蒙移植（Android 0.3.28）

Android 0.3.28 改为优化的 Release 构建，继续使用本机调试证书以便覆盖安装。固定横屏；触控覆盖层只在按键状态变化时更新，GLES 颜色通道改由 GPU 纹理采样修正，保留三种显示效果。脚本输出 SHIN_Android_0.3.28-arm64.apk。以下 0.3.27 信息为首轮移植记录，鸿蒙工程仍待 SDK 和签名配置完成后验证。

Android：Android 8.0/API 26 以上、ARM64、OpenGL ES 3.0；横屏离线运行。APK包含素材和音乐，不包含源码。使用Windows相同的客厅图标。测试包由本机Android调试证书签名；正式公开发布前另配发布签名。

## 虚拟按键

左侧方向键；右侧A对应空格（攻击、打地鼠敲击、卡牌翻牌、小游戏操作、跳过片头）；B对应方向上（跳跃）。OK对应Enter（确认、对话推进、暂停）。BACK对应Esc，EXIT对应F6退出小游戏，FX切换三种GPU显示模式。下方1至5对应原游戏F1至F5武器选择键。方向加攻击/跳跃支持多指同时按住，手指滑离按钮会释放；后台和失去焦点清空触摸状态。

首次启动将约200MB数据从安装包复制到应用私有目录，之后根据清单复用缓存。请预留安装包之外的数据空间。存档位于应用私有目录，清除应用数据或卸载会删除。无需外部存储和网络权限。

## Android 构建

需要Python 3.9+、Android Studio/JDK 17以上、SDK 36、NDK 28.2.13676358、CMake 3.22.1。Gradle wrapper 8.13，Android Gradle插件8.12.1。配置ANDROID_HOME或platforms/android/local.properties中的sdk.dir，然后在PowerShell执行：

`./platforms/android/build.ps1 -Assets /path/to/runtime/assets`

脚本获取固定版本SDL2 2.30.11、SDL2_mixer 2.8.1并本地布置素材，输出根目录旁的SHIN_Android_0.3.27-arm64.apk。已有SDK许可时Gradle可自动安装NDK/CMake。APK仅包含运行库、素材和许可，不包含源码与调试跳转脚本。请勿将build/mobile-assets、rawfile中的素材或证书上传GitHub。

## HarmonyOS NEXT 原生工程

目录platforms/harmony；原生HAP路线，不能使用Android APK替代。基于SDL官方OpenHarmony工程，固定SDL3提交eec85ef0cb0a608378b7042d780343dc5a973e5d及sdl2-compat提交0cc83e9ad87e0f7881914862661da24c8c457eef。SDL3负责原生窗口、GLES、触摸及OHAudio；SDL2兼容层承接共用宿主和混音库。当前上游最低目标为HarmonyOS 5.0.4/API16，ARM64。

先执行 `python tools/prepare_mobile.py --platform harmony --assets /path/to/runtime/assets`。用DevEco Studio打开platforms/harmony，安装对应SDK，登录本人华为开发者账号并配置自动调试签名，然后构建entry HAP。也可使用build.ps1传入-Hvigor对应工具路径。

本机未安装HarmonyOS SDK和签名工具，因此鸿蒙工程尚未交叉编译、未产生HAP、未实机验证。当前保留SDL官方线程式main入口；上游推荐的逐帧回调式入口及切后台/重建窗口的真机行为，需要在SDK就绪后进一步验证，不能视为已完成鸿蒙发布。

## 本轮验证

触控状态测试覆盖多指组合、滑动、两指共用按键及释放。Linux虚拟显示下通过GLES3着色器、移动资源缓存、触控覆盖层和菜单启动检查。Android完成ARM64交叉编译后仍需真机测试；鸿蒙只准备原生工程，SDK/调试签名是后续构建所需条件。Windows、Switch、Linux、macOS已发布包未替换。
