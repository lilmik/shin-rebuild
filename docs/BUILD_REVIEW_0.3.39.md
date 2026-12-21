# 0.3.39 后续修复与编译验证

基线为 `42d91bd`。本记录涵盖本次源码修复和本地验证，发布版本及下载包保持不变。历史发布范围见[当前维护状态](../CURRENT_STATUS.md)。

## 已验证的内容

| 构建或检查 | 结果 | 范围 |
| --- | --- | --- |
| macOS Universal Release | 编译、链接成功，基础测试 20/20 通过 | 已用 lipo 确认应用包含 arm64 和 x86_64。测试运行在 Apple Silicon 主机上 |
| macOS arm64 素材测试 | 74/74 通过 | 启用 ASan 和 UBSan，使用本地素材，关闭 SDL 应用目标。包含前述 20 项基础测试 |
| 单独运行的 5 项测试 | 全部通过 | 菜单空闲计时、真彩色绘制、界面音乐缓存、滚石计时、七关过场取景 |
| FLAC 读取专项检查 | 4 个文件通过 | 对比 29、73、74、75 的整段、分块和非帧对齐跳转读取结果。使用本地临时程序，尚未纳入 CTest |

本轮检测未报告 ASan 或 UBSan 错误。检测结果仅覆盖已执行的路径。

- SDL 入口的 `--fresh-start`、`--stage`、`--boss-stage` 会话只在内存中保存进度。新增测试检查正式存档、备份、临时文件及普通会话写回，并覆盖非法数字和关卡边界。
- 移除特殊敌人碰撞探测中的未初始化读取，补测材质 2。分开统计预加载和当前活跃的云对象。
- 加强存档错误处理、FLAC 解码器所有权和长度校验。Windows 窗口构造失败时也会释放已取得的资源。
- CMake 仅在存在 `shin_progress` 时注册依赖它的测试。部分测试改用传入的素材路径。根据现有实现校正了水弹类型、云边界、飞行敌人首帧、第二关 Boss 出招时间和对话结束状态的测试。对应玩法与时序未调整。

## 复现编译与测试

在仓库根目录执行。验证环境为 macOS arm64、Apple Clang 21.0.0、CMake 4.5.1。需要 Xcode 命令行工具。首次获取 SDL2 2.30.11 和 SDL2_mixer 2.8.1 需要联网。

### macOS 双架构构建

```sh
cmake -S . -B build/macos-universal -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES='arm64;x86_64' -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 \
  -DSHIN_BUILD_PORTABLE=ON -DSHIN_FETCH_SDL=ON -DSHIN_ASSET_FILE:FILEPATH=
cmake --build build/macos-universal --parallel 8
ctest --test-dir build/macos-universal -j4 --output-on-failure
lipo -archs build/macos-universal/platforms/desktop/SHIN.app/Contents/MacOS/SHIN
```

上述步骤只编译和检查应用。需要复制素材并临时签名时，参阅[桌面打包说明](../platforms/desktop/README.md)。

### 本机素材回归与运行时检测

确保 `assets/RESOURCE.RES` 和同目录下的 `RESOURCE/` 音频素材可用。若只看到 20 项基础测试，先检查素材路径和 CMake 缓存。

```sh
cmake -S . -B build/review/fixed -DCMAKE_BUILD_TYPE=Release \
  -DSHIN_BUILD_PORTABLE=OFF -DSHIN_ASSET_FILE="$PWD/assets/RESOURCE.RES" \
  -DCMAKE_CXX_FLAGS_RELEASE='-O1 -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer'
cmake --build build/review/fixed --parallel 8
ctest --test-dir build/review/fixed -j4 --timeout 240 --output-on-failure
```

另行运行以下 5 项，失败时停止并检查输出。

```sh
(
  set -e
  for name in menu_idle_timing truecolor_surface interface_music_cache; do
    "build/review/fixed/${name}_test"
  done
  for name in rolling_stone_timing cinematic_framing; do
    "build/review/fixed/${name}_test" "$PWD/assets/RESOURCE.RES"
  done
)
```

## 未完成验证和后续工作

按建议优先级排列。

1. **Windows x64**。用 MSVC 编译 Release，验证正常启动、退出和重复创建窗口。模拟 GetDC、像素格式设置、OpenGL 上下文创建失败，检查窗口、设备上下文和 GPU 资源是否释放。
2. **macOS 实机**。在 Apple Silicon 和 Intel 上分别启动打包后的应用。用隔离存档验证正常通关后重启可读，调试通关和解锁奖励后原进度不变。检查手柄、全屏、音频切换、七关流程及小游戏。此次未做整机通关、打包签名或公证验证。
3. **其他平台**。Linux、iOS/iPadOS、Android、HarmonyOS NEXT、Switch、3DS 均未重新编译本轮改动。优先检查共享代码的工具链兼容性，再验证触控、后台恢复、存档与音频。
4. **测试和质量检查**。将独立测试和 FLAC 读取检查接入 CI，补充截断音频、分配失败及存档写入失败测试。对照实际游戏表现复核已调整的时序断言。桌面入口及其包含文件在 `-Wall -Wextra -Wpedantic -Wshadow` 下仍有 47 条警告，主要是未使用变量、参数和变量遮蔽。逐项核对后清理，保留有副作用的调用。
