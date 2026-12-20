# iOS 和 iPadOS

iPhone 和 iPad 共用一个 ARM64 IPA，最低部署版本为 15.0。GitHub 提供未签名包，安装前需要使用自己的证书和适用的描述文件重新签名。模拟器需要单独编译。

## 本地开发签名

在 Mac 上安装 Xcode 和 CMake，在 Xcode 中登录开发账号并配对设备。从仓库根目录运行以下命令，把示例值替换为自己的开发团队 ID 和真机 UDID。

```sh
xcrun devicectl list devices
export SHIN_IOS_TEAM="TEAM_ID"
export SHIN_IOS_DEVICE="DEVICE_UDID"
bash platforms/ios/build.sh
xcrun devicectl device install app --device "$SHIN_IOS_DEVICE" build/ios/platforms/desktop/Release-iphoneos/SHIN.app
```

若应用标识已被占用，请先在 `bundle.cmake` 中调整 `XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER`。更换标识会创建独立的应用数据目录。

`build/dist` 下的 `development.ipa` 仅供签名覆盖的设备使用，包含设备信息，请勿公开上传。发布时使用 `unsigned.ipa`。游戏从菜单退出时会在清理资源后主动结束进程，供本地开发版使用。
