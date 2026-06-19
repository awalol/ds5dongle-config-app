#ifndef DS5DONGLE_CONFIG_H
#define DS5DONGLE_CONFIG_H

#include <cstdint>

// 跨平台结构体打包
#ifdef _MSC_VER
    #pragma pack(push, 1)
    #define PACKED
#else
    #define PACKED __attribute__((packed))
#endif

// 配置结构体（19 字节）
// 必须与固件 /Users/awalol/Code/DS5Dongle/src/config.h 保持同步
struct PACKED Config_body {
    uint8_t config_version;      // 当前版本：5
    float haptics_gain;          // [1.0, 2.0] 触觉反馈增益
    uint8_t speaker_volume;      // [0, 127] 扬声器音量
    uint8_t headset_volume;      // [0, 127] 耳机音量
    uint8_t speaker_gain;        // [0, 7] 扬声器增益
    uint8_t inactive_time;       // [0, 60] 分钟，0=禁用自动断开
    uint8_t disable_pico_led;    // bool: 禁用 Pico LED
    uint8_t polling_rate_mode;   // 0=250Hz, 1=500Hz, 2=实时
    uint8_t audio_buffer_length; // [16, 128] 音频缓冲区大小
    uint8_t controller_mode;     // 0=DS5, 1=DSE, 2=自动
    uint8_t enable_usb_sn;       // bool: 启用 USB 序列号
    uint8_t ps_shortcut_enabled; // bool: PS 按钮快捷键
    uint8_t disable_mic;         // bool: 禁用麦克风
    uint8_t disable_speaker;     // bool: 禁用扬声器
    uint8_t enable_wake;         // bool: USB 唤醒
};

#ifdef _MSC_VER
    #pragma pack(pop)
#endif

// 编译时验证结构体大小
static_assert(sizeof(Config_body) == 18, "Config_body must be exactly 18 bytes");

// 配置版本
constexpr uint8_t CONFIG_VERSION = 5;

// 配置默认值
namespace ConfigDefaults {
    constexpr float HAPTICS_GAIN = 1.0f;
    constexpr uint8_t SPEAKER_VOLUME = 100;
    constexpr uint8_t HEADSET_VOLUME = 100;
    constexpr uint8_t SPEAKER_GAIN = 2;
    constexpr uint8_t INACTIVE_TIME = 30;
    constexpr uint8_t POLLING_RATE_MODE = 1;  // 500Hz
    constexpr uint8_t AUDIO_BUFFER_LENGTH = 64;
    constexpr uint8_t CONTROLLER_MODE = 2;  // 自动
}

#endif // DS5DONGLE_CONFIG_H
