# Android 0.3.28

- 交付包切换到优化的 Release 构建（原 0.3.27 为 Debug），沿用本机调试签名以支持覆盖安装。
- Manifest 固定 landscape；重写 SDLActivity.setOrientationBis，防止 SDL 重新切换方向。
- 移除 GLES 每帧 CPU 颜色通道交换，改为 GLES3 纹理 swizzle；保留三种 GPU 放大模式。
- 触控覆盖层按可见按键状态缓存，未变化时不生成和上传 960x540 位图；独立纹理避免和显示模式提示互相重分配。
- 触控状态测试、GLES3 三模式颜色/透明混合/缓存重用、移动宿主菜单启动检查通过。未验证安卓实机帧率。
