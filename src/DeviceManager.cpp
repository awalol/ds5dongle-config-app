#include "DeviceManager.h"
#include "HIDProtocol.h"
#include "DeviceInfo.h"
#include <cstring>
#include <iostream>

DeviceManager::DeviceManager()
    : m_device(nullptr), m_connected(false) {
    // 初始化 hidapi
    if (hid_init() != 0) {
        std::cerr << "Failed to initialize hidapi" << std::endl;
    }
}

DeviceManager::~DeviceManager() {
    disconnect();
    hid_exit();
}

bool DeviceManager::detectDevice() {
    std::lock_guard<std::mutex> lock(m_mutex);

    // 尝试检测 DualSense
    struct hid_device_info* devices = hid_enumerate(
        DeviceInfo::VENDOR_ID_SONY,
        DeviceInfo::PRODUCT_ID_DUALSENSE
    );

    if (!devices) {
        // 尝试检测 DualSense Edge
        devices = hid_enumerate(
            DeviceInfo::VENDOR_ID_SONY,
            DeviceInfo::PRODUCT_ID_DUALSENSE_EDGE
        );
    }

    bool found = (devices != nullptr);

    if (devices) {
        hid_free_enumeration(devices);
    }

    return found;
}

bool DeviceManager::connect() {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_connected && m_device) {
        return true;
    }

    // 尝试连接 DualSense
    m_device = hid_open(
        DeviceInfo::VENDOR_ID_SONY,
        DeviceInfo::PRODUCT_ID_DUALSENSE,
        nullptr
    );

    if (!m_device) {
        // 尝试连接 DualSense Edge
        m_device = hid_open(
            DeviceInfo::VENDOR_ID_SONY,
            DeviceInfo::PRODUCT_ID_DUALSENSE_EDGE,
            nullptr
        );
    }

    if (m_device) {
        m_connected = true;
        std::cout << "Device connected successfully" << std::endl;
        return true;
    }

    std::cerr << "Failed to open device" << std::endl;
    return false;
}

void DeviceManager::disconnect() {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (m_device) {
        hid_close(m_device);
        m_device = nullptr;
        m_connected = false;
        std::cout << "Device disconnected" << std::endl;
    }
}

bool DeviceManager::isConnected() const {
    std::lock_guard<std::mutex> lock(m_mutex);
    return m_connected && m_device != nullptr;
}

bool DeviceManager::readConfig(Config_body& config) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_connected || !m_device) {
        return false;
    }

    uint8_t buffer[HIDProtocol::HID_BUFFER_SIZE] = {0};
    buffer[0] = HIDProtocol::REPORT_CONFIG;

    int res = hid_get_feature_report(m_device, buffer, sizeof(Config_body));

    if (res != sizeof(Config_body)) {
        std::cerr << "Failed to read config: expected " << sizeof(Config_body)
                  << " bytes, got " << res << std::endl;
        return false;
    }

    std::memcpy(&config, buffer, sizeof(Config_body));
    return true;
}

bool DeviceManager::writeConfig(const Config_body& config) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_connected || !m_device) {
        return false;
    }

    uint8_t buffer[HIDProtocol::HID_BUFFER_SIZE] = {0};
    buffer[0] = HIDProtocol::REPORT_CMD;
    buffer[1] = HIDProtocol::CMD_UPDATE_CONFIG;
    std::memcpy(buffer + 2, &config, sizeof(Config_body));

    int res = hid_send_feature_report(m_device, buffer, 2 + sizeof(Config_body));

    if (res <= 0) {
        std::cerr << "Failed to write config" << std::endl;
        return false;
    }

    return true;
}

bool DeviceManager::saveToFlash() {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_connected || !m_device) {
        return false;
    }

    uint8_t buffer[2] = {HIDProtocol::REPORT_CMD, HIDProtocol::CMD_SAVE_FLASH};

    int res = hid_send_feature_report(m_device, buffer, 2);

    if (res <= 0) {
        std::cerr << "Failed to save to flash" << std::endl;
        return false;
    }

    return true;
}

bool DeviceManager::reconnectUSB() {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_connected || !m_device) {
        return false;
    }

    uint8_t buffer[2] = {HIDProtocol::REPORT_CMD, HIDProtocol::CMD_RECONNECT};

    int res = hid_send_feature_report(m_device, buffer, 2);

    if (res <= 0) {
        std::cerr << "Failed to send reconnect command" << std::endl;
        return false;
    }

    return true;
}

bool DeviceManager::getFirmwareVersion(std::string& version) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_connected || !m_device) {
        return false;
    }

    uint8_t buffer[HIDProtocol::HID_BUFFER_SIZE] = {0};
    buffer[0] = HIDProtocol::REPORT_VERSION;

    int res = hid_get_feature_report(m_device, buffer, HIDProtocol::HID_BUFFER_SIZE);

    if (res <= 0) {
        return false;
    }

    // 假设版本字符串以 null 结尾
    version = std::string(reinterpret_cast<char*>(buffer));
    return true;
}

bool DeviceManager::getRSSI(int8_t& rssi) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_connected || !m_device) {
        return false;
    }

    uint8_t buffer[HIDProtocol::HID_BUFFER_SIZE] = {0};
    buffer[0] = HIDProtocol::REPORT_STATUS;

    int res = hid_get_feature_report(m_device, buffer, 2);

    if (res >= 1) {
        rssi = static_cast<int8_t>(buffer[0]);
        return true;
    }

    return false;
}

bool DeviceManager::getAudioStatus(bool& micActive, bool& speakerActive) {
    std::lock_guard<std::mutex> lock(m_mutex);

    if (!m_connected || !m_device) {
        return false;
    }

    uint8_t buffer[HIDProtocol::HID_BUFFER_SIZE] = {0};
    buffer[0] = HIDProtocol::REPORT_STATUS;

    int res = hid_get_feature_report(m_device, buffer, 2);

    if (res >= 2 && (buffer[1] & HIDProtocol::STATUS_VALID_FLAG)) {
        micActive = (buffer[1] & HIDProtocol::STATUS_MIC_ACTIVE) != 0;
        speakerActive = (buffer[1] & HIDProtocol::STATUS_SPK_ACTIVE) != 0;
        return true;
    }

    return false;
}

bool DeviceManager::sendFeatureReport(uint8_t reportId, const uint8_t* data, size_t len) {
    if (!m_connected || !m_device) {
        return false;
    }

    uint8_t buffer[HIDProtocol::HID_BUFFER_SIZE] = {0};
    buffer[0] = reportId;

    if (data && len > 0) {
        std::memcpy(buffer + 1, data, std::min(len, HIDProtocol::HID_BUFFER_SIZE - 1));
    }

    int res = hid_send_feature_report(m_device, buffer, len + 1);
    return res > 0;
}

bool DeviceManager::getFeatureReport(uint8_t reportId, uint8_t* buffer, size_t len) {
    if (!m_connected || !m_device || !buffer) {
        return false;
    }

    buffer[0] = reportId;
    int res = hid_get_feature_report(m_device, buffer, len);
    return res > 0;
}
