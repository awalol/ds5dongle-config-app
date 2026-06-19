#include "MainFrame.h"
#include "I18n.h"
#include "DeviceInfo.h"
#include <wx/stdpaths.h>
#include <wx/filename.h>
#include <fstream>
#include <nlohmann/json.hpp>

wxBEGIN_EVENT_TABLE(MainFrame, wxFrame)
    EVT_CLOSE(MainFrame::OnClose)
    EVT_MENU(wxID_EXIT,      MainFrame::OnExit)
    EVT_MENU(ID_CONNECT,     MainFrame::OnConnect)
    EVT_MENU(ID_DISCONNECT,  MainFrame::OnDisconnect)
    EVT_MENU(ID_REFRESH,     MainFrame::OnRefresh)
    EVT_MENU(ID_BOOTSEL,     MainFrame::OnBootsel)
    EVT_MENU(wxID_ABOUT,     MainFrame::OnAbout)
    EVT_MENU(ID_LANG_ZH_CN,  MainFrame::OnLanguageChange)
    EVT_MENU(ID_LANG_EN_US,  MainFrame::OnLanguageChange)
    EVT_TIMER(ID_STATUS_TIMER, MainFrame::OnStatusTimer)
    EVT_TIMER(ID_DETECT_TIMER, MainFrame::OnDetectTimer)
    // 状态面板按钮（事件向上冒泡）
    EVT_BUTTON(ID_READ_CONFIG,    MainFrame::OnRefresh)
    EVT_BUTTON(ID_SAVE_CONFIG,    MainFrame::OnSaveConfig)
    EVT_BUTTON(ID_RESET_DEFAULTS, MainFrame::OnReset)
    EVT_BUTTON(ID_CONNECT,        MainFrame::OnConnect)
wxEND_EVENT_TABLE()

// ── 需要在 MainFrame.h 中补充声明的处理函数 ─────────────────────────────
// OnSaveConfig, OnReset 在此文件中实现，声明通过继续向后 include

MainFrame::MainFrame()
    : wxFrame(nullptr, wxID_ANY, "", wxDefaultPosition, wxSize(900, 520),
              wxDEFAULT_FRAME_STYLE & ~wxRESIZE_BORDER & ~wxMAXIMIZE_BOX)
{
    LoadLanguagePreference();
    SetTitle(wxString::FromUTF8(TR("app.title")));

    m_deviceManager = new DeviceManager();
    m_configModel   = new ConfigModel();

    // 布局：左侧状态 | 右侧配置
    auto* mainPanel = new wxPanel(this, wxID_ANY);
    auto* hSizer    = new wxBoxSizer(wxHORIZONTAL);

    m_statusPanel = new StatusPanel(mainPanel);
    m_configPanel = new ConfigPanel(mainPanel);

    hSizer->Add(m_statusPanel, 3, wxEXPAND | wxALL, 5);
    hSizer->Add(m_configPanel, 7, wxEXPAND | wxTOP | wxRIGHT | wxBOTTOM, 5);
    mainPanel->SetSizer(hSizer);

    CreateMenuBar();
    CreateStatusBar();
    SetStatusText(wxString::FromUTF8(TR("app.ready")));

    // 定时器
    m_statusTimer = new wxTimer(this, ID_STATUS_TIMER);
    m_detectTimer = new wxTimer(this, ID_DETECT_TIMER);
    m_detectTimer->Start(2000);  // 每 2 秒检测设备
}

MainFrame::~MainFrame() {
    m_statusTimer->Stop();
    m_detectTimer->Stop();
    delete m_deviceManager;
    delete m_configModel;
}

void MainFrame::CreateMenuBar() {
    auto* menuBar = new wxMenuBar;

    // 文件
    auto* fileMenu = new wxMenu;
    fileMenu->Append(wxID_OPEN,  wxString::FromUTF8(TR("menu.import_config")) + "\tCtrl+O");
    fileMenu->Append(wxID_SAVE,  wxString::FromUTF8(TR("menu.export_config")) + "\tCtrl+S");
    fileMenu->AppendSeparator();
    fileMenu->Append(wxID_EXIT,  wxString::FromUTF8(TR("menu.exit"))          + "\tCtrl+Q");
    menuBar->Append(fileMenu, wxString::FromUTF8(TR("menu.file")) + "(&F)");

    Bind(wxEVT_MENU, &MainFrame::OnImportConfig, this, wxID_OPEN);
    Bind(wxEVT_MENU, &MainFrame::OnExportConfig, this, wxID_SAVE);

    // 设备
    auto* deviceMenu = new wxMenu;
    deviceMenu->Append(ID_CONNECT,    wxString::FromUTF8(TR("menu.connect"))    + "\tCtrl+K");
    deviceMenu->Append(ID_DISCONNECT, wxString::FromUTF8(TR("menu.disconnect")) + "\tCtrl+D");
    deviceMenu->Append(ID_REFRESH,    wxString::FromUTF8(TR("menu.refresh"))    + "\tF5");
    deviceMenu->AppendSeparator();
    deviceMenu->Append(ID_BOOTSEL,    wxString::FromUTF8(TR("menu.bootsel")));
    menuBar->Append(deviceMenu, wxString::FromUTF8(TR("menu.device")) + "(&D)");

    // 语言
    auto* langMenu = new wxMenu;
    langMenu->AppendRadioItem(ID_LANG_ZH_CN, wxString::FromUTF8("简体中文"));
    langMenu->AppendRadioItem(ID_LANG_EN_US, "English");
    menuBar->Append(langMenu, wxString::FromUTF8(TR("menu.language")) + "(&L)");

    // 帮助
    auto* helpMenu = new wxMenu;
    helpMenu->AppendSeparator();
    helpMenu->Append(wxID_ABOUT, wxString::FromUTF8(TR("menu.about")));
    menuBar->Append(helpMenu, wxString::FromUTF8(TR("menu.help")) + "(&H)");

    SetMenuBar(menuBar);
    UpdateLanguageMenuCheck();
}

// ── 事件处理 ──────────────────────────────────────────────────────────────

void MainFrame::OnClose(wxCloseEvent& event) {
    m_statusTimer->Stop();
    m_detectTimer->Stop();
    event.Skip();
}

void MainFrame::OnExit(wxCommandEvent&) { Close(true); }

void MainFrame::OnConnect(wxCommandEvent&) {
    if (m_deviceManager->connect()) {
        std::string ver;
        m_deviceManager->getFirmwareVersion(ver);
        m_statusPanel->setConnected(true);
        m_statusPanel->setFirmwareVersion(ver);
        m_statusPanel->enableControls(true);
        m_configPanel->enableControls(true);
        m_statusTimer->Start(1000);
        // 自动读取配置
        Config_body cfg;
        if (m_deviceManager->readConfig(cfg)) {
            m_configModel->setConfig(cfg);
            m_configPanel->loadFromConfig(cfg);
        }
        SetStatusText(wxString::FromUTF8(TR("status.connected")));
    } else {
        wxMessageBox(wxString::FromUTF8(TR("dialog.device_not_found")),
                     wxString::FromUTF8(TR("dialog.error")),
                     wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::OnDisconnect(wxCommandEvent&) {
    m_statusTimer->Stop();
    m_deviceManager->disconnect();
    m_statusPanel->setConnected(false);
    m_statusPanel->enableControls(false);
    m_configPanel->enableControls(false);
    SetStatusText(wxString::FromUTF8(TR("status.disconnected")));
}

void MainFrame::OnRefresh(wxCommandEvent&) {
    if (!m_deviceManager->isConnected()) return;
    Config_body cfg;
    if (m_deviceManager->readConfig(cfg)) {
        m_configModel->setConfig(cfg);
        m_configPanel->loadFromConfig(cfg);
        SetStatusText(wxString::FromUTF8(TR("app.ready")));
    } else {
        wxMessageBox(wxString::FromUTF8(TR("dialog.connection_timeout")),
                     wxString::FromUTF8(TR("dialog.error")),
                     wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::OnSaveConfig(wxCommandEvent&) {
    if (!m_deviceManager->isConnected()) return;
    m_configPanel->saveToModel(*m_configModel);
    const Config_body& cfg = m_configModel->getConfig();
    bool ok = m_deviceManager->writeConfig(cfg);
    if (ok) ok = m_deviceManager->saveToFlash();
    if (ok) {
        m_configModel->markClean();
        wxMessageBox(wxString::FromUTF8(TR("dialog.save_success")),
                     wxString::FromUTF8(TR("dialog.info")),
                     wxOK | wxICON_INFORMATION, this);
    } else {
        wxMessageBox(wxString::FromUTF8(TR("dialog.save_failed")),
                     wxString::FromUTF8(TR("dialog.warning")),
                     wxOK | wxICON_WARNING, this);
    }
}

void MainFrame::OnReset(wxCommandEvent&) {
    m_configModel->loadDefaults();
    m_configPanel->loadFromConfig(m_configModel->getConfig());
}

void MainFrame::OnBootsel(wxCommandEvent&) {
    if (!m_deviceManager->isConnected()) return;
    m_deviceManager->reconnectUSB();
    // 设备会断开，按断开处理
    wxCommandEvent dummy;
    OnDisconnect(dummy);
}

void MainFrame::OnAbout(wxCommandEvent&) {
    wxMessageBox(
        wxString::FromUTF8(std::string(DeviceInfo::APP_NAME) + "\nv" + DeviceInfo::APP_VERSION),
        wxString::FromUTF8(TR("menu.about")),
        wxOK | wxICON_INFORMATION, this);
}

void MainFrame::OnLanguageChange(wxCommandEvent& event) {
    std::string newLang = (event.GetId() == ID_LANG_ZH_CN) ? "zh_CN" : "en_US";
    if (I18n::getInstance().loadLanguage(newLang)) {
        SaveLanguagePreference(newLang);
        wxMessageBox(wxString::FromUTF8(TR("dialog.language_changed")),
                     wxString::FromUTF8(TR("dialog.info")),
                     wxOK | wxICON_INFORMATION, this);
    }
}

void MainFrame::OnStatusTimer(wxTimerEvent&) {
    if (!m_deviceManager->isConnected()) {
        m_statusTimer->Stop();
        return;
    }
    int8_t rssi = 0;
    if (m_deviceManager->getRSSI(rssi))
        m_statusPanel->setRSSI(rssi);

    bool mic = false, spk = false;
    if (m_deviceManager->getAudioStatus(mic, spk))
        m_statusPanel->setAudioStatus(mic, spk);
}

void MainFrame::OnDetectTimer(wxTimerEvent&) {
    if (m_deviceManager->isConnected()) return;
    if (m_deviceManager->detectDevice()) {
        wxCommandEvent dummy;
        OnConnect(dummy);
    }
}

void MainFrame::OnImportConfig(wxCommandEvent&) {
    wxFileDialog dlg(this, wxString::FromUTF8(TR("menu.import_config")),
                     "", "", "JSON files (*.json)|*.json", wxFD_OPEN | wxFD_FILE_MUST_EXIST);
    if (dlg.ShowModal() == wxID_CANCEL) return;
    try {
        std::ifstream f(dlg.GetPath().ToStdString());
        nlohmann::json j;
        f >> j;
        Config_body cfg = m_configModel->getConfig();
        if (j.contains("speaker_volume"))   cfg.speaker_volume      = j["speaker_volume"];
        if (j.contains("headset_volume"))   cfg.headset_volume      = j["headset_volume"];
        if (j.contains("speaker_gain"))     cfg.speaker_gain        = j["speaker_gain"];
        if (j.contains("haptics_gain"))     cfg.haptics_gain        = j["haptics_gain"];
        if (j.contains("audio_buffer"))     cfg.audio_buffer_length = j["audio_buffer"];
        if (j.contains("polling_rate"))     cfg.polling_rate_mode   = j["polling_rate"];
        if (j.contains("controller_mode"))  cfg.controller_mode     = j["controller_mode"];
        if (j.contains("inactive_time"))    cfg.inactive_time       = j["inactive_time"];
        if (j.contains("disable_led"))      cfg.disable_pico_led    = j["disable_led"];
        if (j.contains("enable_usb_sn"))    cfg.enable_usb_sn       = j["enable_usb_sn"];
        if (j.contains("ps_shortcut"))      cfg.ps_shortcut_enabled = j["ps_shortcut"];
        if (j.contains("disable_mic"))      cfg.disable_mic         = j["disable_mic"];
        if (j.contains("disable_speaker"))  cfg.disable_speaker     = j["disable_speaker"];
        if (j.contains("enable_wake"))      cfg.enable_wake         = j["enable_wake"];
        m_configModel->setConfig(cfg);
        m_configPanel->loadFromConfig(cfg);
    } catch (...) {
        wxMessageBox(wxString::FromUTF8(TR("dialog.error")),
                     wxString::FromUTF8(TR("dialog.error")), wxOK | wxICON_ERROR, this);
    }
}

void MainFrame::OnExportConfig(wxCommandEvent&) {
    wxFileDialog dlg(this, wxString::FromUTF8(TR("menu.export_config")),
                     "", "config.json", "JSON files (*.json)|*.json",
                     wxFD_SAVE | wxFD_OVERWRITE_PROMPT);
    if (dlg.ShowModal() == wxID_CANCEL) return;
    const Config_body& cfg = m_configModel->getConfig();
    nlohmann::json j = {
        {"speaker_volume",  cfg.speaker_volume},
        {"headset_volume",  cfg.headset_volume},
        {"speaker_gain",    cfg.speaker_gain},
        {"haptics_gain",    cfg.haptics_gain},
        {"audio_buffer",    cfg.audio_buffer_length},
        {"polling_rate",    cfg.polling_rate_mode},
        {"controller_mode", cfg.controller_mode},
        {"inactive_time",   cfg.inactive_time},
        {"disable_led",     cfg.disable_pico_led},
        {"enable_usb_sn",   cfg.enable_usb_sn},
        {"ps_shortcut",     cfg.ps_shortcut_enabled},
        {"disable_mic",     cfg.disable_mic},
        {"disable_speaker", cfg.disable_speaker},
        {"enable_wake",     cfg.enable_wake},
    };
    std::ofstream f(dlg.GetPath().ToStdString());
    f << j.dump(2);
}

// ── 语言 / 持久化 ─────────────────────────────────────────────────────────

void MainFrame::UpdateLanguageMenuCheck() {
    std::string lang = I18n::getInstance().getCurrentLanguage();
    int id = (lang == "zh_CN") ? ID_LANG_ZH_CN : ID_LANG_EN_US;
    GetMenuBar()->Check(id, true);
}

std::string MainFrame::GetUserConfigPath() {
#ifdef _WIN32
    return std::string(getenv("APPDATA")) + "\\DS5Dongle\\settings.json";
#elif __APPLE__
    return std::string(getenv("HOME")) + "/Library/Application Support/DS5Dongle/settings.json";
#else
    return std::string(getenv("HOME")) + "/.config/ds5dongle/settings.json";
#endif
}

void MainFrame::LoadLanguagePreference() {
    std::ifstream f(GetUserConfigPath());
    if (f.is_open()) {
        nlohmann::json j;
        f >> j;
        std::string lang = j.value("language", "");
        if (!lang.empty()) { I18n::getInstance().loadLanguage(lang); return; }
    }
    I18n::getInstance().loadLanguage(DetectSystemLanguage());
}

void MainFrame::SaveLanguagePreference(const std::string& langCode) {
    std::string path = GetUserConfigPath();
    nlohmann::json j;
    std::ifstream fin(path);
    if (fin.is_open()) { fin >> j; fin.close(); }
    j["language"] = langCode;
    // 确保目录存在
    wxFileName fn(wxString::FromUTF8(path));
    fn.Mkdir(0755, wxPATH_MKDIR_FULL);
    std::ofstream fout(path);
    if (fout.is_open()) fout << j.dump(2);
}

std::string MainFrame::DetectSystemLanguage() {
    wxLocale locale;
    int sys = locale.GetSystemLanguage();
    return (sys == wxLANGUAGE_CHINESE_SIMPLIFIED || sys == wxLANGUAGE_CHINESE)
           ? "zh_CN" : "en_US";
}
