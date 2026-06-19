#ifndef DS5DONGLE_STATUS_PANEL_H
#define DS5DONGLE_STATUS_PANEL_H

#include <wx/wx.h>
#include <wx/gauge.h>
#include "AppIDs.h"

class StatusPanel : public wxPanel {
public:
    StatusPanel(wxWindow* parent);

    void setConnected(bool connected);
    void setFirmwareVersion(const std::string& version);
    void setRSSI(int8_t rssi);
    void setAudioStatus(bool micActive, bool speakerActive);
    void enableControls(bool enable);

private:
    wxStaticText* m_statusLabel;
    wxStaticText* m_firmwareLabel;
    wxGauge*      m_rssiGauge;
    wxStaticText* m_rssiLabel;
    wxStaticText* m_micLabel;
    wxStaticText* m_speakerLabel;
    wxButton*     m_connectBtn;
    wxButton*     m_readBtn;
    wxButton*     m_saveBtn;
    wxButton*     m_resetBtn;
};

#endif // DS5DONGLE_STATUS_PANEL_H
