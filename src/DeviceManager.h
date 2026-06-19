#ifndef DS5DONGLE_DEVICE_MANAGER_H
#define DS5DONGLE_DEVICE_MANAGER_H

#include <string>
#include <mutex>
#include <hidapi/hidapi.h>
#include "Config.h"

class DeviceManager {
public:
    DeviceManager();
    ~DeviceManager();

    // 设备检测和连接
    bool detectDevice();
    bool connect();
    void disconnect();
    bool isConnected() const;

    // HID 操作
    bool readConfig(Config_body& config);
    bool writeConfig(const Config_body& config);
    bool saveToFlash();
    bool reconnectUSB();
    bool getFirmwareVersion(std::string& version);
    bool getRSSI(int8_t& rssi);
    bool getAudioStatus(bool& micActive, bool& speakerActive);

private:
    hid_device* m_device;
    mutable std::mutex m_mutex;
    bool m_connected;

    // 辅助函数
    bool sendFeatureReport(uint8_t reportId, const uint8_t* data, size_t len);
    bool getFeatureReport(uint8_t reportId, uint8_t* buffer, size_t len);
};

#endif // DS5DONGLE_DEVICE_MANAGER_H
