#include "BLEScanDialog.h"
#include <wx/evtloop.h>

//(*InternalHeaders(BLEScanDialog)
#include <wx/intl.h>
#include <wx/string.h>
//*)

//(*IdInit(BLEScanDialog)
const long BLEScanDialog::ID_MESSAGE = wxNewId();
const long BLEScanDialog::ID_PROGRESS = wxNewId();
const long BLEScanDialog::ID_CANCELBUTTON = wxNewId();
//*)

BEGIN_EVENT_TABLE(BLEScanDialog,wxDialog)
    //(*EventTable(BLEScanDialog)
    //*)
END_EVENT_TABLE()

BLEScanDialog::BLEScanDialog(wxWindow* parent,wxWindowID id,const wxPoint& pos,const wxSize& size)
{
    //(*Initialize(BLEScanDialog)
    Create(parent, wxID_ANY, _("Bluetooth LE"), wxDefaultPosition, wxDefaultSize, wxDEFAULT_DIALOG_STYLE, _T("wxID_ANY"));
    SetClientSize(wxSize(380,122));
    Message = new wxStaticText(this, ID_MESSAGE, _("Recherche des radios BLE..."), wxPoint(16,14), wxSize(348,21), 0, _T("ID_MESSAGE"));
    Progress = new wxGauge(this, ID_PROGRESS, 100, wxPoint(16,43), wxSize(348,18), 0, wxDefaultValidator, _T("ID_PROGRESS"));
    CancelButton = new wxButton(this, ID_CANCELBUTTON, _("Annuler"), wxPoint(268,78), wxSize(96,28), 0, wxDefaultValidator, _T("ID_CANCELBUTTON"));

    Connect(ID_CANCELBUTTON,wxEVT_COMMAND_BUTTON_CLICKED,(wxObjectEventFunction)&BLEScanDialog::OnCancel);
    Connect(wxID_ANY,wxEVT_CLOSE_WINDOW,(wxObjectEventFunction)&BLEScanDialog::OnClose);
    //*)

    cancelled = false;
    SetEscapeId(ID_CANCELBUTTON);
    CentreOnParent();
}

BLEScanDialog::~BLEScanDialog()
{
    //(*Destroy(BLEScanDialog)
    //*)
}

// Run on the modal event loop. The existing BLE worker owns all WinRT calls.
// Cancel must leave the dialog alive until the worker has acknowledged it.
int BLEScanDialog::Run(const Operation& operation, bool connecting)
{
    if (connecting) Message->SetLabel(_("Connexion au service UART..."));
    int result = 94;
    CallAfter([this, &operation, &result]() {
        if (!IsModal()) return;
        if (!cancelled) result = operation(&BLEScanDialog::Pulse, this);
        if (cancelled) result = 94;
        EndModal(result == 0 ? wxID_OK : wxID_CANCEL);
    });
    ShowModal();
    return result;
}

bool BLEScanDialog::Pulse(void* data)
{
    BLEScanDialog* dlg = static_cast<BLEScanDialog*>(data);
    dlg->Progress->Pulse();
    wxEventLoopBase* loop = wxEventLoopBase::GetActive();
    if (loop) loop->YieldFor(wxEVT_CATEGORY_UI | wxEVT_CATEGORY_USER_INPUT);
    return !dlg->cancelled;
}

void BLEScanDialog::RequestCancel()
{
    cancelled = true;
    CancelButton->Disable();
    Message->SetLabel(_("Annulation..."));
}

void BLEScanDialog::OnCancel(wxCommandEvent&)
{
    RequestCancel();
}

void BLEScanDialog::OnClose(wxCloseEvent& event)
{
    RequestCancel();
    if (event.CanVeto()) event.Veto();
}
