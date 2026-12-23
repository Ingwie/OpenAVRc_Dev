#include "BLESelectDialog.h"

//(*InternalHeaders(BLESelectDialog)
#include <wx/intl.h>
#include <wx/string.h>
//*)

//(*IdInit(BLESelectDialog)
const long BLESelectDialog::ID_MESSAGE = wxNewId();
const long BLESelectDialog::ID_RADIOS = wxNewId();
const long BLESelectDialog::ID_ACCEPTBUTTON = wxNewId();
const long BLESelectDialog::ID_CANCELBUTTON = wxNewId();
//*)

BEGIN_EVENT_TABLE(BLESelectDialog,wxDialog)
    //(*EventTable(BLESelectDialog)
    //*)
END_EVENT_TABLE()

BLESelectDialog::BLESelectDialog(wxWindow* parent,wxWindowID id,const wxPoint& pos,const wxSize& size)
{
    //(*Initialize(BLESelectDialog)
    Create(parent, wxID_ANY, _("Bluetooth LE"), wxDefaultPosition, wxDefaultSize, wxDEFAULT_DIALOG_STYLE, _T("wxID_ANY"));
    SetClientSize(wxSize(408,236));
    Message = new wxStaticText(this, ID_MESSAGE, _("Choisir la radio OpenAVRc"), wxPoint(16,14), wxSize(376,21), 0, _T("ID_MESSAGE"));
    Radios = new wxListBox(this, ID_RADIOS, wxPoint(16,40), wxSize(376,136), 0, 0, wxLB_SINGLE|wxLB_HSCROLL, wxDefaultValidator, _T("ID_RADIOS"));
    AcceptButton = new wxButton(this, ID_ACCEPTBUTTON, _("OK"), wxPoint(192,192), wxSize(96,28), 0, wxDefaultValidator, _T("ID_ACCEPTBUTTON"));
    CancelButton = new wxButton(this, ID_CANCELBUTTON, _("Annuler"), wxPoint(296,192), wxSize(96,28), 0, wxDefaultValidator, _T("ID_CANCELBUTTON"));

    Connect(ID_RADIOS,wxEVT_COMMAND_LISTBOX_DOUBLECLICKED,(wxObjectEventFunction)&BLESelectDialog::OnAccept);
    Connect(ID_ACCEPTBUTTON,wxEVT_COMMAND_BUTTON_CLICKED,(wxObjectEventFunction)&BLESelectDialog::OnAccept);
    Connect(ID_CANCELBUTTON,wxEVT_COMMAND_BUTTON_CLICKED,(wxObjectEventFunction)&BLESelectDialog::OnCancel);
    //*)

    AcceptButton->SetDefault();
    SetEscapeId(ID_CANCELBUTTON);
    CentreOnParent();
}

BLESelectDialog::~BLESelectDialog()
{
    //(*Destroy(BLESelectDialog)
    //*)
}

void BLESelectDialog::SetChoices(const wxArrayString& items)
{
    Radios->Set(items);
    AcceptButton->Enable(!items.IsEmpty());
    if (!items.IsEmpty()) Radios->SetSelection(0);
    Radios->SetFocus();
}

int BLESelectDialog::GetSelection() const
{
    return Radios->GetSelection();
}

wxString BLESelectDialog::GetStringSelection() const
{
    return Radios->GetStringSelection();
}

void BLESelectDialog::OnAccept(wxCommandEvent&)
{
    if (GetSelection() != wxNOT_FOUND) EndModal(wxID_OK);
}

void BLESelectDialog::OnCancel(wxCommandEvent&)
{
    EndModal(wxID_CANCEL);
}
