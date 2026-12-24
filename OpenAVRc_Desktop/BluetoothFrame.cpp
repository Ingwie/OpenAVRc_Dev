/*
**************************************************************************
*                                                                        *
*                 ____                ___ _   _____                      *
*                / __ \___  ___ ___  / _ | | / / _ \____                 *
*               / /_/ / _ \/ -_) _ \/ __ | |/ / , _/ __/                 *
*               \____/ .__/\__/_//_/_/ |_|___/_/|_|\__/                  *
*                   /_/                                                  *
*                                                                        *
*              This file is part of the OpenAVRc project.                *
*                                                                        *
*                         Based on code(s) named :                       *
*             OpenTx - https://github.com/opentx/opentx                  *
*             Deviation - https://www.deviationtx.com/                   *
*                                                                        *
*                Only AVR code here for visibility ;-)                   *
*                                                                        *
*   OpenAVRc is free software: you can redistribute it and/or modify     *
*   it under the terms of the GNU General Public License as published by *
*   the Free Software Foundation, either version 2 of the License, or    *
*   (at your option) any later version.                                  *
*                                                                        *
*   OpenAVRc is distributed in the hope that it will be useful,          *
*   but WITHOUT ANY WARRANTY; without even the implied warranty of       *
*   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the        *
*   GNU General Public License for more details.                         *
*                                                                        *
*       License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html          *
*                                                                        *
**************************************************************************
*/

#include <wx/msgdlg.h>
#ifdef USESERIAL
#include "BLEScanDialog.h"
#include "BLESelectDialog.h"
#endif


#include "BluetoothFrame.h"
#include "../OpenAVRc/thirdparty/xmodem/xmodem.cpp"

#define SD_ROOT ("/")

#define START_TIMOUT() \
 timout = true;        \
 TimerRX.StartOnce(200);

#define IS_SD_DIR(x)       \
 ((x.StartsWith("[")) && (x.EndsWith("]"))) // x is a wxString

#define IS_SD_ROOT(x)       \
 (x == SD_ROOT) // x is a wxString

#if defined(__UNIX__)
 wxString slashChar = "/";
#else
 wxString slashChar = "\\";
 #endif

#ifdef USESERIAL
Tserial *BTComPort;
#endif // USESERIAL

#if defined(USE_TCP_LINK)
TcpServer * dynTcpServer = NULL;
TcpClient * dynTcpClient = NULL;
TcpConnectionOut * dynTcpConnectionOut = NULL;
TcpConnectionIn * dynTcpConnectionIn = NULL;
wxString hostName;
wxString TcpServerName;
wxString TcpExtServerName;
wxString TcpTopicName;
wxString tcpResponce;
#endif

//popup menu ID
enum MenuIDs {POPUP_ID_DELETE = wxID_HIGHEST + 1, POPUP_ID_CREATE_REPERTORY};

extern wxString AppPath;
//(*InternalHeaders(BluetoothFrame)
#include <wx/artprov.h>
#include <wx/bitmap.h>
#include <wx/image.h>
#include <wx/intl.h>
#include <wx/string.h>
//*)

//(*IdInit(BluetoothFrame)
const wxWindowID BluetoothFrame::ID_STATICBOX1 = wxNewId();
const wxWindowID BluetoothFrame::ID_COMBOBOX1 = wxNewId();
const wxWindowID BluetoothFrame::ID_BLESTATUS = wxNewId();
const wxWindowID BluetoothFrame::ID_STATICTEXT1 = wxNewId();
const wxWindowID BluetoothFrame::ID_STATICTEXT2 = wxNewId();
const wxWindowID BluetoothFrame::ID_STATICTEXT3 = wxNewId();
const wxWindowID BluetoothFrame::ID_STATICTEXT4 = wxNewId();
const wxWindowID BluetoothFrame::ID_REBOOTBUTTON = wxNewId();
const wxWindowID BluetoothFrame::ID_STATICBOX2 = wxNewId();
const wxWindowID BluetoothFrame::ID_STATICBOXSD = wxNewId();
const wxWindowID BluetoothFrame::ID_TREECTRLSD = wxNewId();
const wxWindowID BluetoothFrame::ID_GENERICDIRCTRL1 = wxNewId();
const wxWindowID BluetoothFrame::ID_BITMAPBUTTONREFRESH = wxNewId();
const wxWindowID BluetoothFrame::ID_GAUGE = wxNewId();
const wxWindowID BluetoothFrame::ID_PANEL1 = wxNewId();
const wxWindowID BluetoothFrame::ID_TIMERRX = wxNewId();
//*)

BEGIN_EVENT_TABLE(BluetoothFrame,wxFrame)
//(*EventTable(BluetoothFrame)
//*)
END_EVENT_TABLE()

BluetoothFrame::BluetoothFrame(wxWindow* parent,wxWindowID id,const wxPoint& pos,const wxSize& size)
{
//(*Initialize(BluetoothFrame)
Create(parent, wxID_ANY, _("Bluetooth"), wxDefaultPosition, wxDefaultSize, wxDEFAULT_DIALOG_STYLE, _T("wxID_ANY"));
SetClientSize(wxSize(645,409));
Panel1 = new wxPanel(this, ID_PANEL1, wxPoint(392,176), wxDefaultSize, wxTAB_TRAVERSAL, _T("ID_PANEL1"));
StaticBoxCom = new wxStaticBox(Panel1, ID_STATICBOX1, _("Communication"), wxPoint(8,8), wxSize(624,88), 0, _T("ID_STATICBOX1"));
ComboBoxCom = new wxComboBox(Panel1, ID_COMBOBOX1, wxEmptyString, wxPoint(64,32), wxSize(80,23), 0, 0, wxCB_READONLY, wxDefaultValidator, _T("ID_COMBOBOX1"));
BleStatus = new wxStaticText(Panel1, ID_BLESTATUS, wxEmptyString, wxPoint(152,34), wxSize(152,20), wxST_NO_AUTORESIZE, _T("ID_BLESTATUS"));
StaticText1 = new wxStaticText(Panel1, ID_STATICTEXT1, _("Port :"), wxPoint(16,32), wxSize(40,16), wxALIGN_RIGHT, _T("ID_STATICTEXT1"));
StaticText2 = new wxStaticText(Panel1, ID_STATICTEXT2, _("M�moire libre :"), wxPoint(160,32), wxSize(96,16), wxALIGN_RIGHT, _T("ID_STATICTEXT2"));
StaticTextFreeMem = new wxStaticText(Panel1, ID_STATICTEXT3, _T("------"), wxPoint(264,32), wxSize(56,16), wxALIGN_LEFT, _T("ID_STATICTEXT3"));
StaticTextVersion = new wxStaticText(Panel1, ID_STATICTEXT4, wxEmptyString, wxPoint(24,64), wxSize(360,16), 0, _T("ID_STATICTEXT4"));
BitmapButtonReboot = new wxBitmapButton(Panel1, ID_REBOOTBUTTON, wxArtProvider::GetBitmap(wxART_MAKE_ART_ID_FROM_STR(_T("wxART_WARNING")),wxART_BUTTON), wxPoint(568,24), wxSize(48,24), wxBU_AUTODRAW, wxDefaultValidator, _T("ID_REBOOTBUTTON"));
BitmapButtonReboot->SetToolTip(_("Red�marrer"));
StaticBoxLocal1 = new wxStaticBox(Panel1, ID_STATICBOX2, _("Local"), wxPoint(8,104), wxSize(216,296), 0, _T("ID_STATICBOX2"));
StaticBoxSD = new wxStaticBox(Panel1, ID_STATICBOXSD, _("Carte SD"), wxPoint(232,104), wxSize(216,296), 0, _T("ID_STATICBOXSD"));
TctrlSd = new wxTreeCtrl(Panel1, ID_TREECTRLSD, wxPoint(240,120), wxSize(200,272), wxTR_DEFAULT_STYLE, wxDefaultValidator, _T("ID_TREECTRLSD"));
DirCtrl = new wxGenericDirCtrl(Panel1, ID_GENERICDIRCTRL1, wxEmptyString, wxPoint(16,120), wxSize(200,272), 0, wxEmptyString, 0, _T("ID_GENERICDIRCTRL1"));
BitmapButtonRefresh = new wxBitmapButton(Panel1, ID_BITMAPBUTTONREFRESH, wxArtProvider::GetBitmap(wxART_MAKE_ART_ID_FROM_STR(_T("wxART_REDO")),wxART_BUTTON), wxPoint(568,56), wxSize(48,24), wxBU_AUTODRAW, wxDefaultValidator, _T("ID_BITMAPBUTTONREFRESH"));
BitmapButtonRefresh->SetToolTip(_("Rafraichir"));
Gauge = new wxGauge(Panel1, ID_GAUGE, 100, wxPoint(328,24), wxSize(224,16), 0, wxDefaultValidator, _T("ID_GAUGE"));
TimerRX.SetOwner(this, ID_TIMERRX);
TimerRX.Start(200, true);

Connect(ID_COMBOBOX1, wxEVT_COMMAND_COMBOBOX_SELECTED, (wxObjectEventFunction)&BluetoothFrame::OnComboBoxComSelected);
Connect(ID_COMBOBOX1, wxEVT_COMMAND_COMBOBOX_DROPDOWN, (wxObjectEventFunction)&BluetoothFrame::OnComboBoxComDropdown);
Connect(ID_REBOOTBUTTON, wxEVT_COMMAND_BUTTON_CLICKED, (wxObjectEventFunction)&BluetoothFrame::OnBitmapButtonRebootClick);
Connect(ID_TREECTRLSD, wxEVT_COMMAND_TREE_BEGIN_DRAG, (wxObjectEventFunction)&BluetoothFrame::OnTctrlSdBeginDrag);
Connect(ID_TREECTRLSD, wxEVT_COMMAND_TREE_ITEM_RIGHT_CLICK, (wxObjectEventFunction)&BluetoothFrame::OnTctrlSdItemRightClick);
Connect(ID_BITMAPBUTTONREFRESH, wxEVT_COMMAND_BUTTON_CLICKED, (wxObjectEventFunction)&BluetoothFrame::OnBitmapButtonRefreshClick);
Connect(ID_TIMERRX, wxEVT_TIMER, (wxObjectEventFunction)&BluetoothFrame::OnTimerRXTrigger);
Connect(wxID_ANY, wxEVT_CLOSE_WINDOW, (wxObjectEventFunction)&BluetoothFrame::OnClose);
//*)

 {
  SetIcon(wxICON(oavrc_icon));
 }

 Connect(wxID_ANY, wxEVT_COMMAND_MENU_SELECTED, (wxObjectEventFunction)&BluetoothFrame::OnSdPopupChoice);
 DirCtrl->Connect(wxID_ANY, wxEVT_TREE_BEGIN_DRAG, wxTreeEventHandler(BluetoothFrame::OnDirCtrlBeginDrag), NULL, this);
 DirCtrl->SetPath(AppPath + slashChar + "SD" + slashChar);
#ifdef USESERIAL
 BTComPort = new Tserial();
#endif // USESERIAL
 comIsValid = false;
 uCLI = "uCLI>";

 DnD_TctrlSd_Txt * txtTctrlSdDropTarget = new DnD_TctrlSd_Txt(this);
 txtTctrlSdDropTarget->SetDataObject(new wxTextDataObject());
 TctrlSd->SetDropTarget(txtTctrlSdDropTarget); //Enable droping objects on SD

 DnD_DirCtrl_Txt * txtDirCtrlDropTarget = new DnD_DirCtrl_Txt(this);
 txtDirCtrlDropTarget->SetDataObject(new wxTextDataObject());
 DirCtrl->SetDropTarget(txtDirCtrlDropTarget); //Enable droping objects on HDD

#if defined(USE_TCP_LINK)
 TcpLink();
#endif
}

BluetoothFrame::~BluetoothFrame()
{
//(*Destroy(BluetoothFrame)
//*)
}

void BluetoothFrame::OnClose(wxCloseEvent& event)
{
#ifdef USESERIAL
 if (BTComPort != NULL) delete BTComPort;
#endif // USESERIAL
#if defined(USE_TCP_LINK)
 if (dynTcpConnectionOut != NULL) delete dynTcpConnectionOut;
 if (dynTcpConnectionIn != NULL) delete dynTcpConnectionIn;
 if (dynTcpClient != NULL) delete dynTcpClient;
 if (dynTcpServer != NULL) delete dynTcpServer;
#endif
 OpenAVRc_DesktopFrame *parent = wxDynamicCast(this->GetParent(), OpenAVRc_DesktopFrame);
 if(parent)
  parent->EnableBluetoothSelectedMenu();
 Destroy();
}

void BluetoothFrame::DetectSerial()
{
#ifdef USESERIAL
 ComboBoxCom->Append("BLE");
 TCHAR Devices [5000];
 for(int i=0; i<255; i++) // checking ports from COM0 to COM255
  {
   wxString str;
   str = str.Format(wxT("%i"),i);
   wxString ComName = "COM"+str; // converting to COM0, COM1, COM2
   long test = QueryDosDevice(ComName.c_str(), Devices, 5000); //Win32(64) API only
   if (test!=0) //QueryDosDevice returns zero if it didn't find an object
    {
     ComboBoxCom->Insert(ComName,0); // add to the ComboBox
    }
  }
#endif // USESERIAL
}

void BluetoothFrame::ConnectBTCom(wxString name)
{
 int error = 1;
#ifdef USESERIAL
 char comMame[10];
 strncpy(comMame, (const char*)name.mb_str(wxConvUTF8), 10);
 assert(BTComPort);
 wxBusyCursor wait;
 comIsValid = false;
 BleStatus->SetLabel(wxEmptyString);
 if(name == "BLE")
  {
   std::vector<std::wstring> labels;
   {
    BLEScanDialog dlg(this);
    error = dlg.Run([&labels](bool (*pulse)(void*),void* user) {
     return BTComPort->scanBle(labels,pulse,user);
    });
   }
   if(error == 0)
    {
     wxArrayString choices;
     for(size_t i=0;i<labels.size();++i) choices.Add(wxString(labels[i].c_str()));
     BLESelectDialog choose(this);
     choose.SetChoices(choices);
     if(choose.ShowModal()!=wxID_OK) error=94;
     else
      {
       const int selected = choose.GetSelection();
       BLEScanDialog dlg(this);
       error=dlg.Run([selected](bool (*pulse)(void*),void* user) {
        return BTComPort->connectBle(selected,pulse,user);
       },true);
       if(!error)
        {
         const wxString peer=choose.GetStringSelection();
         BleStatus->SetLabel("BLE  " + peer.BeforeFirst(' ').Left(15));
         BleStatus->SetToolTip(peer);
        }
      }
    }
   if(error)
    {
     BTComPort->disconnect();
     BleStatus->SetLabel(_("BLE hors ligne"));
     if(error!=94)
       wxMessageBox(error==92 ? _("Aucun service BLE UART trouvé. Vérifier le C3 et la radio.") :
                    _("Connexion BLE impossible. Voir %TEMP%\\OpenAVRc_BLE.log"),
                    _("Bluetooth LE"),wxOK|wxICON_WARNING,this);
     return;
    }
  }
 else error = BTComPort->connect(comMame, 115200, spNONE);
#endif // USESERIAL
 if (error == 0)
  {
   comIsValid = true;
#ifdef USESERIAL
   if (BTComPort->hasSlaveReservation())
    BleStatus->SetLabel("TRAINER DISABLED");
#endif
   Gauge->SetRange(100);
   Gauge->SetValue(0);
   if(getAndShowRam()=="BLE_ERROR") return;
   Gauge->SetValue(10);
   getAndShowVer();
   Gauge->SetValue(20);
   Populate_SD();
  }
 else
  {
   wxMessageBox(wxString::Format(_("Erreur du port COM (%d)."), (int)error));
  }
}

void BluetoothFrame::OnComboBoxComDropdown(wxCommandEvent& event)
{
 Gauge->Pulse();
#ifdef USESERIAL
 comIsValid = false;
 BTComPort->disconnect();
#endif // USESERIAL
 BleStatus->SetLabel(wxEmptyString);
 BleStatus->UnsetToolTip();
 ComboBoxCom->Clear();
 ComboBoxCom->Append("SimuFram");
 StaticTextFreeMem->SetLabel("------");
 StaticTextFreeMem->Update();
 StaticTextVersion->SetLabel("");
 StaticTextVersion->Update();
 TctrlSd->DeleteAllItems();
 DetectSerial();
}

void BluetoothFrame::OnComboBoxComSelected(wxCommandEvent& event)
{
 ConnectBTCom(ComboBoxCom->GetValue());
}

void BluetoothFrame::OnTimerRXTrigger(wxTimerEvent& event)
{
 timout = false;
}

wxString BluetoothFrame::sendCmdAndWaitForResp(wxString BTcommand, wxString* BTanwser)
{
 if (comIsValid)
  {
#ifdef USESERIAL
   if (!BTComPort->isBle()) Tserial::sppLog("uCLI command: %s", (const char*)BTcommand.mb_str(wxConvUTF8));
   if (!BTComPort->isBle() && !BTComPort->refreshSlaveReservation())
    {
     comIsValid = false;
     BTComPort->disconnect();
     BleStatus->SetLabel(wxEmptyString);
     return "ERR";
    }
   BTComPort->flush();  // flush buffer

   int16_t l = BTcommand.length();
   if (l != 0)
    {
     if(BTComPort->isBle())
      {
       const wxCharBuffer utf8=BTcommand.mb_str(wxConvUTF8);
       int sent = utf8.data() ? BTComPort->bleCommand(utf8.data(),strlen(utf8.data())) : 0;
       if(sent == -8) return "-8";
       if(!sent)
        {
         comIsValid = false;
         BTComPort->disconnect();
         BleStatus->SetLabel(_("BLE hors ligne"));
         wxMessageBox(_("BLE - voir %TEMP%\\OpenAVRc_BLE.log"));
         return "ERR";
        }
       // Keep the first NAK in the receive queue for XSend.
       if(BTcommand.StartsWith("cp xmdm ") ||
          (BTcommand.StartsWith("cp SD") && BTcommand.EndsWith(" xmdm"))) return "";
      }
     else
      {
     if(l > 99) return "ERR";
     char cstring[100];
     strncpy(cstring, (const char*)BTcommand.mb_str(wxConvUTF8), l);
     char CRLF[2] = {'\r','\n'};
     BTComPort->sendArray(cstring, l); // Send uCli command
     BTComPort->sendArray(CRLF, 2); // Send EOL+CR
      }
     wxBusyCursor wait;
     wxWindowDisabler protect(BTComPort->isBle());
     int Num = BTComPort->getNbrOfBytes();

     for( int i=0; i<10; ++i)
      {
       START_TIMOUT();
       do
        {
         wxYieldIfNeeded();
         if(BTComPort->isBle()) wxMilliSleep(2);
        }
       while (timout);
       int newNum = BTComPort->getNbrOfBytes();
       if (BTComPort->isBle() && !newNum && !BTcommand.StartsWith("cp ")) continue;
       if (newNum > Num) Num = newNum;
       else break;
      }
     if (Num)
      {
       char buffer[Num+1] = {0};
       BTComPort->getArray(buffer, Num);
       *BTanwser = (const char*)(buffer);
       wxString tmp = BTanwser->BeforeFirst(wxUniChar('\r'));
       tmp = tmp.AfterFirst(wxUniChar('>'));
       *BTanwser = BTanwser->AfterFirst(wxUniChar('\n'));
       return tmp;
      }
    }
#endif // USESERIAL
  }
#if defined(USE_TCP_LINK)
  if ((dynTcpConnectionIn != NULL) && (dynTcpConnectionOut != NULL))
  {
    tcpResponce.clear(); // flush
    dynTcpConnectionOut->Poke(TcpTopicName,BTcommand);
    wxMilliSleep(100);
    BTanwser->clear();
    wxBusyCursor wait;

     for( int i=0; i<10; ++i)
      {
       START_TIMOUT();
       do
        {
         wxYieldIfNeeded();
         wxMilliSleep(10);
        }
       while (timout);
       if (tcpResponce.size() > 0) {
       *BTanwser += tcpResponce;
       tcpResponce.clear();
       }
       else break;
      }
//       wxMessageBox(*BTanwser);
       wxString tmp = BTanwser->BeforeFirst(wxUniChar('\r'));
       tmp = tmp.AfterFirst(wxUniChar('>'));
       *BTanwser = BTanwser->AfterFirst(wxUniChar('\n'));

    return tmp;
  }
#endif
 return "ERR";
}

void BluetoothFrame::OnBitmapButtonRebootClick(wxCommandEvent& event)
{
 char Reboot[] = {'r','e','b','o','o','t','\r','\n'};
#ifdef USESERIAL
 if(BTComPort->isBle()) BTComPort->bleCommand("reboot",6);
 else BTComPort->sendArray(Reboot, sizeof(Reboot)); // Send BTcommand
#endif // USESERIAL
 OnComboBoxComDropdown(event);
}

void BluetoothFrame::OnBitmapButtonRefreshClick(wxCommandEvent& event)
{
#if defined(USE_TCP_LINK)
 if ((comIsValid) || ((dynTcpConnectionOut != NULL) && (dynTcpConnectionIn != NULL)))
#else
 if (comIsValid)
#endif // defined
 {
   wxBusyCursor wait;
   Gauge->SetRange(100);
   Gauge->SetValue(0);
   if(getAndShowRam()=="BLE_ERROR") return;
   Gauge->SetValue(10);
   getAndShowVer();
   Gauge->SetValue(15);
   Populate_SD();
  }
}

wxString BluetoothFrame::getAndShowRam()
{
 wxString ram;
#ifdef USESERIAL
 const bool wasBle = BTComPort->isBle();
#endif
 sendCmdAndWaitForResp("ram", &ram);
#ifdef USESERIAL
 if(wasBle && (!comIsValid || !ram.Contains("bytes")))
  {
   bool report = comIsValid;
   comIsValid = false;
   BTComPort->disconnect();
   BleStatus->SetLabel(_("BLE hors ligne"));
   if(report) wxMessageBox(_("Aucune réponse RAM valide. Vérifier le mode Desktop du C3 et quitter le menu BT de la radio."));
   return "BLE_ERROR";
  }
#endif
 ram.BeforeFirst('\r'); // remove all after \r (\n)
 StaticTextFreeMem->SetLabel(ram);
 StaticTextFreeMem->Update();
 return ram;
}

wxString BluetoothFrame::getAndShowVer()
{
 wxString ver;
 sendCmdAndWaitForResp("ver", &ver);
 ver.BeforeFirst('\r'); // remove all after \r (\n)
 ver.Replace("\036"," ");
 ver.Replace("\037"," ");
 ver.Replace("\033"," ");
 StaticTextVersion->SetLabel(ver);
 StaticTextVersion->Update();
 return ver;
}

void BluetoothFrame::Populate_Dir(wxTreeItemId * dir)
{
 wxString sourceName = TctrlSd->GetItemText(*dir);
 if IS_SD_DIR(sourceName)
  {
   sourceName.Replace("[","/");
   sourceName.Replace("]","/");
  }
 wxString dirEnt = "";
 sendCmdAndWaitForResp("ls " + sourceName, &dirEnt); // [MODELS]\r\n[LOGS]\r\n[VOICE]\r\n
 dirEnt.Replace("\r\n", "\r", 1);
 wxString tmp = "";
 do
  {
   tmp = dirEnt.BeforeFirst('\r');
   dirEnt.BeforeFirst('\r',&dirEnt);
   TctrlSd->AppendItem(*dir, tmp);
  }
 while (dirEnt != "");
}

void BluetoothFrame::Populate_SD()
{
 TctrlSd->DeleteAllItems(); // first reset all
 wxTreeItemId rootId = TctrlSd->AddRoot(SD_ROOT);
 wxBusyCursor wait;
 Populate_Dir(&rootId);
 Gauge->SetValue(50);
 wxTreeItemIdValue cookie;
 wxTreeItemId child = TctrlSd->GetFirstChild(rootId, cookie);

 while (child.IsOk())
  {
   if IS_SD_DIR(TctrlSd->GetItemText(child))
    {
     Populate_Dir(&child);
    }
   child = TctrlSd->GetNextSibling(child);
  }
 Gauge->SetValue(100);
 TctrlSd->Expand(rootId);
}

wxString BluetoothFrame::GetFullPathTctrlItem(wxTreeItemId item)
{
 wxString path = "";
 wxTreeItemId root = TctrlSd->GetRootItem();
 if (item != root)
  {
   if (item.IsOk())
    {
     path = TctrlSd->GetItemText(item);
     if IS_SD_DIR(path)
      {
       path.Replace("[","");
       path.Replace("]","/");
      }
     wxTreeItemId tmp = item;
     wxString tmpPath;
     do
      {
       tmp = TctrlSd->GetItemParent(tmp);
       if (tmp.IsOk())
        {
         tmpPath = TctrlSd->GetItemText(tmp);
        }
       if IS_SD_DIR(tmpPath)
        {
         tmpPath.Replace("[","");
         tmpPath.Replace("]","/");
        }
       path = tmpPath + path;
      }
     while (tmp != root);
    }
   return path;
  }
 return SD_ROOT;
}

void BluetoothFrame::OnTctrlSdBeginDrag(wxTreeEvent& event) // SD drag
{
 wxTreeItemId item = event.GetItem();
 if (item.IsOk())
  {
    wxDropSource dragSource(this);
    wxTextDataObject dragData(GetFullPathTctrlItem(item));
   if (dragData.GetTextLength())
    {
     dragSource.SetData(dragData);
     dragResult = dragSource.DoDragDrop(wxDrag_DefaultMove);
    }
  }
}

void BluetoothFrame::OnDirCtrlBeginDrag(wxTreeEvent& event) // HDD Drag
{
 wxTreeItemId item = event.GetItem();
 if (item.IsOk())
  {
   DirCtrl->GetTreeCtrl()->SetFocusedItem(item);
   wxString path = DirCtrl->GetFilePath();
   if (path != "")  // Drag only files
    {
      wxDropSource dragSource(this);
      wxTextDataObject dragData(path);
     if (dragData.GetTextLength())
      {
       dragSource.SetData(dragData);
       dragResult = dragSource.DoDragDrop(wxDrag_DefaultMove);
      }
    }
  }
}

void BluetoothFrame::SdToSdCpy(wxString dest, wxString file)
{
 if (comIsValid)
  {
   wxBusyCursor wait;
   if IS_SD_DIR(dest)
    {
     dest.Replace("[","/");
     dest.Replace("]","/");
    }
   wxString uCliCommand = "cp SD" + file + " SD" + dest + file.AfterLast('/');
//wxMessageBox(uCliCommand);
   wxString BTanwser = "";
   sendCmdAndWaitForResp(uCliCommand, &BTanwser);
//wxMessageBox(BTanwser);
   Gauge->SetValue(0);
   Gauge->SetRange(100);
   wxMilliSleep(200);
   Populate_SD();
  }
}

void BluetoothFrame::HddToSdCpy(wxString dest, wxString file)
{
 if (comIsValid)
  {
   wxBusyCursor wait;
   if IS_SD_DIR(dest)
    {
     dest.Replace("[","/");
     dest.Replace("]","/");
    }
   wxFileName fileName(file);
   wxString file2 = fileName.GetFullName();
   file2.Replace(" ","_");
   wxString uCliCommand = "cp xmdm SD" + dest + file2;
//wxMessageBox(uCliCommand);
   wxString BTanwser = "";
   // Probe before adding the optional fourth argument. Old radios reject "size".
   const auto capability = sendCmdAndWaitForResp("size", &BTanwser);
   if(capability == "SIZE1")
    {
     const auto bytes = fileName.GetSize();
     if(bytes == wxInvalidSize || bytes.GetValue() > 2147483647UL)
      { wxMessageBox(_("Taille locale invalide ou supérieure à 2 Gio - 1")); return; }
     uCliCommand += " ";
     uCliCommand += bytes.ToString();
    }
   else if(!capability.EndsWith("err: unknown cmd"))
    { wxMessageBox(_("Pas de réponse valide à la commande size")); return; }
   if(uCliCommand.length() > 99)
    { wxMessageBox(_("Commande cp trop longue")); return; }
   wxString retVal = sendCmdAndWaitForResp(uCliCommand, &BTanwser);
#ifdef USESERIAL
   if(!comIsValid) return;
   if(BTComPort->isBle() && retVal == "-8")
    {
     wxMessageBox(_("Le fichier existe déjà sur la carte SD"));
     return;
    }
   if(!BTComPort->isBle())
#endif
   wxMilliSleep(200);
   Set_BluetoothFrame_Gauge_Pointer(Gauge);
   int ret;
   {
#ifdef USESERIAL
    wxWindowDisabler protect(BTComPort->isBle());
#endif
    ret = XSend(file.c_str());
#ifdef USESERIAL
    if (!BTComPort->isBle()) Tserial::sppLog("XMODEM upload result=%d", ret);
#endif
   }
   if (retVal == "-8") wxMessageBox(_("Le fichier existe déjà"));
   if (ret)
    {
#ifdef USESERIAL
     if(BTComPort->isBle())
      {
       comIsValid = false;
       BTComPort->disconnect();
       BleStatus->SetLabel(_("BLE hors ligne"));
       Gauge->SetRange(100);
       Gauge->SetValue(0);
       wxMessageBox(wxString::Format(_("Transfert BLE interrompu (XMODEM %d). Reconnecter la radio."),ret));
       return;
      }
#endif
     wxMessageBox(wxString::Format(wxT("%i"),ret));
    }
   Gauge->SetValue(0);
   Gauge->SetRange(100);
   wxMilliSleep(200);
   Populate_SD();
  }
}

#if defined(USESERIAL) && defined(__WXMSW__)
#include "serial/ble_download.h"
struct DesktopDownload {
 wxFile out;
 wxGauge* gauge;
 DWORD lastPump;
 FILE* journal;
 DesktopDownload(wxGauge* g):gauge(g),lastPump(GetTickCount()),journal(NULL)
 {
  wchar_t path[MAX_PATH];
  DWORD n=GetTempPathW(MAX_PATH,path);
  if(n && n+18<MAX_PATH) {
   wcscat(path,L"OpenAVRc_BLE.log");
   journal=_wfopen(path,L"ab");
  }
 }
 ~DesktopDownload(){if(journal)fclose(journal);}
 void log(const char* label,long value)
 {
  if(!journal)return;
  SYSTEMTIME t;GetLocalTime(&t);
  // Identify the Bluetooth transport in the log.
  fprintf(journal,"%02u:%02u:%02u.%03u %s C++ SD-PC V2.2 %s %ld\r\n",
   t.wHour,t.wMinute,t.wSecond,t.wMilliseconds,BTComPort->isBle()?"BLE":"SPP",label,value);
  fflush(journal);
 }
 int get(DWORD wait)
 {
  DWORD t=GetTickCount();
  do {
   char b;
   // Check SPP data availability before reading.
   if((BTComPort->isBle() || BTComPort->getNbrOfBytes()>0) && BTComPort->getArray(&b,1)==1)return (unsigned char)b;
   if(GetTickCount()-lastPump>=25){lastPump=GetTickCount();wxYieldIfNeeded();}
   wxMilliSleep(2);
  }while(GetTickCount()-t<wait);
  return -1;
 }
 // Send XMODEM control bytes through either transport.
 bool put(int v){const uint8_t b=(uint8_t)v; return BTComPort->write(&b,1)==1;}
 bool crc(unsigned char* data,unsigned char* wire)
 {
  uint16_t check=CalcCRC((const char*)data,128);
  return !memcmp(&check,wire,2);
 }
 bool save(unsigned char* data,long n){return out.Write(data,n)==(size_t)n;}
 void progress(long n,long expected)
 {
  if(expected>0)gauge->SetValue((int)(100LL*n/expected));
  else gauge->Pulse();
  wxYieldIfNeeded();
 }
 int receive(const wxString& dest,long expected)
 {
  // Exclusive creation protects existing local files even on a name collision.
  if(!out.Create(dest,false,wxS_DEFAULT)){put(24);return -9;}
  gauge->SetRange(100);
  int result=oavrc::download(*this,expected);
  if(result && result!=1)put(24);
  if(!out.Close() && !result)result=-2;
  if(result && !wxRemoveFile(dest))log("partial file not removed",result);
  log("result",result);
  return result;
 }
};
#endif

void BluetoothFrame::SDToHddCpy(wxString dest, wxString file)
{
 if (comIsValid)
  {
   wxBusyCursor wait;
   if IS_SD_DIR(file)
    {
     file.Replace("[","/");
     file.Replace("]","/");
    }
   wxString uCliCommand = "cp SD" + file + " xmdm";
//wxMessageBox(uCliCommand);
   wxString BTanwser = "";
   if(uCliCommand.length() > 99)
    { wxMessageBox(_("Commande cp trop longue")); return; }
   long expected = -1;
   const auto reply = sendCmdAndWaitForResp("size SD" + file, &BTanwser);
   if(!reply.EndsWith("err: unknown cmd"))
    {
     if(!reply.StartsWith("SIZE=") || !reply.EndsWith("!") || reply.length() < 7 ||
        !reply.Mid(5, reply.length()-6).ToLong(&expected) || expected < 0 || expected > 2147483647L)
      { wxMessageBox(_("Taille du fichier SD indisponible")); return; }
    }
   if (wxDirExists(dest)) // this is a dir ?
    {
     dest += slashChar;
    }
   else if (wxFileExists(dest)) // this this a file ?
    {
     wxFileName fileName(dest);
     dest = fileName.GetPath();
     dest += slashChar;
    }
   else // this is a drive
    {
     dest += slashChar;
    }
   dest += file.AfterLast('/');
#if defined(USESERIAL) && defined(__WXMSW__)
   // Do not overwrite an existing local file.
   if(wxFileExists(dest))
    { wxMessageBox(_("Le fichier existe dÃ©jÃ  sur le PC.")); return; }
#endif
   sendCmdAndWaitForResp(uCliCommand, &BTanwser);
   if(!comIsValid) return;
   wxMilliSleep(200);
   Set_BluetoothFrame_Gauge_Pointer(Gauge);
   int ret;
   {
#ifdef USESERIAL
    // Prevent UI actions during the transfer.
    wxWindowDisabler protect;
#endif
#if defined(USESERIAL) && defined(__WXMSW__)
    {
     // Keep the BLE delay and reuse the receiver for SPP.
     if(BTComPort->isBle()) wxMilliSleep(250);
     DesktopDownload transfer(Gauge);
     ret=transfer.receive(dest,expected);
    }
#else
    ret = XReceiveSized(dest.c_str(), expected);
#endif
#ifdef USESERIAL
    if (!BTComPort->isBle()) Tserial::sppLog("XMODEM download result=%d", ret);
#endif
   }
//wxMessageBox(retVal);
   if (ret)
    {
#ifdef USESERIAL
     if(BTComPort->isBle())
      {
       comIsValid = false;
       BTComPort->disconnect();
       BleStatus->SetLabel(_("BLE hors ligne"));
       Gauge->SetRange(100);
       Gauge->SetValue(0);
       wxMessageBox(wxString::Format(_("SD vers PC interrompu (XMODEM %d). Voir OpenAVRc_BLE.log."),ret));
       return;
      }
#endif
     wxMessageBox(wxString::Format(wxT("%i"),ret));
    }
   Gauge->SetValue(0);
   Gauge->SetRange(100);
   DirCtrl->ReCreateTree();
  }
}

bool DnD_TctrlSd_Txt::OnDropText(wxCoord x, wxCoord y, const wxString& text) // SD Drop
{
 wxPoint point(x,y);
 int flag = wxTREE_HITTEST_ABOVE | wxTREE_HITTEST_ONITEMLABEL;
 wxTreeItemId dest = bluetoothFrame->TctrlSd->HitTest(point, flag);
 if (dest.IsOk())
  {
   wxString destName = bluetoothFrame->TctrlSd->GetItemText(dest);
   if (!(IS_SD_DIR(destName) || IS_SD_ROOT(destName)))
    {
     dest = bluetoothFrame->TctrlSd->GetItemParent(dest);
    }
   if (dest.IsOk())
    {
     wxString destName = bluetoothFrame->TctrlSd->GetItemText(dest);
     //if (text.StartsWith(SD_ROOT)) // Sender is SD don't work on Linux !
     if (!(wxFile::Exists(text))) // Sender is SD
      {
       bluetoothFrame->SdToSdCpy(destName, text);
      }
     else
      {
       bluetoothFrame->HddToSdCpy(destName, text);
      }
    }
   //bluetoothFrame->TctrlSd->AppendItem(dest, text);
   return true;
  }
 return false;
}

bool DnD_DirCtrl_Txt::OnDropText(wxCoord x, wxCoord y, const wxString& text) // HDD Drop
{
 wxPoint point(x,y);
 int flag = wxTREE_HITTEST_ABOVE | wxTREE_HITTEST_ONITEMLABEL;
 wxTreeItemId dest = bluetoothFrame->DirCtrl->GetTreeCtrl()->HitTest(point, flag);
 if (dest.IsOk())
  {
   wxString path = bluetoothFrame->DirCtrl->GetPath(dest);
   if (text.StartsWith(SD_ROOT)) // Verify sender is SD
    {
     bluetoothFrame->SDToHddCpy(path, text);
     //bluetoothFrame->DirCtrl->GetTreeCtrl()->AppendItem(dest, text);
    }
   return true;
  }
 return false;
}

void BluetoothFrame::OnTctrlSdItemRightClick(wxTreeEvent& event)
{
 wxTreeItemId item = event.GetItem();
 if (item.IsOk())
  {
   TctrlSd->SelectItem(item);
   wxString destName = TctrlSd->GetItemText(item);
   wxMenu pop;
   pop.Append(POPUP_ID_DELETE, _("Supprimer"));
   if (IS_SD_ROOT(destName))
    {
     pop.Append(POPUP_ID_CREATE_REPERTORY, _("Créer un répertoire")); // We don't support sub dir.
    }
   PopupMenu(&pop);
  }
}

void BluetoothFrame::SdDeleteFile(wxString file)
{
 if ((file != SD_ROOT) && (file != ""))
  {
   wxString BTanwser = "";
   //wxMessageBox(file);
   wxString retVal = sendCmdAndWaitForResp("rm SD" + file, &BTanwser);
   //wxMessageBox(BTanwser);
   //wxMessageBox(retVal);
   wxMilliSleep(200);
   Populate_SD();
  }
}

void BluetoothFrame::OnSdPopupChoice(wxCommandEvent& event)
{
 wxTreeItemId item = TctrlSd->GetSelection();
 if (item.IsOk())
  {
   wxString itemText = GetFullPathTctrlItem(item);
   switch (event.GetId())
    {
    case POPUP_ID_DELETE:
    {
     SdDeleteFile(itemText);
    }
    break;
    case POPUP_ID_CREATE_REPERTORY:
     wxMessageBox("md");
     break;
    }
  }
}

///////// XMODEM FILES OPERATIONS   /////////

ReusableBuffer ReBuff;

int write_file(wxFile* fd, const uint8_t* buffer, int buffer_len)
{
 int ret = 0;

 ret = fd->Write(buffer, buffer_len);
 if (fd->Flush())
  {
   return ret;
  }
 return 0;
}

int seek_file(wxFile* fd, int32_t* offset, uint8_t whence)
{
 int ret = 0;

 if (fd->Seek(*offset,(wxSeekMode)whence) != wxInvalidOffset)
  {
   ret = 1;
  }
 return ret;
}

int read_file(wxFile* fd, uint8_t* buffer, uintptr_t buffer_len)
{
 return (int)fd->Read(buffer,buffer_len);
}

int FileExists(char * FullFileName)
{
 return wxFile::Exists(wxString::FromUTF8(FullFileName));
}

int delete_file(char * FullFileName)
{
 return wxRemoveFile(wxString::FromUTF8(FullFileName));
}

wxFile * FileOpenForWrite(char *FullFileName)
{
 wxFile *fd = NULL;
 fd = new(wxFile);
 if (fd->Create(wxString::FromUTF8(FullFileName), 0, wxS_DEFAULT))
  {
   return fd;
  }
 return NULL;
}

wxFile * FileOpenForRead(char *FullFileName)
{
 wxFile *fd = NULL;
 fd = new(wxFile);
 wxString path = (wxString::FromUTF8(FullFileName));
 if (wxFile::Exists(path))
  {
   (fd->Open(path, wxFile::read_write, wxS_DEFAULT));
   return fd;
  }
 return NULL;
}

#if defined(USE_TCP_LINK)

void BluetoothFrame::TcpLink()
{
 hostName = wxGetHostName();
 TcpServerName = "3211";
 TcpExtServerName = "3122";
 TcpTopicName = "SimuOAVRC";

 dynTcpServer = new TcpServer(this);
 dynTcpServer->Create(TcpServerName);
 TcpConnectTo(TcpExtServerName);
}

bool BluetoothFrame::TcpConnectTo(wxString ExtServerName)
{
 if (dynTcpConnectionOut != NULL) delete dynTcpConnectionOut;
 dynTcpConnectionOut = NULL;
 if (dynTcpClient != NULL) delete dynTcpClient;
 dynTcpClient = NULL;

 wxLogNull nolog;
 dynTcpClient = new TcpClient;
 dynTcpConnectionOut = (TcpConnectionOut *)dynTcpClient->MakeConnection(hostName, ExtServerName, TcpTopicName);
 if (dynTcpConnectionOut)
  {
   //wxMessageBox("trouvé !", "Client serveur");
   dynTcpConnectionOut->Poke(TcpTopicName,"IPC OK");comIsValid = true;
   return true;
  }
 else
  {
   //wxMessageBox("hoin ! !", "Client serveur");
   delete dynTcpConnectionOut;
   dynTcpConnectionOut = NULL;
   delete dynTcpClient;
   dynTcpClient = NULL;
   return false;
  }
}

wxConnectionBase * TcpServer::OnAcceptConnection(const wxString& topic)
{
if (topic == TcpTopicName)
{
wxLogNull nolog;
//wxMessageBox("connection entrante");
dynTcpConnectionIn = new TcpConnectionIn(bluetoothFrame);
return dynTcpConnectionIn;
} else
return NULL;
}

bool TcpConnectionIn::OnPoke(const wxString &topic, const wxString &item, const void *data, size_t size, wxIPCFormat format)
{
wxLogNull nolog;
 //wxMessageBox("poke ok", topic);
 if (dynTcpConnectionOut == NULL)
 {
   bluetoothFrame->TcpConnectTo(TcpExtServerName);
 }
 char* temp = (char*)data;
 tcpResponce = wxString::FromUTF8(temp);
 return true;
}
#endif
