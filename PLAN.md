# DS5Dongle 配置管理器 - wxWidgets 实现计划

## 背景

为 DS5Dongle 固件创建一个基于 wxWidgets 的跨平台桌面配置管理应用。DS5Dongle 将树莓派 Pico2W 转换为 DualSense 手柄的无线蓝牙桥接器，通过 USB HID 特性报告管理配置。

## 项目目标

1. 自动检测并连接 DS5Dongle 设备
2. 读取和修改所有 15 个配置选项
3. 保存配置到设备闪存
4. 显示固件版本和实时设备状态（RSSI、音频流状态）
5. 提供友好的横向布局 UI，降低窗口高度

## 配置结构（19 字节）

```cpp
struct __attribute__((packed)) Config_body {
    uint8_t config_version;      // 版本 5
    float haptics_gain;          // [1.0, 2.0]
    uint8_t speaker_volume;      // [0, 127]
    uint8_t headset_volume;      // [0, 127]
    uint8_t speaker_gain;        // [0, 7]
    uint8_t inactive_time;       // [0, 60] 分钟，0=禁用
    uint8_t disable_pico_led;    // bool
    uint8_t polling_rate_mode;   // 0=250Hz, 1=500Hz, 2=实时
    uint8_t audio_buffer_length; // [16, 128]
    uint8_t controller_mode;     // 0=DS5, 1=DSE, 2=自动
    uint8_t enable_usb_sn;       // bool
    uint8_t ps_shortcut_enabled; // bool
    uint8_t disable_mic;         // bool
    uint8_t disable_speaker;     // bool
    uint8_t enable_wake;         // bool
};
```

## HID 通信协议

- **报告 0xF6** (SET)：发送命令
  - `buffer[0] = 0x01` + Config_body：更新内存配置
  - `buffer[0] = 0x02`：保存到闪存
  - `buffer[0] = 0x03`：USB 重新连接
  
- **报告 0xF7** (GET)：读取当前配置（返回 19 字节 Config_body）
  
- **报告 0xF8** (GET)：获取固件版本字符串
  
- **报告 0xF9** (GET)：获取实时状态
  - `buffer[0]`：RSSI 值（int8_t，-128 到 0）
  - `buffer[1]`：音频状态（bit 7=有效标记，bit 0=麦克风活动，bit 1=扬声器活动）

## 项目结构

```
/Users/awalol/Code/ds5dongle-app/
├── CMakeLists.txt
├── README.md
├── include/
│   ├── Config.h           # Config_body 结构（从固件镜像）
│   ├── HIDProtocol.h      # HID 报告 ID 和命令常量
│   └── DeviceInfo.h       # USB VID/PID 定义
├── src/
│   ├── main.cpp
│   ├── MainFrame.cpp/h    # 主窗口
│   ├── ConfigPanel.cpp/h  # 配置编辑面板（右侧）
│   ├── StatusPanel.cpp/h  # 状态显示面板（左侧）
│   ├── DeviceManager.cpp/h # HID 通信层
│   └── ConfigModel.cpp/h   # 配置数据模型
└── resources/
    └── app.icns/ico
```

## UI 布局设计（横向）

```
┌────────────────────────────────────────────────────────────────────────────┐
│ DS5Dongle 配置管理器                                            [_][□][×] │
├────────────────────────────────────────────────────────────────────────────┤
│ 文件(F)  设备(D)  帮助(H)                                                  │
├────────────────────────────────────────────────────────────────────────────┤
│ ┌──────────────────────┐ ┌───────────────────────────────────────────┐   │
│ │ 状态信息             │ │ 配置设置                                  │   │
│ │                      │ │                                           │   │
│ │ ● 已连接             │ │ ┌─ 音频 ────────────────────────────┐   │   │
│ │ 固件: v1.0.0         │ │ │ 扬声器音量 [━━━━━━━━━] 100       │   │   │
│ │                      │ │ │ 耳机音量   [━━━━━━━━━] 100       │   │   │
│ │ RSSI: [████░] -45dBm │ │ │ 扬声器增益 [━━] 2 (0-7)          │   │   │
│ │                      │ │ │ 音频缓冲   [━━━━━] 64 (16-128)   │   │   │
│ │ 麦克风:  ● 活动      │ │ └────────────────────────────────────┘   │   │
│ │ 扬声器:  ○ 未使用    │ │                                           │   │
│ │                      │ │ ┌─ 触觉反馈 ─────────────────────────┐   │   │
│ │                      │ │ │ 触觉增益   [━━━━] 1.0 (1.0-2.0)  │   │   │
│ │                      │ │ └────────────────────────────────────┘   │   │
│ │                      │ │                                           │   │
│ │                      │ │ ┌─ 控制器 ──────────────────────────┐   │   │
│ │                      │ │ │ 轮询率:     [500Hz ▼]             │   │   │
│ │                      │ │ │ 控制器模式: [自动 ▼]              │   │   │
│ │                      │ │ └────────────────────────────────────┘   │   │
│ │                      │ │                                           │   │
│ │ [读取配置]           │ │ ┌─ 功能开关 ────────────────────────┐   │   │
│ │ [保存到设备]         │ │ │ □ 禁用LED    □ USB序列号          │   │   │
│ │ [恢复默认]           │ │ │ □ PS快捷键   □ 禁用麦克风         │   │   │
│ │                      │ │ │ □ 禁用扬声器 □ USB唤醒            │   │   │
│ │                      │ │ └────────────────────────────────────┘   │   │
│ │                      │ │                                           │   │
│ │                      │ │ ┌─ 电源管理 ────────────────────────┐   │   │
│ │                      │ │ │ 自动断开: [30▼] 分钟              │   │   │
│ │                      │ │ └────────────────────────────────────┘   │   │
│ └──────────────────────┘ └───────────────────────────────────────────┘   │
├────────────────────────────────────────────────────────────────────────────┤
│ 就绪                                                                      │
└────────────────────────────────────────────────────────────────────────────┘
```

**功能说明方式**：使用 **Tooltip（悬停提示）**

**优点**：
- 简洁美观，不占用界面空间
- 标准的桌面应用交互方式
- wxWidgets 原生支持（`SetToolTip()` 方法）
- 可显示多行详细说明

**示例 tooltip 内容**：
- **扬声器音量**：控制器内置扬声器的音量大小（0-127）
- **扬声器增益**：音频前置增益，提高较小音量时的输出（0-7，默认2）
- **音频缓冲区**：音频缓冲区大小，较大值增加延迟但更稳定（16-128）
- **触觉增益**：触觉反馈强度倍率（1.0-2.0，默认1.0）
- **轮询率**：USB 轮询频率，越高延迟越低但CPU占用越高
- **禁用LED**：关闭 Pico 板载 LED 指示灯
- **PS快捷键**：将 PS 按钮映射为 Xbox Game Bar 快捷键
- **自动断开**：无活动时自动断开蓝牙连接的时间（分钟）

**窗口尺寸**：约 850x450px（紧凑型横向布局）
- 左侧 30%：状态监控
- 右侧 70%：配置编辑

## 核心类设计

### DeviceManager（HID 通信层）

```cpp
class DeviceManager {
public:
    bool detectDevice();
    bool connect();
    void disconnect();
    bool isConnected() const;
    
    // HID 操作
    bool readConfig(Config_body& config);
    bool writeConfig(const Config_body& config);
    bool saveToFlash();
    bool getFirmwareVersion(std::string& version);
    bool getRSSI(int8_t& rssi);
    bool getAudioStatus(bool& micActive, bool& speakerActive);
    
private:
    hid_device* m_device;
    std::mutex m_mutex;
};
```

**关键实现**：
- 使用 hidapi 库
- VID: 0x054C, PID: 0x0CE6 (DualSense) 或 0x0DF2 (DualSense Edge)
- 所有操作线程安全
- 超时设置：1000ms

### ConfigModel（配置数据模型）

```cpp
class ConfigModel {
public:
    const Config_body& getConfig() const;
    void setConfig(const Config_body& config);
    bool validateAndFix();
    
    // 单字段访问（带验证）
    bool setHapticsGain(float value);
    bool setSpeakerVolume(uint8_t value);
    // ... 其他字段
    
    bool isDirty() const;
    void markClean();
    
private:
    Config_body m_config;
    bool m_dirty;
};
```

### MainFrame（主窗口）

```cpp
class MainFrame : public wxFrame {
public:
    MainFrame();
    
private:
    ConfigPanel* m_configPanel;
    StatusPanel* m_statusPanel;
    DeviceManager* m_deviceManager;
    ConfigModel* m_configModel;
    
    wxTimer* m_statusTimer;  // 每 1 秒更新状态
    wxTimer* m_detectTimer;  // 每 2 秒检测设备
    
    void OnRefresh(wxCommandEvent& event);
    void OnSave(wxCommandEvent& event);
    void OnReset(wxCommandEvent& event);
    void OnStatusTimer(wxTimerEvent& event);
};
```

## 数据流

### 启动流程
1. 初始化 wxWidgets 和 hidapi
2. 创建 MainFrame → DeviceManager → ConfigModel
3. 启动设备检测定时器
4. 检测到设备 → 自动连接并读取配置
5. 启动状态更新定时器

### 保存配置流程
1. 用户修改 UI → ConfigModel 标记 dirty
2. 点击"保存到设备"
3. ConfigPanel.validate() → 验证所有字段
4. ConfigPanel.saveToModel() → 更新 ConfigModel
5. DeviceManager.writeConfig() → 发送 HID 报告 0xF6 (命令 0x01)
6. DeviceManager.saveToFlash() → 发送 HID 报告 0xF6 (命令 0x02)
7. 显示成功消息

## HID 通信实现

### 读取配置（0xF7）

```cpp
bool DeviceManager::readConfig(Config_body& config) {
    std::lock_guard<std::mutex> lock(m_mutex);
    uint8_t buffer[64] = {0};
    int res = hid_get_feature_report(m_device, 0xF7, buffer, sizeof(Config_body));
    if (res != sizeof(Config_body)) return false;
    memcpy(&config, buffer, sizeof(Config_body));
    return true;
}
```

### 写入配置（0xF6 + 0x01）

```cpp
bool DeviceManager::writeConfig(const Config_body& config) {
    std::lock_guard<std::mutex> lock(m_mutex);
    uint8_t buffer[64] = {0};
    buffer[0] = 0xF6;  // 报告 ID
    buffer[1] = 0x01;  // 命令：更新配置
    memcpy(buffer + 2, &config, sizeof(Config_body));
    return hid_send_feature_report(m_device, buffer, 2 + sizeof(Config_body)) > 0;
}
```

### 保存到闪存（0xF6 + 0x02）

```cpp
bool DeviceManager::saveToFlash() {
    std::lock_guard<std::mutex> lock(m_mutex);
    uint8_t buffer[2] = {0xF6, 0x02};
    return hid_send_feature_report(m_device, buffer, 2) > 0;
}
```

### 获取状态（0xF9）

```cpp
bool DeviceManager::getAudioStatus(bool& micActive, bool& speakerActive) {
    std::lock_guard<std::mutex> lock(m_mutex);
    uint8_t buffer[64] = {0};
    int res = hid_get_feature_report(m_device, 0xF9, buffer, 2);
    if (res >= 2 && (buffer[1] & 0x80)) {  // 检查有效标记
        micActive = (buffer[1] & 0x01) != 0;
        speakerActive = (buffer[1] & 0x02) != 0;
        return true;
    }
    return false;
}
```

## 构建系统

### CMakeLists.txt

```cmake
cmake_minimum_required(VERSION 3.16)
project(DS5DongleConfig VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(wxWidgets 3.2 REQUIRED COMPONENTS core base)
find_package(PkgConfig REQUIRED)
pkg_check_modules(HIDAPI REQUIRED hidapi)

include(${wxWidgets_USE_FILE})

set(SOURCES
    src/main.cpp
    src/MainFrame.cpp
    src/ConfigPanel.cpp
    src/StatusPanel.cpp
    src/DeviceManager.cpp
    src/ConfigModel.cpp
)

add_executable(ds5dongle-config ${SOURCES})

target_include_directories(ds5dongle-config PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
    ${HIDAPI_INCLUDE_DIRS}
)

target_link_libraries(ds5dongle-config
    ${wxWidgets_LIBRARIES}
    ${HIDAPI_LIBRARIES}
)

if(APPLE)
    set_target_properties(ds5dongle-config PROPERTIES
        MACOSX_BUNDLE TRUE
    )
elseif(WIN32)
    target_link_libraries(ds5dongle-config setupapi)
endif()
```

### 依赖安装

**macOS**: `brew install wxwidgets hidapi`
**Ubuntu**: `sudo apt-get install libwxgtk3.2-dev libhidapi-dev`
**Windows**: 使用 vcpkg: `vcpkg install wxwidgets hidapi`

### 构建

```bash
cd /Users/awalol/Code/ds5dongle-app
mkdir build && cd build
cmake ..
cmake --build .
```

## 关键实现细节

### Config.h 同步

`Config_body` 结构必须与固件 `/Users/awalol/Code/DS5Dongle/src/config.h` 完全同步。

**验证机制**：
```cpp
static_assert(sizeof(Config_body) == 19, "Config_body must be 19 bytes");
```

**推荐方案**：在项目 README 中记录固件版本依赖，定期手动同步。

### 浮点数处理

`haptics_gain` 是唯一的浮点字段，使用 memcpy 避免严格别名问题：

```cpp
float haptics_gain;
memcpy(&haptics_gain, &config_body.haptics_gain, sizeof(float));
```

### 结构体对齐

确保跨平台一致：

```cpp
#ifdef _MSC_VER
    #pragma pack(push, 1)
    struct Config_body { ... };
    #pragma pack(pop)
#else
    struct __attribute__((packed)) Config_body { ... };
#endif
```

### Linux udev 规则

创建 `/etc/udev/rules.d/99-ds5dongle.rules`：

```
SUBSYSTEM=="hidraw", ATTRS{idVendor}=="054c", ATTRS{idProduct}=="0ce6", MODE="0666"
SUBSYSTEM=="hidraw", ATTRS{idVendor}=="054c", ATTRS{idProduct}=="0df2", MODE="0666"
```

然后：`sudo udevadm control --reload-rules && sudo udevadm trigger`

## 错误处理

- **设备未连接**：显示"未连接"，禁用所有控件，继续轮询检测
- **通信超时**：显示错误对话框，标记设备断开，重新检测
- **验证失败**：实时高亮无效输入（红色背景），保存前弹出错误列表
- **闪存保存失败**：显示警告，建议重试

## 实现计划

### 阶段 1：核心通信（1-2 周）
- 项目结构和 CMake
- DeviceManager 和 HID 通信
- ConfigModel 和验证
- 命令行测试工具

### 阶段 2：UI 实现（2-3 周）
- MainFrame 框架
- StatusPanel（左侧）
- ConfigPanel（右侧）
- 事件处理和数据绑定

### 阶段 3：完善（1 周）
- 定时器和实时状态
- 错误处理
- 跨平台测试

### 阶段 4：文档和发布（1 周）
- 用户文档
- 构建说明
- 打包发布

## 验证清单

- [ ] 设备自动检测和连接
- [ ] 读取配置并正确显示所有 15 个字段
- [ ] 修改配置后保存成功
- [ ] 重启设备后配置保持
- [ ] RSSI 和音频状态实时更新
- [ ] 输入验证正确工作
- [ ] 错误处理优雅
- [ ] 跨平台构建和运行

## 总结

本计划设计了一个横向布局、紧凑型的 wxWidgets 桌面应用，用于管理 DS5Dongle 配置。关键特性：

1. **横向布局**：左侧状态监控，右侧配置编辑，降低窗口高度
2. **完整的 HID 协议**：实现固件的 4 个特性报告（0xF6-0xF9）
3. **无需 CRC32**：固件自动处理 CRC32 计算
4. **跨平台**：支持 Windows、macOS、Linux
5. **清晰架构**：UI、业务逻辑、通信层分离
6. **健壮错误处理**：优雅处理所有失败场景

**关键文件位置**：
- 固件配置结构：`/Users/awalol/Code/DS5Dongle/src/config.h`
- 应用目录：`/Users/awalol/Code/ds5dongle-app/`（待创建）

**下一步**：创建项目结构并开始实现 DeviceManager 和 HID 通信层。

## Tooltip 实现

所有配置控件都应添加 tooltip，在用户悬停时显示功能说明。

### wxWidgets 实现

```cpp
// 示例：为滑块添加 tooltip
m_speakerVolumeSlider->SetToolTip("控制器内置扬声器的音量大小（0-127）");
m_speakerGainSlider->SetToolTip("音频前置增益，提高较小音量时的输出（0-7，默认2）");
m_audioBufferSlider->SetToolTip("音频缓冲区大小，较大值增加延迟但更稳定（16-128）");
m_hapticsGainSlider->SetToolTip("触觉反馈强度倍率（1.0-2.0，默认1.0）");

// 为下拉框添加 tooltip
m_pollingRateChoice->SetToolTip("USB 轮询频率\n250Hz: 低CPU占用\n500Hz: 平衡（推荐）\n实时: 最低延迟但CPU占用高");
m_controllerModeChoice->SetToolTip("控制器类型\nDS5: 标准 DualSense\nDSE: DualSense Edge\n自动: 自动检测（推荐）");

// 为复选框添加 tooltip
m_disablePicoLED->SetToolTip("关闭 Pico 板载 LED 指示灯");
m_enableUSBSN->SetToolTip("启用 USB 序列号，用于区分多个设备");
m_psShortcut->SetToolTip("将 PS 按钮映射为 Windows Xbox Game Bar 快捷键");
m_disableMic->SetToolTip("禁用控制器麦克风输入");
m_disableSpeaker->SetToolTip("禁用控制器扬声器/耳机输出");
m_enableWake->SetToolTip("按下 PS 按钮时唤醒休眠的主机（USB Remote Wakeup）");

// 为自动断开添加 tooltip
m_inactiveTimeSpin->SetToolTip("无活动时自动断开蓝牙连接的时间（分钟）\n设置为 0 禁用自动断开");
```

### 完整 Tooltip 列表

| 控件 | Tooltip 文本 |
|------|-------------|
| 扬声器音量 | 控制器内置扬声器的音量大小（0-127） |
| 耳机音量 | 耳机插孔输出音量（0-127） |
| 扬声器增益 | 音频前置增益，提高较小音量时的输出（0-7，默认2） |
| 音频缓冲区 | 音频缓冲区大小，较大值增加延迟但更稳定（16-128） |
| 触觉增益 | 触觉反馈强度倍率（1.0-2.0，默认1.0） |
| 轮询率 | USB 轮询频率<br>250Hz: 低CPU占用<br>500Hz: 平衡（推荐）<br>实时: 最低延迟但CPU占用高 |
| 控制器模式 | 控制器类型<br>DS5: 标准 DualSense<br>DSE: DualSense Edge<br>自动: 自动检测（推荐） |
| 禁用LED | 关闭 Pico 板载 LED 指示灯 |
| USB序列号 | 启用 USB 序列号，用于区分多个设备 |
| PS快捷键 | 将 PS 按钮映射为 Windows Xbox Game Bar 快捷键 |
| 禁用麦克风 | 禁用控制器麦克风输入 |
| 禁用扬声器 | 禁用控制器扬声器/耳机输出 |
| USB唤醒 | 按下 PS 按钮时唤醒休眠的主机（USB Remote Wakeup） |
| 自动断开 | 无活动时自动断开蓝牙连接的时间（分钟）<br>设置为 0 禁用自动断开 |


## 菜单栏设计

### 文件 (File)
- **导出配置...** - 将当前配置保存为 JSON 文件
- **导入配置...** - 从 JSON 文件加载配置
- **分隔线**
- **退出** (Ctrl+Q / Cmd+Q) - 关闭应用程序

### 设备 (Device)
- **连接设备** (Ctrl+C / Cmd+C) - 手动连接设备
- **断开设备** (Ctrl+D / Cmd+D) - 断开当前设备
- **刷新设备列表** (F5) - 重新扫描 USB 设备
- **分隔线**
- **重启到 BOOTSEL 模式** - 将设备重启到固件更新模式（触发 USB 重连命令）

### 帮助 (Help)
- **查看文档** (F1) - 打开在线文档（浏览器）
- **检查更新...** - 检查应用程序更新
- **分隔线**
- **关于 DS5Dongle 配置器...** - 显示版本信息和许可证

### 菜单实现示例

```cpp
void MainFrame::CreateMenuBar() {
    wxMenuBar* menuBar = new wxMenuBar;
    
    // 文件菜单
    wxMenu* fileMenu = new wxMenu;
    fileMenu->Append(wxID_OPEN, "导入配置...\tCtrl+O", "从文件导入配置");
    fileMenu->Append(wxID_SAVE, "导出配置...\tCtrl+S", "保存配置到文件");
    fileMenu->AppendSeparator();
    fileMenu->Append(wxID_EXIT, "退出\tCtrl+Q", "退出应用程序");
    menuBar->Append(fileMenu, "文件(&F)");
    
    // 设备菜单
    wxMenu* deviceMenu = new wxMenu;
    deviceMenu->Append(ID_CONNECT, "连接设备\tCtrl+C", "手动连接设备");
    deviceMenu->Append(ID_DISCONNECT, "断开设备\tCtrl+D", "断开当前设备");
    deviceMenu->Append(ID_REFRESH, "刷新设备列表\tF5", "重新扫描 USB 设备");
    deviceMenu->AppendSeparator();
    deviceMenu->Append(ID_BOOTSEL, "重启到 BOOTSEL 模式", "进入固件更新模式");
    menuBar->Append(deviceMenu, "设备(&D)");
    
    // 帮助菜单
    wxMenu* helpMenu = new wxMenu;
    helpMenu->Append(wxID_HELP, "查看文档\tF1", "打开在线文档");
    helpMenu->Append(ID_CHECK_UPDATE, "检查更新...", "检查应用程序更新");
    helpMenu->AppendSeparator();
    helpMenu->Append(wxID_ABOUT, "关于...", "关于此应用程序");
    menuBar->Append(helpMenu, "帮助(&H)");
    
    SetMenuBar(menuBar);
}
```


## 国际化（i18n）支持

### 项目结构更新

```
/Users/awalol/Code/ds5dongle-app/
├── ...
├── i18n/                   # 国际化翻译文件
│   ├── zh_CN.json          # 简体中文
│   ├── en_US.json          # 英文
│   └── ja_JP.json          # 日文（可选）
└── src/
    ├── I18n.cpp/h          # 国际化管理器
    └── ...
```

### 翻译文件格式

#### zh_CN.json（简体中文）

```json
{
  "app": {
    "title": "DS5Dongle 配置管理器",
    "ready": "就绪"
  },
  "menu": {
    "file": "文件",
    "device": "设备",
    "help": "帮助",
    "import_config": "导入配置...",
    "export_config": "导出配置...",
    "exit": "退出",
    "connect": "连接设备",
    "disconnect": "断开设备",
    "refresh": "刷新设备列表",
    "bootsel": "重启到 BOOTSEL 模式",
    "documentation": "查看文档",
    "check_update": "检查更新...",
    "about": "关于..."
  },
  "status": {
    "title": "状态信息",
    "connected": "已连接",
    "disconnected": "未连接",
    "firmware": "固件",
    "rssi": "信号强度 (RSSI)",
    "microphone": "麦克风",
    "speaker": "扬声器",
    "active": "活动",
    "inactive": "未使用",
    "refresh_status": "刷新状态"
  },
  "config": {
    "title": "配置设置",
    "audio_group": "音频",
    "speaker_volume": "扬声器音量",
    "headset_volume": "耳机音量",
    "speaker_gain": "扬声器增益",
    "audio_buffer": "音频缓冲区",
    "haptics_group": "触觉反馈",
    "haptics_gain": "触觉增益",
    "controller_group": "控制器",
    "polling_rate": "轮询率",
    "controller_mode": "控制器模式",
    "features_group": "功能开关",
    "disable_led": "禁用LED",
    "enable_usb_sn": "USB序列号",
    "ps_shortcut": "PS快捷键",
    "disable_mic": "禁用麦克风",
    "disable_speaker": "禁用扬声器",
    "enable_wake": "USB唤醒",
    "power_group": "电源管理",
    "inactive_time": "自动断开",
    "minutes": "分钟",
    "read_config": "读取配置",
    "save_config": "保存到设备",
    "reset_defaults": "恢复默认"
  },
  "tooltip": {
    "speaker_volume": "控制器内置扬声器的音量大小（0-127）",
    "headset_volume": "耳机插孔输出音量（0-127）",
    "speaker_gain": "音频前置增益，提高较小音量时的输出（0-7，默认2）",
    "audio_buffer": "音频缓冲区大小，较大值增加延迟但更稳定（16-128）",
    "haptics_gain": "触觉反馈强度倍率（1.0-2.0，默认1.0）",
    "polling_rate": "USB 轮询频率\n250Hz: 低CPU占用\n500Hz: 平衡（推荐）\n实时: 最低延迟但CPU占用高",
    "controller_mode": "控制器类型\nDS5: 标准 DualSense\nDSE: DualSense Edge\n自动: 自动检测（推荐）",
    "disable_led": "关闭 Pico 板载 LED 指示灯",
    "enable_usb_sn": "启用 USB 序列号，用于区分多个设备",
    "ps_shortcut": "将 PS 按钮映射为 Windows Xbox Game Bar 快捷键",
    "disable_mic": "禁用控制器麦克风输入",
    "disable_speaker": "禁用控制器扬声器/耳机输出",
    "enable_wake": "按下 PS 按钮时唤醒休眠的主机（USB Remote Wakeup）",
    "inactive_time": "无活动时自动断开蓝牙连接的时间（分钟）\n设置为 0 禁用自动断开"
  },
  "dialog": {
    "error": "错误",
    "warning": "警告",
    "info": "信息",
    "device_not_found": "未找到设备",
    "connection_timeout": "设备通信超时，请检查连接",
    "save_success": "配置已成功保存到设备",
    "save_failed": "保存到闪存失败，配置仅在内存中更新",
    "validation_failed": "配置验证失败",
    "invalid_fields": "以下字段包含无效值："
  }
}
```

#### en_US.json（英文）

```json
{
  "app": {
    "title": "DS5Dongle Configuration Manager",
    "ready": "Ready"
  },
  "menu": {
    "file": "File",
    "device": "Device",
    "help": "Help",
    "import_config": "Import Config...",
    "export_config": "Export Config...",
    "exit": "Exit",
    "connect": "Connect Device",
    "disconnect": "Disconnect Device",
    "refresh": "Refresh Device List",
    "bootsel": "Reboot to BOOTSEL Mode",
    "documentation": "Documentation",
    "check_update": "Check for Updates...",
    "about": "About..."
  },
  "status": {
    "title": "Status Information",
    "connected": "Connected",
    "disconnected": "Disconnected",
    "firmware": "Firmware",
    "rssi": "Signal Strength (RSSI)",
    "microphone": "Microphone",
    "speaker": "Speaker",
    "active": "Active",
    "inactive": "Inactive",
    "refresh_status": "Refresh Status"
  },
  "config": {
    "title": "Configuration Settings",
    "audio_group": "Audio",
    "speaker_volume": "Speaker Volume",
    "headset_volume": "Headset Volume",
    "speaker_gain": "Speaker Gain",
    "audio_buffer": "Audio Buffer",
    "haptics_group": "Haptics",
    "haptics_gain": "Haptics Gain",
    "controller_group": "Controller",
    "polling_rate": "Polling Rate",
    "controller_mode": "Controller Mode",
    "features_group": "Features",
    "disable_led": "Disable LED",
    "enable_usb_sn": "USB Serial Number",
    "ps_shortcut": "PS Shortcut",
    "disable_mic": "Disable Microphone",
    "disable_speaker": "Disable Speaker",
    "enable_wake": "USB Wake",
    "power_group": "Power Management",
    "inactive_time": "Auto Disconnect",
    "minutes": "minutes",
    "read_config": "Read Config",
    "save_config": "Save to Device",
    "reset_defaults": "Reset Defaults"
  },
  "tooltip": {
    "speaker_volume": "Controller built-in speaker volume (0-127)",
    "headset_volume": "Headset jack output volume (0-127)",
    "speaker_gain": "Audio pre-gain, boosts quiet sounds (0-7, default 2)",
    "audio_buffer": "Audio buffer size, larger values increase latency but improve stability (16-128)",
    "haptics_gain": "Haptic feedback intensity multiplier (1.0-2.0, default 1.0)",
    "polling_rate": "USB polling frequency\n250Hz: Low CPU usage\n500Hz: Balanced (recommended)\nReal-time: Lowest latency but high CPU",
    "controller_mode": "Controller type\nDS5: Standard DualSense\nDSE: DualSense Edge\nAuto: Auto-detect (recommended)",
    "disable_led": "Turn off Pico onboard LED indicator",
    "enable_usb_sn": "Enable USB serial number for multiple device identification",
    "ps_shortcut": "Map PS button to Windows Xbox Game Bar shortcut",
    "disable_mic": "Disable controller microphone input",
    "disable_speaker": "Disable controller speaker/headset output",
    "enable_wake": "Wake sleeping host when PS button pressed (USB Remote Wakeup)",
    "inactive_time": "Auto-disconnect Bluetooth after inactivity (minutes)\nSet to 0 to disable"
  },
  "dialog": {
    "error": "Error",
    "warning": "Warning",
    "info": "Information",
    "device_not_found": "Device not found",
    "connection_timeout": "Device communication timeout, please check connection",
    "save_success": "Configuration saved successfully to device",
    "save_failed": "Failed to save to flash, configuration updated in memory only",
    "validation_failed": "Configuration validation failed",
    "invalid_fields": "The following fields contain invalid values:"
  }
}
```

### I18n 管理器实现

#### include/I18n.h

```cpp
#ifndef DS5DONGLE_I18N_H
#define DS5DONGLE_I18N_H

#include <string>
#include <map>
#include <nlohmann/json.hpp>

class I18n {
public:
    static I18n& getInstance();
    
    // 加载语言文件
    bool loadLanguage(const std::string& langCode);
    
    // 获取翻译文本
    std::string tr(const std::string& key) const;
    
    // 设置当前语言
    void setLanguage(const std::string& langCode);
    
    // 获取当前语言
    std::string getCurrentLanguage() const;
    
    // 获取支持的语言列表
    std::vector<std::string> getSupportedLanguages() const;
    
private:
    I18n();
    nlohmann::json m_translations;
    std::string m_currentLang;
    std::string m_i18nPath;
    
    // 解析嵌套的 JSON 键（例如 "menu.file"）
    std::string getNestedValue(const std::string& key) const;
};

// 便捷宏
#define TR(key) I18n::getInstance().tr(key)

#endif // DS5DONGLE_I18N_H
```

#### src/I18n.cpp

```cpp
#include "I18n.h"
#include <fstream>
#include <sstream>

I18n& I18n::getInstance() {
    static I18n instance;
    return instance;
}

I18n::I18n() : m_currentLang("en_US") {
    // 获取 i18n 目录路径（相对于可执行文件）
    m_i18nPath = "./i18n/";
}

bool I18n::loadLanguage(const std::string& langCode) {
    std::string filePath = m_i18nPath + langCode + ".json";
    std::ifstream file(filePath);
    
    if (!file.is_open()) {
        return false;
    }
    
    try {
        file >> m_translations;
        m_currentLang = langCode;
        return true;
    } catch (const std::exception& e) {
        return false;
    }
}

std::string I18n::tr(const std::string& key) const {
    return getNestedValue(key);
}

std::string I18n::getNestedValue(const std::string& key) const {
    std::istringstream ss(key);
    std::string token;
    nlohmann::json current = m_translations;
    
    while (std::getline(ss, token, '.')) {
        if (current.contains(token)) {
            current = current[token];
        } else {
            return key;  // 找不到翻译，返回键名
        }
    }
    
    if (current.is_string()) {
        return current.get<std::string>();
    }
    
    return key;
}

void I18n::setLanguage(const std::string& langCode) {
    loadLanguage(langCode);
}

std::string I18n::getCurrentLanguage() const {
    return m_currentLang;
}

std::vector<std::string> I18n::getSupportedLanguages() const {
    return {"zh_CN", "en_US", "ja_JP"};
}
```

### 使用示例

```cpp
// MainFrame 构造函数中
I18n::getInstance().loadLanguage("zh_CN");  // 或从配置读取

// 设置窗口标题
SetTitle(TR("app.title"));

// 创建菜单
wxMenu* fileMenu = new wxMenu;
fileMenu->Append(wxID_OPEN, TR("menu.import_config"));
fileMenu->Append(wxID_SAVE, TR("menu.export_config"));
fileMenu->AppendSeparator();
fileMenu->Append(wxID_EXIT, TR("menu.exit"));

// 设置 tooltip
m_speakerVolumeSlider->SetToolTip(TR("tooltip.speaker_volume"));

// 显示对话框
wxMessageBox(TR("dialog.save_success"), TR("dialog.info"), wxOK | wxICON_INFORMATION);
```

### 语言选择功能

在菜单栏添加语言切换：

```cpp
// 在"帮助"菜单或"设置"菜单中添加
wxMenu* langMenu = new wxMenu;
langMenu->AppendRadioItem(ID_LANG_ZH_CN, "简体中文");
langMenu->AppendRadioItem(ID_LANG_EN_US, "English");
langMenu->AppendRadioItem(ID_LANG_JA_JP, "日本語");
```

### CMakeLists.txt 更新

```cmake
# 添加 nlohmann/json 依赖
find_package(nlohmann_json 3.11.0 REQUIRED)

target_link_libraries(ds5dongle-config
    ${wxWidgets_LIBRARIES}
    ${HIDAPI_LIBRARIES}
    nlohmann_json::nlohmann_json
)

# 安装 i18n 文件
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/i18n
    DESTINATION ${CMAKE_INSTALL_PREFIX}/share/ds5dongle-config
)
```

### 依赖安装

```bash
# macOS
brew install nlohmann-json

# Ubuntu
sudo apt-get install nlohmann-json3-dev

# Windows (vcpkg)
vcpkg install nlohmann-json
```


## 语言切换入口

### 方案 1：菜单栏中添加"语言"子菜单（推荐）

在菜单栏中添加独立的"语言"菜单或在"帮助"菜单下添加语言选择：

```cpp
void MainFrame::CreateMenuBar() {
    wxMenuBar* menuBar = new wxMenuBar;
    
    // 文件菜单
    wxMenu* fileMenu = new wxMenu;
    // ...
    
    // 设备菜单
    wxMenu* deviceMenu = new wxMenu;
    // ...
    
    // 语言菜单（独立菜单）
    wxMenu* langMenu = new wxMenu;
    langMenu->AppendRadioItem(ID_LANG_ZH_CN, "简体中文");
    langMenu->AppendRadioItem(ID_LANG_EN_US, "English");
    langMenu->AppendRadioItem(ID_LANG_JA_JP, "日本語");
    menuBar->Append(langMenu, "语言(&L)");  // 或根据当前语言显示 "Language"
    
    // 帮助菜单
    wxMenu* helpMenu = new wxMenu;
    // ...
    
    SetMenuBar(menuBar);
    
    // 设置当前语言的选中状态
    UpdateLanguageMenuCheck();
}

void MainFrame::UpdateLanguageMenuCheck() {
    std::string currentLang = I18n::getInstance().getCurrentLanguage();
    if (currentLang == "zh_CN") {
        GetMenuBar()->Check(ID_LANG_ZH_CN, true);
    } else if (currentLang == "en_US") {
        GetMenuBar()->Check(ID_LANG_EN_US, true);
    } else if (currentLang == "ja_JP") {
        GetMenuBar()->Check(ID_LANG_JA_JP, true);
    }
}

void MainFrame::OnLanguageChange(wxCommandEvent& event) {
    std::string newLang;
    
    switch (event.GetId()) {
        case ID_LANG_ZH_CN:
            newLang = "zh_CN";
            break;
        case ID_LANG_EN_US:
            newLang = "en_US";
            break;
        case ID_LANG_JA_JP:
            newLang = "ja_JP";
            break;
        default:
            return;
    }
    
    // 切换语言
    if (I18n::getInstance().loadLanguage(newLang)) {
        // 保存语言设置到配置文件
        SaveLanguagePreference(newLang);
        
        // 提示需要重启应用
        wxMessageBox(
            TR("dialog.language_changed"),
            TR("dialog.info"),
            wxOK | wxICON_INFORMATION,
            this
        );
    } else {
        wxMessageBox(
            TR("dialog.language_load_failed"),
            TR("dialog.error"),
            wxOK | wxICON_ERROR,
            this
        );
    }
}
```

### 方案 2：在"帮助"菜单下的子菜单

```cpp
// 帮助菜单
wxMenu* helpMenu = new wxMenu;
helpMenu->Append(wxID_HELP, TR("menu.documentation") + "\tF1");
helpMenu->Append(ID_CHECK_UPDATE, TR("menu.check_update"));
helpMenu->AppendSeparator();

// 语言子菜单
wxMenu* langSubMenu = new wxMenu;
langSubMenu->AppendRadioItem(ID_LANG_ZH_CN, "简体中文");
langSubMenu->AppendRadioItem(ID_LANG_EN_US, "English");
langSubMenu->AppendRadioItem(ID_LANG_JA_JP, "日本語");
helpMenu->AppendSubMenu(langSubMenu, TR("menu.language"));

helpMenu->AppendSeparator();
helpMenu->Append(wxID_ABOUT, TR("menu.about"));
menuBar->Append(helpMenu, TR("menu.help") + "(&H)");
```

### UI 布局更新（显示语言菜单）

```
┌────────────────────────────────────────────────────────────────────────────┐
│ DS5Dongle 配置管理器                                            [_][□][×] │
├────────────────────────────────────────────────────────────────────────────┤
│ 文件(F)  设备(D)  语言(L)  帮助(H)                                         │
├────────────────────────────────────────────────────────────────────────────┤
│ ...                                                                        │
```

或：

```
┌────────────────────────────────────────────────────────────────────────────┐
│ DS5Dongle 配置管理器                                            [_][□][×] │
├────────────────────────────────────────────────────────────────────────────┤
│ 文件(F)  设备(D)  帮助(H)                                                  │
│                      ├─ 查看文档 (F1)                                      │
│                      ├─ 检查更新...                                        │
│                      ├─────────                                            │
│                      ├─ 语言 ▶  ├─ ● 简体中文                             │
│                      │          ├─ ○ English                               │
│                      │          └─ ○ 日本語                                │
│                      ├─────────                                            │
│                      └─ 关于...                                            │
```

### 语言设置持久化

将用户选择的语言保存到配置文件：

```cpp
// 保存到用户配置文件 (~/.config/ds5dongle/settings.json 或 Windows AppData)
void MainFrame::SaveLanguagePreference(const std::string& langCode) {
    nlohmann::json settings;
    
    // 读取现有设置
    std::string settingsPath = GetUserConfigPath();
    std::ifstream inFile(settingsPath);
    if (inFile.is_open()) {
        inFile >> settings;
        inFile.close();
    }
    
    // 更新语言设置
    settings["language"] = langCode;
    
    // 保存
    std::ofstream outFile(settingsPath);
    if (outFile.is_open()) {
        outFile << settings.dump(2);
        outFile.close();
    }
}

// 应用启动时加载语言设置
void MainFrame::LoadLanguagePreference() {
    std::string settingsPath = GetUserConfigPath();
    std::ifstream inFile(settingsPath);
    
    if (inFile.is_open()) {
        nlohmann::json settings;
        inFile >> settings;
        inFile.close();
        
        if (settings.contains("language")) {
            std::string lang = settings["language"];
            I18n::getInstance().loadLanguage(lang);
        }
    } else {
        // 首次运行，检测系统语言
        std::string systemLang = DetectSystemLanguage();
        I18n::getInstance().loadLanguage(systemLang);
    }
}

// 检测系统语言
std::string MainFrame::DetectSystemLanguage() {
    wxLocale locale;
    int sysLang = locale.GetSystemLanguage();
    
    switch (sysLang) {
        case wxLANGUAGE_CHINESE_SIMPLIFIED:
        case wxLANGUAGE_CHINESE:
            return "zh_CN";
        case wxLANGUAGE_JAPANESE:
            return "ja_JP";
        default:
            return "en_US";
    }
}

// 获取用户配置路径
std::string MainFrame::GetUserConfigPath() {
#ifdef _WIN32
    // Windows: %APPDATA%/DS5Dongle/settings.json
    const char* appData = getenv("APPDATA");
    return std::string(appData) + "/DS5Dongle/settings.json";
#elif __APPLE__
    // macOS: ~/Library/Application Support/DS5Dongle/settings.json
    const char* home = getenv("HOME");
    return std::string(home) + "/Library/Application Support/DS5Dongle/settings.json";
#else
    // Linux: ~/.config/ds5dongle/settings.json
    const char* home = getenv("HOME");
    return std::string(home) + "/.config/ds5dongle/settings.json";
#endif
}
```

### 翻译文件更新（添加语言相关的文本）

#### zh_CN.json 添加：

```json
{
  "menu": {
    "language": "语言"
  },
  "dialog": {
    "language_changed": "语言已更改，部分界面将在重启应用后生效",
    "language_load_failed": "加载语言文件失败"
  }
}
```

#### en_US.json 添加：

```json
{
  "menu": {
    "language": "Language"
  },
  "dialog": {
    "language_changed": "Language changed. Some UI elements will take effect after restarting the application.",
    "language_load_failed": "Failed to load language file"
  }
}
```

### 完整的事件绑定

```cpp
// MainFrame 构造函数中
Bind(wxEVT_MENU, &MainFrame::OnLanguageChange, this, ID_LANG_ZH_CN);
Bind(wxEVT_MENU, &MainFrame::OnLanguageChange, this, ID_LANG_EN_US);
Bind(wxEVT_MENU, &MainFrame::OnLanguageChange, this, ID_LANG_JA_JP);
```

### 推荐方案

**推荐使用方案 1（独立的"语言"菜单）**，理由：
1. 语言切换是常用功能，独立菜单更显眼
2. 不需要层层展开子菜单
3. 符合大多数应用的设计习惯

菜单栏顺序：`文件(F)  设备(D)  语言(L)  帮助(H)`


## 更新：仅支持中文和英文

### 项目结构

```
/Users/awalol/Code/ds5dongle-app/
├── ...
├── i18n/                   # 国际化翻译文件
│   ├── zh_CN.json          # 简体中文
│   └── en_US.json          # 英文
└── src/
    └── ...
```

### 语言菜单（仅两个选项）

```cpp
// 语言菜单
wxMenu* langMenu = new wxMenu;
langMenu->AppendRadioItem(ID_LANG_ZH_CN, "简体中文");
langMenu->AppendRadioItem(ID_LANG_EN_US, "English");
menuBar->Append(langMenu, "语言(&L)");  // 或 "Language(&L)" 根据当前语言
```

### 语言切换处理

```cpp
void MainFrame::OnLanguageChange(wxCommandEvent& event) {
    std::string newLang;
    
    if (event.GetId() == ID_LANG_ZH_CN) {
        newLang = "zh_CN";
    } else if (event.GetId() == ID_LANG_EN_US) {
        newLang = "en_US";
    } else {
        return;
    }
    
    // 切换语言
    if (I18n::getInstance().loadLanguage(newLang)) {
        SaveLanguagePreference(newLang);
        
        wxMessageBox(
            TR("dialog.language_changed"),
            TR("dialog.info"),
            wxOK | wxICON_INFORMATION,
            this
        );
    }
}

void MainFrame::UpdateLanguageMenuCheck() {
    std::string currentLang = I18n::getInstance().getCurrentLanguage();
    if (currentLang == "zh_CN") {
        GetMenuBar()->Check(ID_LANG_ZH_CN, true);
    } else {
        GetMenuBar()->Check(ID_LANG_EN_US, true);
    }
}
```

### 系统语言检测（简化）

```cpp
std::string MainFrame::DetectSystemLanguage() {
    wxLocale locale;
    int sysLang = locale.GetSystemLanguage();
    
    // 简化：只检测中文，其他默认为英文
    if (sysLang == wxLANGUAGE_CHINESE_SIMPLIFIED || 
        sysLang == wxLANGUAGE_CHINESE) {
        return "zh_CN";
    }
    return "en_US";
}
```

### 支持的语言列表更新

```cpp
std::vector<std::string> I18n::getSupportedLanguages() const {
    return {"zh_CN", "en_US"};
}
```

