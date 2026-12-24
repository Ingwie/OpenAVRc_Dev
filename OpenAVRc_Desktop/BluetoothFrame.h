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

#ifndef BLUETOOTHFRAME_H
#define BLUETOOTHFRAME_H

#include <wx/dataobj.h>
#include <wx/dnd.h>
#include <wx/file.h>
#if defined(USE_TCP_LINK)
#include "wx/sckipc.h"
#include <wx/utils.h>
#include <wx/msgdlg.h>
#endif

#include "OpenAVRc_DesktopMain.h"

#ifdef USESERIAL
#include "serial/tserial.h"
#endif

//(*Headers(BluetoothFrame)
#include <wx/bmpbuttn.h>
#include <wx/combobox.h>
#include <wx/dirctrl.h>
#include <wx/frame.h>
#include <wx/gauge.h>
#include <wx/panel.h>
#include <wx/statbox.h>
#include <wx/stattext.h>
#include <wx/timer.h>
#include <wx/treectrl.h>
//*)
#ifdef USESERIAL
extern Tserial *BTComPort;
#endif

class BluetoothFrame: public wxFrame
{
public:

 BluetoothFrame(wxWindow* parent,wxWindowID id=wxID_ANY,const wxPoint& pos=wxDefaultPosition,const wxSize& size=wxDefaultSize);
 virtual ~BluetoothFrame();
 wxString GetFullPathTctrlItem(wxTreeItemId item);
 void SdToSdCpy(wxString dest, wxString file);
 void HddToSdCpy(wxString dest, wxString file);
 void SDToHddCpy(wxString dest, wxString file);

#if defined(USE_TCP_LINK)
 void TcpLink();
 bool TcpConnectTo(wxString ExtServerName);
#endif

 //(*Declarations(BluetoothFrame)
 wxBitmapButton* BitmapButtonReboot;
 wxBitmapButton* BitmapButtonRefresh;
 wxComboBox* ComboBoxCom;
 wxGauge* Gauge;
 wxGenericDirCtrl* DirCtrl;
 wxPanel* Panel1;
 wxStaticBox* StaticBoxCom;
 wxStaticBox* StaticBoxLocal1;
 wxStaticBox* StaticBoxSD;
 wxStaticText* BleStatus;
 wxStaticText* StaticText1;
 wxStaticText* StaticText2;
 wxStaticText* StaticTextFreeMem;
 wxStaticText* StaticTextVersion;
 wxTimer TimerRX;
 wxTreeCtrl* TctrlSd;
 //*)

protected:

 //(*Identifiers(BluetoothFrame)
 static const wxWindowID ID_STATICBOX1;
 static const wxWindowID ID_COMBOBOX1;
 static const wxWindowID ID_BLESTATUS;
 static const wxWindowID ID_STATICTEXT1;
 static const wxWindowID ID_STATICTEXT2;
 static const wxWindowID ID_STATICTEXT3;
 static const wxWindowID ID_STATICTEXT4;
 static const wxWindowID ID_REBOOTBUTTON;
 static const wxWindowID ID_STATICBOX2;
 static const wxWindowID ID_STATICBOXSD;
 static const wxWindowID ID_TREECTRLSD;
 static const wxWindowID ID_GENERICDIRCTRL1;
 static const wxWindowID ID_BITMAPBUTTONREFRESH;
 static const wxWindowID ID_GAUGE;
 static const wxWindowID ID_PANEL1;
 static const wxWindowID ID_TIMERRX;
 //*)

 bool comIsValid;
 volatile bool timout;
 void DetectSerial();
 wxString uCLI;
 void ConnectBTCom(wxString name);
 wxString sendCmdAndWaitForResp(wxString BTcommand, wxString* BTanwser);

 // D & D
 wxDragResult dragResult;

 wxString getAndShowRam();
 wxString getAndShowVer();
 void Populate_SD();
 void Populate_Dir(wxTreeItemId * dir);
 void OnSdPopupChoice(wxCommandEvent& event);
 void SdDeleteFile(wxString file);
 void OnDirCtrlBeginDrag(wxTreeEvent& event);


private:

 //(*Handlers(BluetoothFrame)
 void OnClose(wxCloseEvent& event);
 void OnComboBoxComSelected(wxCommandEvent& event);
 void OnComboBoxComDropdown(wxCommandEvent& event);
 void OnTimerRXTrigger(wxTimerEvent& event);
 void OnBitmapButtonRebootClick(wxCommandEvent& event);
 void OnTctrlSdBeginDrag(wxTreeEvent& event);
 void OnBitmapButtonRefreshClick(wxCommandEvent& event);
 void OnTctrlSdItemRightClick(wxTreeEvent& event);
 //*)

 DECLARE_EVENT_TABLE()
};

#if defined(USE_TCP_LINK)
extern wxString tcpResponce;

class TcpConnectionOut: public wxTCPConnection
{
public:
 TcpConnectionOut() {};
 ~TcpConnectionOut() {};
 //virtual bool OnDisconnect();
};

 extern TcpConnectionOut * dynTcpConnectionOut;
 extern wxString TcpTopicName;

class TcpConnectionIn: public wxTCPConnection
{
public:
 TcpConnectionIn(BluetoothFrame * tFrame) {bluetoothFrame = tFrame;};
 ~TcpConnectionIn() {};
 virtual bool OnPoke(const wxString &topic, const wxString &item, const void *data, size_t size, wxIPCFormat format);
private:
 BluetoothFrame * bluetoothFrame;
};

class TcpServer: public wxTCPServer
{
public:
 TcpServer(BluetoothFrame * tFrame):wxTCPServer() {bluetoothFrame = tFrame;};
 virtual wxConnectionBase * OnAcceptConnection(const wxString& topic);
private:
 BluetoothFrame * bluetoothFrame;
};

class TcpClient: public wxTCPClient
{
public:
 virtual wxConnectionBase * OnMakeConnection(void)
 {
  return (wxConnectionBase *)new TcpConnectionOut;
 };
};
#endif

class DnD_TctrlSd_Txt : public wxTextDropTarget
{
public:
 DnD_TctrlSd_Txt(BluetoothFrame * BluetoothFrame_P)
 {
  bluetoothFrame = BluetoothFrame_P;
 }
 virtual bool OnDropText(wxCoord x, wxCoord y, const wxString& text) override;

private:
 BluetoothFrame * bluetoothFrame;
};

class DnD_DirCtrl_Txt : public wxTextDropTarget
{
public:
 DnD_DirCtrl_Txt(BluetoothFrame * BluetoothFrame_P)
 {
  bluetoothFrame = BluetoothFrame_P;
 }
 virtual bool OnDropText(wxCoord x, wxCoord y, const wxString& text) override;

private:
 BluetoothFrame * bluetoothFrame;
};


//////////// XMODEM /////////////
int write_file(wxFile* fd, const uint8_t* buffer, int buffer_len);
int seek_file(wxFile* fd, int32_t* offset, uint8_t whence = 0);
int read_file(wxFile* fd, uint8_t* buffer, uintptr_t buffer_len);
int FileExists(char * FullFileName);
int delete_file(char * FullFileName);
wxFile *FileOpenForWrite(char *FullFileName);
wxFile *FileOpenForRead(char *FullFileName);

#ifndef PACK
 #define PACK( __Declaration__ ) __Declaration__ __attribute__((__packed__))
#endif
#define HTONS(x)  __builtin_bswap16((uint16_t) (x))
// Specific definitions
#define FILE_DESC                          wxFile *
#define FILE_EXISTS(FullFileName)          FileExists((char *)FullFileName)
#define FILE_OPEN_FOR_READ(FullFileName)   FileOpenForRead((char *)FullFileName)
#define FILE_OPEN_FOR_WRITE(FullFileName)  FileOpenForWrite((char *)FullFileName)
#define FILE_SEEK(fd, Pos)                 seek_file(fd, (int32_t *)&Pos)
#define FILE_READ_CHUNK(fd,  Buf, Size)    read_file(fd, (uint8_t *)Buf, Size)
#define FILE_WRITE_CHUNK(fd, Buf, Size)    write_file(fd, (const uint8_t *)Buf, Size)
#define FILE_SIZE(fd)                      fd->Length()
#define FILE_CLOSE(fd)                     fd->Close()
#define FILE_DELETE(FullFileName)          delete_file(( char *)FullFileName)

#ifdef USESERIAL
#define BTRXFIFOAVAILABLE                  (BTComPort->available())
#define BTRXFIFOPOP                        BTComPort->read()
#define BTSERPRINT(x)                      do { if(!BTComPort->write(x) && BTComPort->isBle()) return false; } while(0)
#define BTSERPRINT2(x,y)                   do { if(BTComPort->write(x,y)!=(y) && BTComPort->isBle()) return false; } while(0)
#define BTSERFLUSHRX()                     BTComPort->flush()
#else
#define BTRXFIFOAVAILABLE (tcpResponce.size() > 0)
#define BTRXFIFOPOP       tcpResponce.GetChar(1);tcpResponce.Truncate(1);wxYieldIfNeeded()
#define BTSERPRINT(x)     dynTcpConnectionOut->Poke(TcpTopicName,wxString::FromAscii(x));wxYieldIfNeeded()
#define BTSERPRINT2(x,y)  wxString tmp = ""; for(int i=0; i<y; i++){tmp.Append(x);}dynTcpConnectionOut->Poke(TcpTopicName,tmp);wxYieldIfNeeded()
#define BTSERFLUSHRX()    tcpResponce.clear();
#endif // USESERIAL

#define DELAY_MS(ms)                       wxMilliSleep(ms);wxYieldIfNeeded()
#define GET_TICK()                         (uint16_t)(clock()/10)

#define YIELD_TO_PRIO_TASK()               wxYieldIfNeeded()
#define XMODEM_PACKET_SIZE 128

PACK(typedef struct
{
 char     cSOH;          ///< SOH byte goes here
 uint8_t  aSEQ;          ///< 1st byte = seq#
 uint8_t  aNotSEQ;       ///< 2nd is ~seq#
 char     aDataBuf[XMODEM_PACKET_SIZE]; ///< the actual data itself!
 uint16_t wCRC;          ///< CRC gets 2 bytes, high endian
}) XModemCBufSt_t;

typedef struct
{
 FILE_DESC   fd;      ///< identifies the file handle, data type is OS-dependent
 XModemCBufSt_t buf; ///< XMODEM CRC buffer
} XModemSt_t;

union ReusableBuffer
{
 XModemSt_t xx;
 int toto; // ;-)
};
extern ReusableBuffer ReBuff;
extern int8_t XReceive(const char *szFilename);
extern int8_t XReceiveSized(const char *szFilename, int32_t expected);
extern int8_t XSend(const char *szFilename);
extern void Set_BluetoothFrame_Gauge_Pointer(wxGauge* g);

#endif
