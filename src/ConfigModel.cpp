#include "ConfigModel.h"
#include <cstring>
#include <cmath>

ConfigModel::ConfigModel() : m_dirty(false) {
    loadDefaults();
}

const Config_body& ConfigModel::getConfig() const {
    return m_config;
}

void ConfigModel::setConfig(const Config_body& config) {
    m_config = config;
    validateAndFix();
    m_dirty = true;
}

bool ConfigModel::validateAndFix() {
    bool fixed = false;

    // 验证版本
    if (m_config.config_version != CONFIG_VERSION) {
        m_config.config_version = CONFIG_VERSION;
        fixed = true;
    }

    // 验证 haptics_gain
    if (std::isnan(m_config.haptics_gain) ||
        m_config.haptics_gain < 1.0f ||
        m_config.haptics_gain > 2.0f) {
        m_config.haptics_gain = ConfigDefaults::HAPTICS_GAIN;
        fixed = true;
    }

    // 验证 speaker_volume
    if (m_config.speaker_volume > 127) {
        m_config.speaker_volume = ConfigDefaults::SPEAKER_VOLUME;
        fixed = true;
    }

    // 验证 headset_volume
    if (m_config.headset_volume > 127) {
        m_config.headset_volume = ConfigDefaults::HEADSET_VOLUME;
        fixed = true;
    }

    // 验证 speaker_gain
    if (m_config.speaker_gain > 7) {
        m_config.speaker_gain = ConfigDefaults::SPEAKER_GAIN;
        fixed = true;
    }

    // 验证 inactive_time (0 或 5-60)
    if (m_config.inactive_time != 0 &&
        (m_config.inactive_time < 5 || m_config.inactive_time > 60)) {
        m_config.inactive_time = ConfigDefaults::INACTIVE_TIME;
        fixed = true;
    }

    // 验证布尔字段
    if (m_config.disable_pico_led > 1) {
        m_config.disable_pico_led = 0;
        fixed = true;
    }

    // 验证 polling_rate_mode
    if (m_config.polling_rate_mode > 2) {
        m_config.polling_rate_mode = ConfigDefaults::POLLING_RATE_MODE;
        fixed = true;
    }

    // 验证 audio_buffer_length
    if (m_config.audio_buffer_length < 16 || m_config.audio_buffer_length > 128) {
        m_config.audio_buffer_length = ConfigDefaults::AUDIO_BUFFER_LENGTH;
        fixed = true;
    }

    // 验证 controller_mode
    if (m_config.controller_mode > 2) {
        m_config.controller_mode = ConfigDefaults::CONTROLLER_MODE;
        fixed = true;
    }

    // 验证其他布尔字段
    if (m_config.enable_usb_sn > 1) m_config.enable_usb_sn = 0;
    if (m_config.ps_shortcut_enabled > 1) m_config.ps_shortcut_enabled = 0;
    if (m_config.disable_mic > 1) m_config.disable_mic = 0;
    if (m_config.disable_speaker > 1) m_config.disable_speaker = 0;
    if (m_config.enable_wake > 1) m_config.enable_wake = 0;

    return fixed;
}

bool ConfigModel::setHapticsGain(float value) {
    if (validateFloat(value, 1.0f, 2.0f)) {
        m_config.haptics_gain = value;
        m_dirty = true;
        return true;
    }
    return false;
}

bool ConfigModel::setSpeakerVolume(uint8_t value) {
    if (validateUint8(value, 0, 127)) {
        m_config.speaker_volume = value;
        m_dirty = true;
        return true;
    }
    return false;
}

bool ConfigModel::setHeadsetVolume(uint8_t value) {
    if (validateUint8(value, 0, 127)) {
        m_config.headset_volume = value;
        m_dirty = true;
        return true;
    }
    return false;
}

bool ConfigModel::setSpeakerGain(uint8_t value) {
    if (validateUint8(value, 0, 7)) {
        m_config.speaker_gain = value;
        m_dirty = true;
        return true;
    }
    return false;
}

bool ConfigModel::setInactiveTime(uint8_t value) {
    if (value == 0 || validateUint8(value, 5, 60)) {
        m_config.inactive_time = value;
        m_dirty = true;
        return true;
    }
    return false;
}

bool ConfigModel::setDisablePicoLED(bool value) {
    m_config.disable_pico_led = value ? 1 : 0;
    m_dirty = true;
    return true;
}

bool ConfigModel::setPollingRateMode(uint8_t value) {
    if (validateUint8(value, 0, 2)) {
        m_config.polling_rate_mode = value;
        m_dirty = true;
        return true;
    }
    return false;
}

bool ConfigModel::setAudioBufferLength(uint8_t value) {
    if (validateUint8(value, 16, 128)) {
        m_config.audio_buffer_length = value;
        m_dirty = true;
        return true;
    }
    return false;
}

bool ConfigModel::setControllerMode(uint8_t value) {
    if (validateUint8(value, 0, 2)) {
        m_config.controller_mode = value;
        m_dirty = true;
        return true;
    }
    return false;
}

bool ConfigModel::setEnableUSBSN(bool value) {
    m_config.enable_usb_sn = value ? 1 : 0;
    m_dirty = true;
    return true;
}

bool ConfigModel::setPSShortcutEnabled(bool value) {
    m_config.ps_shortcut_enabled = value ? 1 : 0;
    m_dirty = true;
    return true;
}

bool ConfigModel::setDisableMic(bool value) {
    m_config.disable_mic = value ? 1 : 0;
    m_dirty = true;
    return true;
}

bool ConfigModel::setDisableSpeaker(bool value) {
    m_config.disable_speaker = value ? 1 : 0;
    m_dirty = true;
    return true;
}

bool ConfigModel::setEnableWake(bool value) {
    m_config.enable_wake = value ? 1 : 0;
    m_dirty = true;
    return true;
}

bool ConfigModel::isDirty() const {
    return m_dirty;
}

void ConfigModel::markClean() {
    m_dirty = false;
}

void ConfigModel::loadDefaults() {
    std::memset(&m_config, 0, sizeof(Config_body));

    m_config.config_version = CONFIG_VERSION;
    m_config.haptics_gain = ConfigDefaults::HAPTICS_GAIN;
    m_config.speaker_volume = ConfigDefaults::SPEAKER_VOLUME;
    m_config.headset_volume = ConfigDefaults::HEADSET_VOLUME;
    m_config.speaker_gain = ConfigDefaults::SPEAKER_GAIN;
    m_config.inactive_time = ConfigDefaults::INACTIVE_TIME;
    m_config.disable_pico_led = 0;
    m_config.polling_rate_mode = ConfigDefaults::POLLING_RATE_MODE;
    m_config.audio_buffer_length = ConfigDefaults::AUDIO_BUFFER_LENGTH;
    m_config.controller_mode = ConfigDefaults::CONTROLLER_MODE;
    m_config.enable_usb_sn = 0;
    m_config.ps_shortcut_enabled = 0;
    m_config.disable_mic = 0;
    m_config.disable_speaker = 0;
    m_config.enable_wake = 0;

    m_dirty = false;
}

bool ConfigModel::validateFloat(float value, float min, float max) {
    return !std::isnan(value) && value >= min && value <= max;
}

bool ConfigModel::validateUint8(uint8_t value, uint8_t min, uint8_t max) {
    return value >= min && value <= max;
}

bool ConfigModel::validateBool(uint8_t value) {
    return value <= 1;
}
