


/* ------------------------------------------------------------------------ --
--                                                                          --
--                        PC serial port connection object                  --
--                           for non-event-driven programs                  --
--                                                                          --
--                                                                          --
--                                                                          --
--  Copyright @ 2001          Thierry Schneider                             --
--                            thierry@tetraedre.com                         --
--                                                                          --
--                                                                          --
--                                                                          --
-- ------------------------------------------------------------------------ --
--                                                                          --
--  Filename : tserial.cpp                                                  --
--  Author   : Thierry Schneider                                            --
--  Created  : April 4th 2000                                               --
--  Modified : April 8th 2001                                               --
--  Plateform: Windows 95, 98, NT, 2000 (Win32)                             --
-- ------------------------------------------------------------------------ --
--                                                                          --
--  This software is given without any warranty. It can be distributed      --
--  free of charge as long as this header remains, unchanged.               --
--                                                                          --
-- ------------------------------------------------------------------------ */


// Driver modified by Ingwie for OpenAVRc (c) to handle COM ports upper to 9 E.G: COM124, COM10
// use "new" definission "\\\\.\\COMXXX"


/* ---------------------------------------------------------------------- */
#define STRICT
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <process.h>
#include <conio.h>
#include <windows.h>

#include "tserial.h"
#include <stdarg.h>

void Tserial::sppLog(const char* fmt, ...)
{
 wchar_t path[MAX_PATH];
 DWORD n = GetTempPathW(MAX_PATH, path);
 if (!n || n >= MAX_PATH - 24) return;
 wcscat(path, L"OpenAVRc_BLE.log");
 FILE* f = _wfopen(path, L"a");
 if (!f) return;
 fprintf(f, "[SPP %lu] ", (unsigned long)GetTickCount());
 va_list args; va_start(args, fmt); vfprintf(f, fmt, args); va_end(args);
 fputc('\n', f); fclose(f);
}

static void sppBytes(const char* direction, const char* data, unsigned long len)
{
 if (!len) return;
 char hex[49] = {0};
 for (unsigned long i=0; i<len && i<16; ++i) sprintf(hex+3*i, "%02X ", (unsigned char)data[i]);
 Tserial::sppLog("%s %lu bytes: %s%s", direction, len, hex, len>16 ? "..." : "");
}

int Tserial::scanBle(std::vector<std::wstring>& labels, bool (*pulse)(void*), void* user)
{
 disconnect();
 return ble->scan(labels,pulse,user);
}
int Tserial::connectBle(unsigned index, bool (*pulse)(void*), void* user)
{
 return ble->openIndex(index,pulse,user);
}

bool Tserial::isBle() const { return ble->active(); }
int Tserial::bleCommand(const char *cmd, int len)
{
 if(!cmd || len<=0 || len>=100 || strlen(cmd)!=(size_t)len) return 0;
 return ble->sendBytes(cmd,len,true);
}

/* -------------------------------------------------------------------- */
/* -------------------------    Tserial   ----------------------------- */
/* -------------------------------------------------------------------- */
Tserial::Tserial()
{
 ble = new BleNative;
 slaveReserved = false;
 parityMode       = spNONE;
 port[0]          = 0;
 rate             = 0;
 serial_handle    = INVALID_HANDLE_VALUE;
}

/* -------------------------------------------------------------------- */
/* --------------------------    ~Tserial     ------------------------- */
/* -------------------------------------------------------------------- */
Tserial::~Tserial()
{
 disconnect();
 delete ble;
}
/* -------------------------------------------------------------------- */
/* --------------------------    disconnect   ------------------------- */
/* -------------------------------------------------------------------- */
void Tserial::disconnect(void)
{
 releaseSlave();
 ble->stop();
 if (serial_handle!=INVALID_HANDLE_VALUE)
  CloseHandle(serial_handle);
 serial_handle = INVALID_HANDLE_VALUE;
}
/* -------------------------------------------------------------------- */
/* --------------------------    connect      ------------------------- */
/* -------------------------------------------------------------------- */
int  Tserial::connect          (char *port_arg, int rate_arg, serial_parity parity_arg)
{
 if(port_arg && !strcmp(port_arg,"BLE"))
  {
   disconnect();
   return ble->start();
  }
 disconnect();
 int erreur;
 DCB  dcb;
 COMMTIMEOUTS cto = { 0, 0, 0, 0, 0 }; /* always block */
 //cto.ReadIntervalTimeout = MAXDWORD; /*  immediate timeout */


 /* --------------------------------------------- */
 if (serial_handle!=INVALID_HANDLE_VALUE)
  CloseHandle(serial_handle);
  //serial_handle = INVALID_HANDLE_VALUE;

 erreur = 0;

 if (port_arg!=0)
  {
   strncpy(port, (char*)"\\\\.\\", 4);
   strncpy(&port[4], port_arg, 8);
   rate      = rate_arg;
   parityMode= parity_arg;
   memset(&dcb,0,sizeof(dcb));

   /* -------------------------------------------------------------------- */
   // set DCB to configure the serial port
   dcb.DCBlength       = sizeof(dcb);

   /* ---------- Serial Port Config ------- */
   dcb.BaudRate        = rate;

   switch(parityMode)
    {
    case spNONE:
     dcb.Parity      = NOPARITY;
     dcb.fParity     = 0;
     break;
    case spEVEN:
     dcb.Parity      = EVENPARITY;
     dcb.fParity     = 1;
     break;
    case spODD:
     dcb.Parity      = ODDPARITY;
     dcb.fParity     = 1;
     break;
    }


   dcb.StopBits        = ONESTOPBIT;
   dcb.ByteSize        = 8;

   dcb.fOutxCtsFlow    = 0;
   dcb.fOutxDsrFlow    = 0;
   dcb.fDtrControl     = DTR_CONTROL_HANDSHAKE;
   dcb.fDsrSensitivity = 0;
   dcb.fRtsControl     = RTS_CONTROL_DISABLE;
   dcb.fOutX           = 0;
   dcb.fInX            = 0;

   /* ----------------- misc parameters ----- */
   dcb.fErrorChar      = 0;
   dcb.fBinary         = 1;
   dcb.fNull           = 0;
   dcb.fAbortOnError   = 0;
   dcb.wReserved       = 0;
   dcb.XonLim          = 2;
   dcb.XoffLim         = 4;
   dcb.XonChar         = 0x13;
   dcb.XoffChar        = 0x19;
   dcb.EvtChar         = 0;

   /* -------------------------------------------------------------------- */
   sppLog("Opening %s baud=%d", port, rate);
   serial_handle    = CreateFileA(port, GENERIC_READ | GENERIC_WRITE,
                                  0,             // No Sharing
                                  NULL,          // No Security
                                  OPEN_EXISTING, // Open existing port only
                                  0,             // Non Overlapped I/O
                                  NULL           // Null for Comm Devices
                                  );
   // opening serial port


   if (serial_handle != INVALID_HANDLE_VALUE)
    {
     if(!SetCommMask(serial_handle, 0))
      { sppLog("SetCommMask failed: Win32=%lu", GetLastError()); erreur = 1; }

     // set timeouts
     if(!SetCommTimeouts(serial_handle,&cto))
      { sppLog("SetCommTimeouts failed: Win32=%lu", GetLastError()); erreur = 2; }

     // set DCB
     if(!SetCommState(serial_handle,&dcb))
      { sppLog("SetCommState failed: Win32=%lu", GetLastError()); erreur = 4; }
    }
   else
    { sppLog("CreateFile failed: Win32=%lu", GetLastError()); erreur = 8; }
  }
 else
  erreur = 16;


 /* --------------------------------------------- */
 if (erreur!=0)
  {
   CloseHandle(serial_handle);
   serial_handle = INVALID_HANDLE_VALUE;
  }
 if (!erreur)
  {
   sppLog("Port configured");
   slaveReserved = reserveSlave();
   if (!slaveReserved)
    {
     // Master/legacy uCLI may have buffered the two RS bytes.
     const uint8_t undo[] = {0x08, 0x08};
     write(undo, sizeof(undo));
    }
  }
 return(erreur);
}


// Classic SPP: same RS/ACK handshake as the ESP32 Desktop BLE bridge.
bool Tserial::reserveSlave()
{
 if (serial_handle == INVALID_HANDLE_VALUE || isBle()) return false;
 sppLog("Reservation request");
 const uint8_t request[] = {0x1e, 0x1e};
 if (!PurgeComm(serial_handle, PURGE_RXCLEAR)) return false;
 if (write(request, sizeof(request)) != sizeof(request)) return false;
 const DWORD start = GetTickCount();
 while (GetTickCount() - start < 600U)
  {
   int n = getNbrOfBytes();
   if (n > 128) n = 128;
   if (n > 0)
    {
     char buf[128];
     int got = getArray(buf, n);
     for (int i = 0; i < got; ++i)
      if ((uint8_t)buf[i] == 0x1e) { sppLog("Reservation ACK"); return true; }
    }
   Sleep(1);
  }
 sppLog("Reservation timeout");
 return false;
}

bool Tserial::refreshSlaveReservation()
{
 return !slaveReserved || reserveSlave();
}

void Tserial::releaseSlave()
{
 if (slaveReserved && serial_handle != INVALID_HANDLE_VALUE)
  {
   sppLog("Release reservation");
   const uint8_t release = 0x1d;
   write(&release, 1);
  }
 slaveReserved = false;
}

/* -------------------------------------------------------------------- */
/* --------------------------    sendChar     ------------------------- */
/* -------------------------------------------------------------------- */
void Tserial::sendChar(char data)
{
 sendArray(&data, 1);
}

/* -------------------------------------------------------------------- */
/* --------------------------    sendArray    ------------------------- */
/* -------------------------------------------------------------------- */
void Tserial::sendArray(char *buffer, int len)
{
 if(isBle()) { ble->sendBytes(buffer,len); return; }
 unsigned long result;

 if (serial_handle!=INVALID_HANDLE_VALUE)
  { if (!WriteFile(serial_handle, buffer, len, &result, NULL)) sppLog("WriteFile failed: %lu", GetLastError()); else sppBytes("TX", buffer, result); }
}

/* -------------------------------------------------------------------- */
/* --------------------------    getChar      ------------------------- */
/* -------------------------------------------------------------------- */
char Tserial::getChar(void)
{
 char c = 0;
 getArray(&c, 1);
 return(c);
}

/* -------------------------------------------------------------------- */
/* --------------------------    getArray     ------------------------- */
/* -------------------------------------------------------------------- */
int  Tserial::getArray         (char *buffer, int len)
{
 if(isBle()) return ble->receive(buffer,len);
 unsigned long read_nbr;

 read_nbr = 0;
 if (serial_handle!=INVALID_HANDLE_VALUE)
  {
   if (!ReadFile(serial_handle, buffer, len, &read_nbr, NULL)) sppLog("ReadFile failed: %lu", GetLastError());
   else if (len > 1) sppBytes("RX", buffer, read_nbr);
  }
 return((int) read_nbr);
}
/* -------------------------------------------------------------------- */
/* --------------------------    getNbrOfBytes ------------------------ */
/* -------------------------------------------------------------------- */
int Tserial::getNbrOfBytes    (void)
{
 if(isBle()) return ble->count();
 struct _COMSTAT status;
 int             n;
 unsigned long   etat;

 n = 0;

 if (serial_handle!=INVALID_HANDLE_VALUE)
  {
   ClearCommError(serial_handle, &etat, &status);
   n = status.cbInQue;
  }


 return(n);
}

//////////// ADDS FOR XMODEM SUPPORT //////////////// Ingwie
uint8_t Tserial::available()
{
 if(isBle()) return ble->count()!=0;
 return (uint8_t)getNbrOfBytes();
}

char Tserial::read()
{
 return getChar();
}

uint16_t Tserial::write(char c)
{
 if(isBle()) return ble->sendBytes(&c,1);
 sendChar(c);
 return 1;
}

uint16_t Tserial::write(const uint8_t * buffer, uint16_t len)
{
 if(isBle()) return ble->sendBytes(buffer,len);
 unsigned long result = 0;

 if (serial_handle!=INVALID_HANDLE_VALUE)
  { if (!WriteFile(serial_handle, (const char *)buffer, (int)len, &result, NULL)) sppLog("WriteFile failed: %lu", GetLastError()); else sppBytes("TX", (const char*)buffer, result); }
 return (uint16_t)result;
}

void Tserial::flush()
{
 char trash[128];
 if(isBle())
  {
   while(ble->receive(trash,sizeof(trash))) {}
   return;
  }
 getArray(trash,(getNbrOfBytes() > 128 ? 128 : getNbrOfBytes()));  // flush buffer
}
