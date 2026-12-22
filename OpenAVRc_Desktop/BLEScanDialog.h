#ifndef BLESCANDIALOG_H
#define BLESCANDIALOG_H

#include <functional>
//(*Headers(BLEScanDialog)
#include <wx/button.h>
#include <wx/dialog.h>
#include <wx/gauge.h>
#include <wx/stattext.h>
//*)

class BLEScanDialog: public wxDialog
{
public:
    BLEScanDialog(wxWindow* parent,wxWindowID id=wxID_ANY,const wxPoint& pos=wxDefaultPosition,const wxSize& size=wxDefaultSize);
    virtual ~BLEScanDialog();
    typedef std::function<int(bool (*)(void*),void*)> Operation;
    int Run(const Operation& operation, bool connecting=false);

    //(*Declarations(BLEScanDialog)
    wxStaticText* Message;
    wxGauge* Progress;
    wxButton* CancelButton;
    //*)

protected:
    //(*Identifiers(BLEScanDialog)
    static const long ID_MESSAGE;
    static const long ID_PROGRESS;
    static const long ID_CANCELBUTTON;
    //*)

private:
    //(*Handlers(BLEScanDialog)
    void OnCancel(wxCommandEvent& event);
    void OnClose(wxCloseEvent& event);
    //*)
    static bool Pulse(void* data);
    void RequestCancel();
    bool cancelled;
    DECLARE_EVENT_TABLE()
};
#endif
