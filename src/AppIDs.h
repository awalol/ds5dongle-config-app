#ifndef DS5DONGLE_APP_IDS_H
#define DS5DONGLE_APP_IDS_H

enum AppID {
    // 设备菜单
    ID_CONNECT        = 32001,
    ID_DISCONNECT,
    ID_REFRESH,
    ID_BOOTSEL,
    // 语言菜单
    ID_LANG_ZH_CN,
    ID_LANG_EN_US,
    // 定时器
    ID_STATUS_TIMER,
    ID_DETECT_TIMER,
    // 状态面板按钮
    ID_READ_CONFIG,
    ID_SAVE_CONFIG,
    ID_RESET_DEFAULTS,
};

#endif // DS5DONGLE_APP_IDS_H
