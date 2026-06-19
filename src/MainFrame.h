#ifndef DS5DONGLE_MAIN_FRAME_H
#define DS5DONGLE_MAIN_FRAME_H

#include <wx/wx.h>
#include <wx/timer.h>
#include "AppIDs.h"
#include "ConfigPanel.h"
#include "StatusPanel.h"
#include "DeviceManager.h"
#include "ConfigModel.h"

class MainFrame : public wxFrame {
public:
    MainFrame();
    ~MainFrame();

private:
    // UI 组件
    ConfigPanel* m_configPanel;
    StatusPanel* m_statusPanel;

    // 业务逻辑
    DeviceManager* m_deviceManager;
    ConfigModel* m_configModel;

    // 定时器
    wxTimer* m_statusTimer;
    wxTimer* m_detectTimer;

    // 菜单栏
    void CreateMenuBar();

    // 事件处理
    void OnClose(wxCloseEvent& event);
    void OnExit(wxCommandEvent& event);
    void OnConnect(wxCommandEvent& event);
    void OnDisconnect(wxCommandEvent& event);
    void OnRefresh(wxCommandEvent& event);
    void OnSaveConfig(wxCommandEvent& event);
    void OnReset(wxCommandEvent& event);
    void OnBootsel(wxCommandEvent& event);
    void OnAbout(wxCommandEvent& event);
    void OnImportConfig(wxCommandEvent& event);
    void OnExportConfig(wxCommandEvent& event);
    void OnLanguageChange(wxCommandEvent& event);
    void OnStatusTimer(wxTimerEvent& event);
    void OnDetectTimer(wxTimerEvent& event);

    // 辅助函数
    void UpdateLanguageMenuCheck();
    void LoadLanguagePreference();
    void SaveLanguagePreference(const std::string& langCode);
    std::string DetectSystemLanguage();
    std::string GetUserConfigPath();

    wxDECLARE_EVENT_TABLE();
};


#endif // DS5DONGLE_MAIN_FRAME_H
