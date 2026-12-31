# Digit Picker — AI Passport 单机翻数字小应用

为 FoloToy AI Passport(ESP32-C3,240x320 竖屏)写的单机小应用。屏幕中央显示一个
0 到 9 的数字,上键加 1、下键减 1,到边界自动循环;确定键不做动作。不联网、不发声。

## 玩法

- 上键(Up):数字加 1,9 之后回到 0。
- 下键(Down):数字减 1,0 之后回到 9。
- 确定键(OK):本版本不做任何动作。
- 右上角显示当前电量百分比。

## 目录结构

```
main/
  digit_model.c/.h   纯规则:0–9 上下循环(不依赖硬件,可在电脑上测)
  digit_app.c/.h      控制器:串起按键、模型和画面
  main.c              启动入口:初始化 I2C、屏幕、电量、按键
  key_guard.h         深睡按键唤醒后的按键动作守卫
tests/
  test_digit_model.c  纯逻辑宿主测试
tools/
  host_tests.sh       电脑上跑逻辑测试的脚本
  validate.sh         --static 跑宿主测试;--firmware 编译合并固件
  verify_firmware.py  合并镜像布局校验
  archive_firmware.py 固件产物归档
```

## 在电脑上跑逻辑测试(不需要开发板)

```
sh tools/host_tests.sh
```

## 编译固件(需要 ESP-IDF 5.5.3)

```
. $IDF_PATH/export.sh
idf.py set-target esp32c3
idf.py build
```

编译产物在 `build/FoloToy-AI-Passport.bin`;合并后的整包镜像由
`tools/validate.sh --firmware` 生成到 `build/FoloToy-AI-Passport-full.bin`。

## 在 GitHub Actions 里编译

仓库自带两条流程:

- `Static checks`:在普通 Linux 上跑纯逻辑宿主测试。
- `Firmware checks`:用 ESP-IDF 5.5.3 编译 esp32c3 固件,校验并上传整包镜像作为产物。

## 烧录到设备

在 Chrome 或 Edge 里打开 FoloToy 官方网页刷机工具
(https://ai-passport.folotoy.com/tools/web-flasher/ ),连接设备后选择编译出的
整包 bin 文件烧录即可;Safari 和内置网页视图弹不出系统文件选择框,请用独立浏览器。
