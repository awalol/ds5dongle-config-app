#ifndef DS5DONGLE_HID_PROTOCOL_H
#define DS5DONGLE_HID_PROTOCOL_H

#include <cstdint>

namespace HIDProtocol {
    // HID 报告 ID
    constexpr uint8_t REPORT_CMD = 0xF6;      // 命令报告（SET）
    constexpr uint8_t REPORT_CONFIG = 0xF7;   // 配置报告（GET）
    constexpr uint8_t REPORT_VERSION = 0xF8;  // 版本报告（GET）
    constexpr uint8_t REPORT_STATUS = 0xF9;   // 状态报告（GET）

    // 命令代码（用于报告 0xF6）
    constexpr uint8_t CMD_UPDATE_CONFIG = 0x01;  // 更新内存中的配置
    constexpr uint8_t CMD_SAVE_FLASH = 0x02;     // 保存到闪存
    constexpr uint8_t CMD_RECONNECT = 0x03;      // USB 重新连接

    // 状态报告（0xF9）标志位
    constexpr uint8_t STATUS_VALID_FLAG = 0x80;  // bit 7: 有效标记
    constexpr uint8_t STATUS_MIC_ACTIVE = 0x01;  // bit 0: 麦克风活动
    constexpr uint8_t STATUS_SPK_ACTIVE = 0x02;  // bit 1: 扬声器活动

    // HID 缓冲区大小
    constexpr size_t HID_BUFFER_SIZE = 64;

    // 超时设置（毫秒）
    constexpr int HID_TIMEOUT_MS = 1000;
}

#endif // DS5DONGLE_HID_PROTOCOL_H
