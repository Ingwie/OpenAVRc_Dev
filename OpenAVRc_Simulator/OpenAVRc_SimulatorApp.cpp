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


#include "OpenAVRc_SimulatorApp.h"
#include <wx/splash.h>

//(*AppHeaders
#include "OpenAVRc_SimulatorMain.h"
#include <wx/image.h>
//*)

wxIMPLEMENT_APP(OpenAVRc_SimulatorApp);

bool OpenAVRc_SimulatorApp::OnInit()
{
  // Splash
  #include "splash.xpm" // splash file
  wxBitmap *MySplash = new wxBitmap(Splash);
  wxRegion region(*MySplash, wxColour(0x00, 0x2A, 0x2A, 1));
  wxSplashScreen *splscr = new wxSplashScreen(wxBitmap(MySplash->ConvertToImage()), wxSPLASH_CENTRE_ON_PARENT |wxSPLASH_TIMEOUT, 5000, nullptr, -1, wxDefaultPosition, wxDefaultSize, wxFRAME_NO_TASKBAR|wxSTAY_ON_TOP|wxFRAME_SHAPED);
  splscr->SetShape(region);
  wxSleep(1);

  // Translation
  if (myLocale.Init(wxLocale::GetSystemLanguage(), wxLOCALE_LOAD_DEFAULT))
  {
    wxFileName exe(wxStandardPaths::Get().GetExecutablePath());
    wxFileTranslationsLoader::AddCatalogLookupPathPrefix("locales");
    wxFileTranslationsLoader::AddCatalogLookupPathPrefix(exe.GetPathWithSep() + "locales");
    myLocale.AddCatalog("OpenAVRc_Simulator", wxLANGUAGE_FRENCH);
  }
  else
  {
    wxLogError("The specified locale is not supported");
  }

  //AppInitialize
  bool wxsOK = true;
  wxInitAllImageHandlers();
  if ( wxsOK )
  {
  	SimuFrame = new OpenAVRc_SimulatorFrame(0);
  	SimuFrame->Show();
  	SetTopWindow(SimuFrame);
  }

  return wxsOK;
}

int OpenAVRc_SimulatorApp::FilterEvent(wxEvent& event)
{
  if ((event.GetEventType() == (wxEVT_KEY_DOWN)) || (event.GetEventType() == (wxEVT_KEY_UP)) && SimuFrame ) {
    SimuFrame->OnKey((wxKeyEvent&)event);
    return Event_Skip;
  }
  return Event_Skip;
}
