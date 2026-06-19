# DS5Dongle 配置管理器

基于 wxWidgets 的跨平台桌面配置管理应用，用于 DS5Dongle 固件。

## 项目简介

DS5Dongle 将树莓派 Pico2W 转换为 DualSense 手柄的无线蓝牙桥接器。本应用提供图形化界面来管理设备的所有配置选项。

## 功能特性

- ✅ 自动检测并连接 DS5Dongle 设备
- ✅ 管理所有 15 个配置选项（音频、触觉、控制器、电源等）
- ✅ 保存配置到设备闪存
- ✅ 实时显示设备状态（RSSI、音频流状态）
- ✅ 横向紧凑布局，降低窗口高度
- ✅ 国际化支持（中文/英文）
- ✅ Tooltip 功能说明

## 依赖安装

### macOS

```bash
brew install wxwidgets hidapi nlohmann-json cmake
```

### Ubuntu/Debian

```bash
sudo apt-get install libwxgtk3.2-dev libhidapi-dev nlohmann-json3-dev cmake build-essential
```

### Windows

使用 vcpkg：

```powershell
vcpkg install wxwidgets hidapi nlohmann-json
```

## 构建

```bash
cd /Users/awalol/Code/ds5dongle-app
mkdir build && cd build
cmake ..
cmake --build .
```

## 运行

```bash
# macOS/Linux
./ds5dongle-config

# Windows
ds5dongle-config.exe
```

## Linux udev 规则

在 Linux 上需要添加 udev 规则以访问 HID 设备：

创建 `/etc/udev/rules.d/99-ds5dongle.rules`：

```
SUBSYSTEM=="hidraw", ATTRS{idVendor}=="054c", ATTRS{idProduct}=="0ce6", MODE="0666"
SUBSYSTEM=="hidraw", ATTRS{idVendor}=="054c", ATTRS{idProduct}=="0df2", MODE="0666"
```

然后重新加载规则：

```bash
sudo udevadm control --reload-rules
sudo udevadm trigger
```

## 配置结构同步

本应用的 `Config_body` 结构必须与固件保持同步：

- 固件文件：`/Users/awalol/Code/DS5Dongle/src/config.h`
- 应用文件：`include/Config.h`

当固件配置结构更新时，需要手动同步这两个文件。

## 项目结构

```
ds5dongle-app/
├── CMakeLists.txt          # CMake 构建配置
├── README.md               # 本文件
├── PLAN.md                 # 详细实现计划
├── include/                # 公共头文件
│   ├── Config.h
│   ├── HIDProtocol.h
│   ├── DeviceInfo.h
│   └── I18n.h
├── src/                    # 源代码
│   ├── main.cpp
│   ├── MainFrame.cpp/h
│   ├── ConfigPanel.cpp/h
│   ├── StatusPanel.cpp/h
│   ├── DeviceManager.cpp/h
│   ├── ConfigModel.cpp/h
│   └── I18n.cpp
├── i18n/                   # 翻译文件
│   ├── zh_CN.json
│   └── en_US.json
└── resources/              # 资源文件
    └── app.icns/ico
```

## 开发计划

详细的实现计划请参阅 [PLAN.md](PLAN.md)。

## 许可证

待定

## 相关项目

- [DS5Dongle 固件](https://github.com/awalol/DS5Dongle) - 树莓派 Pico2W 固件
