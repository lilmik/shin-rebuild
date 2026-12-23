# SHIN 3DS 0.4.0 测试版

## 运行

把 `SHIN_3DS_0.4.0.3dsx` 复制到 SD 卡的 `/3ds/SHIN/` 目录，通过 Homebrew Launcher 打开，也可以在 Azahar 中直接打开。支持安装自制应用的环境可使用 `SHIN_3DS_0.4.0.cia`。安装版的 Title ID 为 `000400000F5B3600`，内部版本号为 64。两个版本都内置图标、音乐、音效和图像资源。游戏使用上屏 400×240 的二维画面，下屏显示按键提示。

游戏通过 [OpenDSP](https://github.com/Cellenseres/OpenDSP/blob/5629b9108aa479180bc54d9f4a42cfa1466b4b59/docs/GUIDE.md) 加载内置的开源 DSP 固件，用 NDSP 接口混音，无需另备 `dspfirm.cdc`。许可文本保存在 RomFS 的 `licenses.txt`。下屏显示 `Audio unavailable (OpenDSP)` 时，音频初始化或缓冲区分配失败，游戏仍可静音运行。

进度写入 `/3ds/SHIN/progress.dat`。首次无存档时仅开放第一关，主线通关和实际进入小游戏后逐步解锁。覆盖更新时请保留此目录中的存档和 `gameplay.ini`。运行异常时可检查同目录的 `error.log`。

| 按键 | 功能 |
|---|---|
| 十字键、圆盘 | 移动、菜单选择、举旗等 |
| A | 菜单确认、跳过关前演出、小游戏动作 |
| B | 关卡跳跃、公鸡飞行时拍翅、菜单返回 |
| Y | 空格键动作、选关页切换小游戏、跳过关前演出 |
| START | 确认、道具栏、剧情对话 |
| SELECT | 返回选关或上级菜单 |
| X | 退出小游戏 |
| L | 打开或关闭上屏金手指弹窗。方向键选择或调整，A 确认，B 返回 |
| R | 切换平滑和像素显示，暂停时暂不切换 |

## 构建

从项目根目录使用 Windows x64 PowerShell 运行。需要 Git、Python、Docker Desktop 的 Linux 容器模式和项目的 assets 目录。首次构建获取指定提交的 OpenDSP、makerom 0.19.0 和 bannertool 1.2.3，校验 bannertool 的 SHA-256。脚本从固定提交编译 makerom，消除工具自身版本宏与游戏次版本索引的重名冲突。

```powershell
python -m pip install --target build/ctr-tools Pillow==11.3.0 imageio-ffmpeg==0.6.0
./platforms/3ds/build.ps1
```

仅生成 3DSX 时，也可在安装 devkitARM、libctru、3dstools 的环境依次运行以下命令。已有指定提交的源码时跳过 Git 步骤。

```sh
git clone https://github.com/Cellenseres/OpenDSP.git build/ctr/OpenDSP
git -C build/ctr/OpenDSP checkout --detach 5629b9108aa479180bc54d9f4a42cfa1466b4b59
python3 platforms/3ds/prepare.py
make -j4 -f platforms/3ds/Makefile package
python3 platforms/3ds/verify.py
```

`prepare.py` 在打包时将 14 首 BGM 转成 32 kHz 立体声 IMA ADPCM，将 193 个音效与语音转成 22.05 kHz 单声道有符号 PCM16 小端数据。音乐文件保留独立的 1024 字节 IMA WAV 数据块，去掉 RIFF 头。运行时依次解码为立体声 PCM16，8 个缓冲区合计约 1.02 秒。音效使用另外 8 个按需分配的播放通道。

原始地图和精灵保留逻辑尺寸。贴图按场景读取，视口 800×480，平滑模式按 2×2 像素平均后输出 RGB565，像素模式直接采样。开屏图片离线缩到 216×216。源素材不变。打包目录位于 `build/ctr/romfs`。运行 `python platforms/3ds/verify.py --cia` 可逐项对照两个包的 RomFS，并验证 CIA 的内容摘要、标题 ID、图标和横幅。

## 测试

以下命令仅供 Linux 主机运行，验证各关初始画面、降采样、全部音乐数据块。

```sh
g++ -std=c++17 -O1 -fwrapv -DSHIN_HANDHELD -DSHIN_STREAM_ARCHIVE -Isrc platforms/3ds/check.cpp $(ls src/game/*.cpp | grep -v verify_) -o build/ctr/check
build/ctr/check
```

已在 Azahar 的 Old 3DS 配置下使用临时进度分别进入 7 个主关和 5 个小游戏，并通过模拟器的 HLE 音频接口检测输出。测试范围不包括全流程通关和实机性能。
