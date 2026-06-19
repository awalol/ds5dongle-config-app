#include "ConfigPanel.h"
#include "I18n.h"
#include <wx/statbox.h>

// ── 辅助：label(固定宽) + slider + 当前值 ──────────────────────────────────
wxSizer* ConfigPanel::MakeSliderRow(wxStaticBox* box, const wxString& label,
                                    const wxString& tip, int min, int max,
                                    wxSlider*& sliderOut, wxStaticText*& valOut)
{
    auto* row = new wxBoxSizer(wxHORIZONTAL);
    auto* lbl = new wxStaticText(box, wxID_ANY, label, wxDefaultPosition, wxSize(120, -1));
    sliderOut  = new wxSlider(box, wxID_ANY, min, min, max);
    valOut     = new wxStaticText(box, wxID_ANY, std::to_string(min),
                                  wxDefaultPosition, wxSize(40, -1));
    if (!tip.empty()) {
        sliderOut->SetToolTip(tip);
        lbl->SetToolTip(tip);
    }
    sliderOut->Bind(wxEVT_SLIDER, [sliderOut, valOut](wxCommandEvent&) {
        valOut->SetLabel(std::to_string(sliderOut->GetValue()));
    });
    row->Add(lbl,       0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    row->Add(sliderOut, 1, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    row->Add(valOut,    0, wxALIGN_CENTER_VERTICAL);
    return row;
}

ConfigPanel::ConfigPanel(wxWindow* parent) : wxScrolledWindow(parent, wxID_ANY)
{
    auto* mainSizer = new wxBoxSizer(wxVERTICAL);

    // ── 音频 ──────────────────────────────────────────────────────────────
    auto* audioBox   = new wxStaticBoxSizer(wxVERTICAL, this, TR("config.audio_group"));
    auto* audioSBox  = audioBox->GetStaticBox();

    mainSizer->Add(audioBox, 0, wxEXPAND | wxALL, 5);
    audioBox->Add(MakeSliderRow(audioSBox, TR("config.speaker_volume"),
        TR("tooltip.speaker_volume"), 0, 127, m_speakerVolumeSlider, m_speakerVolumeVal),
        0, wxEXPAND | wxALL, 3);
    audioBox->Add(MakeSliderRow(audioSBox, TR("config.headset_volume"),
        TR("tooltip.headset_volume"), 0, 127, m_headsetVolumeSlider, m_headsetVolumeVal),
        0, wxEXPAND | wxALL, 3);
    audioBox->Add(MakeSliderRow(audioSBox, TR("config.speaker_gain"),
        TR("tooltip.speaker_gain"), 0, 7, m_speakerGainSlider, m_speakerGainVal),
        0, wxEXPAND | wxALL, 3);
    audioBox->Add(MakeSliderRow(audioSBox, TR("config.audio_buffer"),
        TR("tooltip.audio_buffer"), 16, 128, m_audioBufferSlider, m_audioBufferVal),
        0, wxEXPAND | wxALL, 3);

    // ── 触觉 ──────────────────────────────────────────────────────────────
    auto* hapBox  = new wxStaticBoxSizer(wxVERTICAL, this, TR("config.haptics_group"));
    auto* hapSBox = hapBox->GetStaticBox();
    mainSizer->Add(hapBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);

    // slider 0-10 代表 1.0-2.0（步长 0.1）
    wxSlider*     hs   = nullptr;
    wxStaticText* hval = nullptr;
    auto* hapRow = new wxBoxSizer(wxHORIZONTAL);
    auto* hlbl   = new wxStaticText(hapSBox, wxID_ANY, TR("config.haptics_gain"),
                                    wxDefaultPosition, wxSize(120, -1));
    hs   = new wxSlider(hapSBox, wxID_ANY, 0, 0, 10);
    hval = new wxStaticText(hapSBox, wxID_ANY, "1.0", wxDefaultPosition, wxSize(40, -1));
    hs->SetToolTip(TR("tooltip.haptics_gain"));
    hlbl->SetToolTip(TR("tooltip.haptics_gain"));
    hs->Bind(wxEVT_SLIDER, [hs, hval](wxCommandEvent&) {
        char buf[8];
        std::snprintf(buf, sizeof(buf), "%.1f", 1.0f + hs->GetValue() * 0.1f);
        hval->SetLabel(buf);
    });
    hapRow->Add(hlbl, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    hapRow->Add(hs,   1, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    hapRow->Add(hval, 0, wxALIGN_CENTER_VERTICAL);
    hapBox->Add(hapRow, 0, wxEXPAND | wxALL, 3);
    m_hapticsGainSlider = hs;
    m_hapticsGainVal    = hval;

    // ── 控制器 ────────────────────────────────────────────────────────────
    auto* ctrlBox  = new wxStaticBoxSizer(wxVERTICAL, this, TR("config.controller_group"));
    auto* ctrlSBox = ctrlBox->GetStaticBox();
    mainSizer->Add(ctrlBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);

    auto* prRow   = new wxBoxSizer(wxHORIZONTAL);
    auto* prLbl   = new wxStaticText(ctrlSBox, wxID_ANY, TR("config.polling_rate"),
                                     wxDefaultPosition, wxSize(110, -1));
    wxArrayString prChoices;
    prChoices.Add("250Hz");
    prChoices.Add("500Hz");
    prChoices.Add(wxString::FromUTF8("实时 / Real-time"));
    m_pollingRateChoice = new wxChoice(ctrlSBox, wxID_ANY, wxDefaultPosition,
                                       wxDefaultSize, prChoices);
    m_pollingRateChoice->SetToolTip(TR("tooltip.polling_rate"));
    prLbl->SetToolTip(TR("tooltip.polling_rate"));
    prRow->Add(prLbl, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    prRow->Add(m_pollingRateChoice, 0, wxALIGN_CENTER_VERTICAL);
    ctrlBox->Add(prRow, 0, wxALL, 3);

    auto* cmRow   = new wxBoxSizer(wxHORIZONTAL);
    auto* cmLbl   = new wxStaticText(ctrlSBox, wxID_ANY, TR("config.controller_mode"),
                                     wxDefaultPosition, wxSize(110, -1));
    wxArrayString cmChoices;
    cmChoices.Add("DS5");
    cmChoices.Add("DSE");
    cmChoices.Add(wxString::FromUTF8("自动 / Auto"));
    m_controllerModeChoice = new wxChoice(ctrlSBox, wxID_ANY, wxDefaultPosition,
                                          wxDefaultSize, cmChoices);
    m_controllerModeChoice->SetToolTip(TR("tooltip.controller_mode"));
    cmLbl->SetToolTip(TR("tooltip.controller_mode"));
    cmRow->Add(cmLbl, 0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    cmRow->Add(m_controllerModeChoice, 0, wxALIGN_CENTER_VERTICAL);
    ctrlBox->Add(cmRow, 0, wxALL, 3);

    // ── 功能开关 ──────────────────────────────────────────────────────────
    auto* featBox  = new wxStaticBoxSizer(wxVERTICAL, this, TR("config.features_group"));
    auto* featSBox = featBox->GetStaticBox();
    mainSizer->Add(featBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);

    auto* row1 = new wxBoxSizer(wxHORIZONTAL);
    auto* row2 = new wxBoxSizer(wxHORIZONTAL);
    auto* row3 = new wxBoxSizer(wxHORIZONTAL);

    auto makeCheck = [&](wxStaticBox* b, const std::string& label,
                         const std::string& tip) -> wxCheckBox* {
        auto* cb = new wxCheckBox(b, wxID_ANY, wxString::FromUTF8(label));
        if (!tip.empty()) cb->SetToolTip(wxString::FromUTF8(tip));
        return cb;
    };

    m_disableLedCheck    = makeCheck(featSBox, TR("config.disable_led"),    TR("tooltip.disable_led"));
    m_enableUsbSnCheck   = makeCheck(featSBox, TR("config.enable_usb_sn"),  TR("tooltip.enable_usb_sn"));
    m_psShortcutCheck    = makeCheck(featSBox, TR("config.ps_shortcut"),    TR("tooltip.ps_shortcut"));
    m_disableMicCheck    = makeCheck(featSBox, TR("config.disable_mic"),    TR("tooltip.disable_mic"));
    m_disableSpeakerCheck= makeCheck(featSBox, TR("config.disable_speaker"),TR("tooltip.disable_speaker"));
    m_enableWakeCheck    = makeCheck(featSBox, TR("config.enable_wake"),    TR("tooltip.enable_wake"));

    row1->Add(m_disableLedCheck,  0, wxRIGHT, 12);
    row1->Add(m_enableUsbSnCheck, 0);
    row2->Add(m_psShortcutCheck,  0, wxRIGHT, 12);
    row2->Add(m_disableMicCheck,  0);
    row3->Add(m_disableSpeakerCheck, 0, wxRIGHT, 12);
    row3->Add(m_enableWakeCheck,  0);
    featBox->Add(row1, 0, wxALL, 3);
    featBox->Add(row2, 0, wxALL, 3);
    featBox->Add(row3, 0, wxALL, 3);

    // ── 电源管理 ──────────────────────────────────────────────────────────
    auto* pwrBox  = new wxStaticBoxSizer(wxHORIZONTAL, this, TR("config.power_group"));
    auto* pwrSBox = pwrBox->GetStaticBox();
    mainSizer->Add(pwrBox, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 5);

    auto* itLbl = new wxStaticText(pwrSBox, wxID_ANY, TR("config.inactive_time") + ": ",
                                   wxDefaultPosition, wxSize(110, -1));
    m_inactiveTimeSpin = new wxSpinCtrl(pwrSBox, wxID_ANY, "30", wxDefaultPosition,
                                        wxSize(70, -1), wxSP_ARROW_KEYS, 0, 60, 30);
    m_inactiveTimeSpin->SetToolTip(TR("tooltip.inactive_time"));
    itLbl->SetToolTip(TR("tooltip.inactive_time"));
    pwrBox->Add(itLbl,             0, wxALIGN_CENTER_VERTICAL | wxLEFT | wxRIGHT, 4);
    pwrBox->Add(m_inactiveTimeSpin,0, wxALIGN_CENTER_VERTICAL | wxRIGHT, 4);
    pwrBox->Add(new wxStaticText(pwrSBox, wxID_ANY,
                wxString::FromUTF8(TR("config.minutes"))),
                0, wxALIGN_CENTER_VERTICAL);

    SetSizer(mainSizer);
    SetScrollRate(0, 10);
    FitInside();
    enableControls(false);
}

void ConfigPanel::loadFromConfig(const Config_body& cfg)
{
    m_speakerVolumeSlider->SetValue(cfg.speaker_volume);
    m_speakerVolumeVal->SetLabel(std::to_string(cfg.speaker_volume));

    m_headsetVolumeSlider->SetValue(cfg.headset_volume);
    m_headsetVolumeVal->SetLabel(std::to_string(cfg.headset_volume));

    m_speakerGainSlider->SetValue(cfg.speaker_gain);
    m_speakerGainVal->SetLabel(std::to_string(cfg.speaker_gain));

    m_audioBufferSlider->SetValue(cfg.audio_buffer_length);
    m_audioBufferVal->SetLabel(std::to_string(cfg.audio_buffer_length));

    int hgIdx = static_cast<int>((cfg.haptics_gain - 1.0f) * 10.0f + 0.5f);
    m_hapticsGainSlider->SetValue(std::max(0, std::min(10, hgIdx)));
    char buf[8];
    std::snprintf(buf, sizeof(buf), "%.1f", cfg.haptics_gain);
    m_hapticsGainVal->SetLabel(buf);

    m_pollingRateChoice->SetSelection(cfg.polling_rate_mode);
    m_controllerModeChoice->SetSelection(cfg.controller_mode);

    m_disableLedCheck->SetValue(cfg.disable_pico_led != 0);
    m_enableUsbSnCheck->SetValue(cfg.enable_usb_sn != 0);
    m_psShortcutCheck->SetValue(cfg.ps_shortcut_enabled != 0);
    m_disableMicCheck->SetValue(cfg.disable_mic != 0);
    m_disableSpeakerCheck->SetValue(cfg.disable_speaker != 0);
    m_enableWakeCheck->SetValue(cfg.enable_wake != 0);

    m_inactiveTimeSpin->SetValue(cfg.inactive_time);
}

void ConfigPanel::saveToModel(ConfigModel& model)
{
    model.setSpeakerVolume(static_cast<uint8_t>(m_speakerVolumeSlider->GetValue()));
    model.setHeadsetVolume(static_cast<uint8_t>(m_headsetVolumeSlider->GetValue()));
    model.setSpeakerGain(static_cast<uint8_t>(m_speakerGainSlider->GetValue()));
    model.setAudioBufferLength(static_cast<uint8_t>(m_audioBufferSlider->GetValue()));
    model.setHapticsGain(1.0f + m_hapticsGainSlider->GetValue() * 0.1f);
    model.setPollingRateMode(static_cast<uint8_t>(m_pollingRateChoice->GetSelection()));
    model.setControllerMode(static_cast<uint8_t>(m_controllerModeChoice->GetSelection()));
    model.setDisablePicoLED(m_disableLedCheck->GetValue());
    model.setEnableUSBSN(m_enableUsbSnCheck->GetValue());
    model.setPSShortcutEnabled(m_psShortcutCheck->GetValue());
    model.setDisableMic(m_disableMicCheck->GetValue());
    model.setDisableSpeaker(m_disableSpeakerCheck->GetValue());
    model.setEnableWake(m_enableWakeCheck->GetValue());
    model.setInactiveTime(static_cast<uint8_t>(m_inactiveTimeSpin->GetValue()));
}

void ConfigPanel::enableControls(bool enable)
{
    m_speakerVolumeSlider->Enable(enable);
    m_headsetVolumeSlider->Enable(enable);
    m_speakerGainSlider->Enable(enable);
    m_audioBufferSlider->Enable(enable);
    m_hapticsGainSlider->Enable(enable);
    m_pollingRateChoice->Enable(enable);
    m_controllerModeChoice->Enable(enable);
    m_disableLedCheck->Enable(enable);
    m_enableUsbSnCheck->Enable(enable);
    m_psShortcutCheck->Enable(enable);
    m_disableMicCheck->Enable(enable);
    m_disableSpeakerCheck->Enable(enable);
    m_enableWakeCheck->Enable(enable);
    m_inactiveTimeSpin->Enable(enable);
}
