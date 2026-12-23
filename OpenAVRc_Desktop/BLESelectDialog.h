#ifndef BLESELECTDIALOG_H
#define BLESELECTDIALOG_H

//(*Headers(BLESelectDialog)
#include <wx/button.h>
#include <wx/dialog.h>
#include <wx/listbox.h>
#include <wx/stattext.h>
//*)

class BLESelectDialog: public wxDialog
{
public:
    BLESelectDialog(wxWindow* parent,wxWindowID id=wxID_ANY,const wxPoint& pos=wxDefaultPosition,const wxSize& size=wxDefaultSize);
    virtual ~BLESelectDialog();
    void SetChoices(const wxArrayString& items);
    int GetSelection() const;
    wxString GetStringSelection() const;

    //(*Declarations(BLESelectDialog)
    wxStaticText* Message;
    wxListBox* Radios;
    wxButton* AcceptButton;
    wxButton* CancelButton;
    //*)

protected:
    //(*Identifiers(BLESelectDialog)
    static const long ID_MESSAGE;
    static const long ID_RADIOS;
    static const long ID_ACCEPTBUTTON;
    static const long ID_CANCELBUTTON;
    //*)

private:
    //(*Handlers(BLESelectDialog)
    void OnAccept(wxCommandEvent& event);
    void OnCancel(wxCommandEvent& event);
    //*)
    DECLARE_EVENT_TABLE()
};
#endif
