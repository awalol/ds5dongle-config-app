#ifndef DS5DONGLE_DEVICE_INFO_H
#define DS5DONGLE_DEVICE_INFO_H

#include <cstdint>

namespace DeviceInfo {
    // Sony DualSense VID/PID
    constexpr uint16_t VENDOR_ID_SONY = 0x054C;
    constexpr uint16_t PRODUCT_ID_DUALSENSE = 0x0CE6;
    constexpr uint16_t PRODUCT_ID_DUALSENSE_EDGE = 0x0DF2;

    // 设备名称
    constexpr const char* DEVICE_NAME = "DS5Dongle";
    constexpr const char* APP_NAME = "DS5Dongle Configuration Manager";
    constexpr const char* APP_VERSION = "1.0.0";
}

#endif // DS5DONGLE_DEVICE_INFO_H
