# 安卓与原生鸿蒙移植（Android 0.4.0 / HarmonyOS 0.4.0）

Android 继续使用 0.4.0 测试签名 APK。鸿蒙 0.4.0 提供未签名 HAP，安装前需要自己的签名。

Android 8.0 / API 26 以上、ARM64、OpenGL ES 3.0。横屏离线运行，APK 包含素材和音乐。签名不同的 APK 无法直接覆盖安装，请先备份进度。

## 虚拟按键

以下说明适用于本次源码构建的 Android、HarmonyOS NEXT、iOS 和 iPadOS 版本。桌面和主机端不显示虚拟按键。

开场图和标志动画期间不显示虚拟按键，也不响应按键触摸。进入主菜单后启用按键。左侧一体式毛玻璃十字键支持按住滑动换向，中心留有中立区，触控范围比可见轮廓更大。ESC 返回，DISPLAY 切换显示模式，ENTER 确认或打开道具栏。JUMP 跳跃。公鸡在地面按 JUMP 时与普通形态跳得一样高，按住不会自动拍翅。离地后松开再按 JUMP 可以拍翅，每次按下触发一次。SPACE 对应空格键，用于攻击、打地鼠、翻牌等。

DISPLAY 下方始终显示 HIDE，无需连接手柄。点按后只隐藏按键图案，所有触控区域仍可操作。再次点按 HIDE 原位置恢复显示，其他触摸和手柄插拔不会改变显隐状态。显示状态不写入存档。鸿蒙手柄识别与按键映射仍需真机验证。

点画面左下角小白的位置打开「官方金手指」。在主菜单、选关页也可点同一位置，隐藏虚拟按键后仍然有效。弹窗居中显示，打开时暂停游戏，点右上角 × 或右下角「返回」关闭。全部解锁需要确认两次，会写入存档。飞行和太空舱关卡禁用变身。详见[操作说明](../README.md#官方金手指)。

弹窗文字和图标独立于游戏滤镜，玻璃效果只柔化背景。触屏与实体键可以交替使用，无需手动切换。

- 用手指直接点选功能或具体分数。外接键盘按 F9 打开，用 ↑ 和 ↓ 选择，Enter 确认。手柄按 L 打开，用方向键选择，A 确认。
- 选中「加命分数」后，每按一次 Enter 循环切换一个档位，也可用左右键切换。选中「返回」按 Enter 即可关闭。还可按 Esc、安卓返回键或手柄 B 关闭。
- 不可用项会自动跳过，点按灰色项目可以查看原因。长按确认不会重复添加武器。

首次启动将约200MB数据从安装包复制到应用私有目录，之后根据清单复用缓存。请预留安装包之外的数据空间。存档位于应用私有目录，清除应用数据或卸载会删除。无需外部存储和网络权限。

## Android 构建

需要Python 3.9+、Android Studio/JDK 17以上、SDK 36、NDK 28.2.13676358、CMake 3.22.1。Gradle wrapper 8.13，Android Gradle插件8.12.1。配置ANDROID_HOME或platforms/android/local.properties中的sdk.dir，然后在PowerShell执行：

`./platforms/android/build.ps1 -Assets /path/to/runtime/assets`

脚本获取固定版本SDL2 2.30.11、SDL2_mixer 2.8.1并本地布置素材，输出根目录旁的SHIN_Android_0.4.0-arm64.apk。已有SDK许可时Gradle可自动安装NDK/CMake。APK仅包含运行库、素材和许可，不包含源码与调试跳转脚本。请勿将build/mobile-assets、rawfile中的素材或证书上传GitHub。

## HarmonyOS NEXT 原生工程

目录platforms/harmony；原生HAP路线，不能使用Android APK替代。基于SDL官方OpenHarmony工程，固定SDL3提交eec85ef0cb0a608378b7042d780343dc5a973e5d及sdl2-compat提交0cc83e9ad87e0f7881914862661da24c8c457eef。SDL3负责原生窗口、GLES、触摸及OHAudio；SDL2兼容层承接共用宿主和混音库。当前上游最低目标为HarmonyOS 5.0.4/API16，ARM64。

### 真机调试

1. 安装 Git 并确保 DevEco Studio 可从 PATH 调用它。CMake 通过 Git 将退出修复应用到构建目录中的 SDL 副本。在仓库根目录运行 `python3 tools/prepare_mobile.py --platform harmony --assets assets`。脚本下载固定版本依赖并准备 217 项资源。请使用 Python 3.9 或更高版本。
2. 用 DevEco Studio 打开 `platforms/harmony`，安装 SDK 并同步依赖。在「项目结构 → 项目 → 签名配置」中为 default 启用自动签名，选择自己的开发者团队和调试设备。本地验证使用 DevEco Studio 26.0.1 和 SDK 26，兼容目标为 API 16。
3. 连接 USB 或无线调试设备，使用 DevEco Studio 运行 entry 模块。工程采用 `dev.local.shinrebuild`。若包名冲突，请修改 AppScope/app.json5 并重新生成匹配的 Profile。
4. 也可以在 DevEco 环境下从 `platforms/harmony` 运行 `hvigorw --mode module -p product=default -p module=entry@default -p buildMode=release assembleHap --no-daemon`。确认输出为 `entry/build/default/outputs/default/entry-default-signed.hap`，再通过 HDC 安装。公开附件中的 unsigned.hap 无法直接安装。

签名材料仅保存在本机。请勿提交 .sign、私钥、证书、调试 Profile、密码或个人存档。

### 验证范围

HarmonyOS 7.0 ARM64 真机已验证启动、音频初始化、资源加载和横屏菜单。系统栏隐藏后可绘制区域从 2232×1236 增至 2232×1320，画布会随之更新。已验证从主菜单退出后重新启动。完整关卡、切换后台和其他机型仍待验证。
