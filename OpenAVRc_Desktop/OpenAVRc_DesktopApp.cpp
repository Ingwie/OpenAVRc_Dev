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


#include "OpenAVRc_DesktopApp.h"
#include <wx/splash.h>
#include <wx/stdpaths.h>
#include <wx/filename.h>

//(*AppHeaders
#include "OpenAVRc_DesktopMain.h"
#include <wx/image.h>
//*)

IMPLEMENT_APP(OpenAVRc_DesktopApp);

bool OpenAVRc_DesktopApp::OnInit()
{
  // Splash
  #include "splash.xpm" // splash file
  wxBitmap *MySplash = new wxBitmap(Splash);
  wxRegion region(*MySplash, wxColour(0x00, 0x2A, 0x2A, 1));
  wxSplashScreen *splscr = new wxSplashScreen(wxBitmap(MySplash->ConvertToImage()), wxSPLASH_CENTRE_ON_SCREEN|wxSPLASH_TIMEOUT, 5000, nullptr, -1, wxDefaultPosition, wxDefaultSize, wxFRAME_NO_TASKBAR|wxSTAY_ON_TOP|wxFRAME_SHAPED);
  splscr->SetShape(region);
  wxSleep(1);

  // Translations ... the "OpenAVRc_Desktop/locales" folder is searched for the
  // detected system locale. e.g. "OpenAVRc_Desktop/locales/cs_CZ/OpenAVRc_Desktop.mo"

  if (myLocale.Init(wxLocale::GetSystemLanguage(), wxLOCALE_LOAD_DEFAULT))
  {
    wxFileName exe(wxStandardPaths::Get().GetExecutablePath());
    wxFileTranslationsLoader::AddCatalogLookupPathPrefix("OpenAVRc_Desktop/locales");
    wxFileTranslationsLoader::AddCatalogLookupPathPrefix(exe.GetPathWithSep() + "OpenAVRc_Desktop/locales");
    myLocale.AddCatalog("OpenAVRc_Desktop", wxLANGUAGE_FRENCH);
  }
  else
  {
    wxLogError("The specified locale is not supported");
  }

  //(*AppInitialize
  bool wxsOK = true;
  wxInitAllImageHandlers();
  if ( wxsOK )
  {
  	OpenAVRc_DesktopFrame* Frame = new OpenAVRc_DesktopFrame(0);
  	Frame->Show();
  	SetTopWindow(Frame);
  }
  //*)
  return wxsOK;

}
