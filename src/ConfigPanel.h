#ifndef DS5DONGLE_CONFIG_PANEL_H
#define DS5DONGLE_CONFIG_PANEL_H

#include <wx/wx.h>
#include <wx/spinctrl.h>
#include <wx/scrolwin.h>
#include "Config.h"
#include "ConfigModel.h"

class ConfigPanel : public wxScrolledWindow {
public:
    ConfigPanel(wxWindow* parent);

    void loadFromConfig(const Config_body& config);
    void saveToModel(ConfigModel& model);
    void enableControls(bool enable);

private:
    // 音频
    wxSlider*      m_speakerVolumeSlider;
    wxStaticText*  m_speakerVolumeVal;
    wxSlider*      m_headsetVolumeSlider;
    wxStaticText*  m_headsetVolumeVal;
    wxSlider*      m_speakerGainSlider;
    wxStaticText*  m_speakerGainVal;
    wxSlider*      m_audioBufferSlider;
    wxStaticText*  m_audioBufferVal;

    // 触觉
    wxSlider*      m_hapticsGainSlider;   // 0-10 → 1.0-2.0
    wxStaticText*  m_hapticsGainVal;

    // 控制器
    wxChoice*      m_pollingRateChoice;
    wxChoice*      m_controllerModeChoice;

    // 功能开关
    wxCheckBox*    m_disableLedCheck;
    wxCheckBox*    m_enableUsbSnCheck;
    wxCheckBox*    m_psShortcutCheck;
    wxCheckBox*    m_disableMicCheck;
    wxCheckBox*    m_disableSpeakerCheck;
    wxCheckBox*    m_enableWakeCheck;

    // 电源管理
    wxSpinCtrl*    m_inactiveTimeSpin;

    // 构建辅助：一行 label + slider + val_label
    wxSizer* MakeSliderRow(wxStaticBox* box, const wxString& label,
                           const wxString& tip, int min, int max,
                           wxSlider*& sliderOut, wxStaticText*& valOut);
};

#endif // DS5DONGLE_CONFIG_PANEL_H
