#include "StatusPanel.h"
#include "I18n.h"

StatusPanel::StatusPanel(wxWindow* parent)
    : wxPanel(parent, wxID_ANY)
{
    auto* outerSizer = new wxStaticBoxSizer(wxVERTICAL, this, TR("status.title"));
    auto* box = outerSizer->GetStaticBox();

    m_statusLabel   = new wxStaticText(box, wxID_ANY, TR("status.disconnected"));
    m_firmwareLabel = new wxStaticText(box, wxID_ANY, TR("status.firmware") + ": --");

    auto* rssiRow = new wxBoxSizer(wxHORIZONTAL);
    rssiRow->Add(new wxStaticText(box, wxID_ANY, TR("status.rssi") + ": "), 0, wxALIGN_CENTER_VERTICAL);
    m_rssiGauge = new wxGauge(box, wxID_ANY, 100, wxDefaultPosition, wxSize(80, 16));
    m_rssiLabel = new wxStaticText(box, wxID_ANY, "-- dBm");
    rssiRow->Add(m_rssiGauge, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    rssiRow->Add(m_rssiLabel, 0, wxALIGN_CENTER_VERTICAL);

    auto* micRow = new wxBoxSizer(wxHORIZONTAL);
    micRow->Add(new wxStaticText(box, wxID_ANY, TR("status.microphone") + ": "), 0, wxALIGN_CENTER_VERTICAL);
    m_micLabel = new wxStaticText(box, wxID_ANY, "--");
    micRow->Add(m_micLabel);

    auto* spkRow = new wxBoxSizer(wxHORIZONTAL);
    spkRow->Add(new wxStaticText(box, wxID_ANY, TR("status.speaker") + ": "), 0, wxALIGN_CENTER_VERTICAL);
    m_speakerLabel = new wxStaticText(box, wxID_ANY, "--");
    spkRow->Add(m_speakerLabel);

    m_connectBtn = new wxButton(box, ID_CONNECT,       TR("menu.connect"));
    m_readBtn    = new wxButton(box, ID_READ_CONFIG,   TR("config.read_config"));
    m_saveBtn    = new wxButton(box, ID_SAVE_CONFIG,   TR("config.save_config"));
    m_resetBtn   = new wxButton(box, ID_RESET_DEFAULTS,TR("config.reset_defaults"));

    outerSizer->Add(m_statusLabel,   0, wxALL, 5);
    outerSizer->Add(m_firmwareLabel, 0, wxLEFT | wxBOTTOM, 5);
    outerSizer->Add(rssiRow,         0, wxLEFT | wxBOTTOM, 5);
    outerSizer->Add(micRow,          0, wxLEFT | wxBOTTOM, 5);
    outerSizer->Add(spkRow,          0, wxLEFT | wxBOTTOM, 5);
    outerSizer->AddStretchSpacer();
    outerSizer->Add(m_connectBtn, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);
    outerSizer->Add(m_readBtn,    0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);
    outerSizer->Add(m_saveBtn,    0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);
    outerSizer->Add(m_resetBtn,   0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);

    SetSizer(outerSizer);
    enableControls(false);
}

void StatusPanel::setConnected(bool connected) {
    m_statusLabel->SetLabel(connected ? TR("status.connected") : TR("status.disconnected"));
    m_statusLabel->SetForegroundColour(connected ? wxColour(0, 160, 0) : wxColour(160, 0, 0));
    m_connectBtn->Enable(!connected);   // 已连接时禁用
    if (!connected) {
        m_firmwareLabel->SetLabel(TR("status.firmware") + ": --");
        m_rssiGauge->SetValue(0);
        m_rssiLabel->SetLabel("-- dBm");
        m_micLabel->SetLabel("--");
        m_speakerLabel->SetLabel("--");
    }
}

void StatusPanel::setFirmwareVersion(const std::string& version) {
    m_firmwareLabel->SetLabel(TR("status.firmware") + ": " + version);
}

void StatusPanel::setRSSI(int8_t rssi) {
    int val = std::max(0, std::min(100, rssi + 100));
    m_rssiGauge->SetValue(val);
    m_rssiLabel->SetLabel(std::to_string(rssi) + " dBm");
}

void StatusPanel::setAudioStatus(bool micActive, bool speakerActive) {
    m_micLabel->SetLabel(micActive     ? TR("status.active") : TR("status.inactive"));
    m_speakerLabel->SetLabel(speakerActive ? TR("status.active") : TR("status.inactive"));
}

void StatusPanel::enableControls(bool enable) {
    m_connectBtn->Enable(!enable);  // 未连接时才可点"连接"
    m_readBtn->Enable(enable);
    m_saveBtn->Enable(enable);
    m_resetBtn->Enable(enable);
}
