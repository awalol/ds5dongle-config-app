#ifndef DS5DONGLE_CONFIG_MODEL_H
#define DS5DONGLE_CONFIG_MODEL_H

#include "Config.h"

class ConfigModel {
public:
    ConfigModel();

    // 配置访问
    const Config_body& getConfig() const;
    void setConfig(const Config_body& config);
    bool validateAndFix();

    // 单个字段访问（带验证）
    bool setHapticsGain(float value);
    bool setSpeakerVolume(uint8_t value);
    bool setHeadsetVolume(uint8_t value);
    bool setSpeakerGain(uint8_t value);
    bool setInactiveTime(uint8_t value);
    bool setDisablePicoLED(bool value);
    bool setPollingRateMode(uint8_t value);
    bool setAudioBufferLength(uint8_t value);
    bool setControllerMode(uint8_t value);
    bool setEnableUSBSN(bool value);
    bool setPSShortcutEnabled(bool value);
    bool setDisableMic(bool value);
    bool setDisableSpeaker(bool value);
    bool setEnableWake(bool value);

    // 状态
    bool isDirty() const;
    void markClean();

    // 加载默认配置
    void loadDefaults();

private:
    Config_body m_config;
    bool m_dirty;

    // 验证辅助函数
    bool validateFloat(float value, float min, float max);
    bool validateUint8(uint8_t value, uint8_t min, uint8_t max);
    bool validateBool(uint8_t value);
};

#endif // DS5DONGLE_CONFIG_MODEL_H
