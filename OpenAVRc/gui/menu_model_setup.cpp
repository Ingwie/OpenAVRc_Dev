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


#include "../OpenAVRc.h"
#include "menu_model.h"

#ifdef PROTO_HAS_CC2500
void menuHottTextMode(uint8_t event);
#endif

#if defined(SIMU) && (SERIAL_PROTOCOL==CRSF)
void CRSF_ManagePower(void);
#endif

#define MEMPROTO      shared_u8
#define PROTO_IS_SYNC (MEMPROTO == protocol)

enum menuModelSetupItems
{
 ITEM_MODEL_NAME,
 ITEM_MODEL_TIMER1,
 CASE_PERSISTENT_TIMERS(ITEM_MODEL_TIMER1_PERSISTENT)
 ITEM_MODEL_TIMER1_MINUTE_BEEP,
 ITEM_MODEL_TIMER1_COUNTDOWN_BEEP,
 ITEM_MODEL_TIMER2,
 CASE_PERSISTENT_TIMERS(ITEM_MODEL_TIMER2_PERSISTENT)
 ITEM_MODEL_TIMER2_MINUTE_BEEP,
 ITEM_MODEL_TIMER2_COUNTDOWN_BEEP,
 ITEM_MODEL_EXTENDED_LIMITS,
 ITEM_MODEL_EXTENDED_TRIMS,
 ITEM_MODEL_TRIM_INC,
 ITEM_MODEL_THROTTLE_TRACE,
 ITEM_MODEL_THROTTLE_SWITCH,
 ITEM_MODEL_THROTTLE_TRIM,
 ITEM_MODEL_THROTTLE_WARNING,
 ITEM_MODEL_SWITCHES_WARNING,
 ITEM_MODEL_BEEP_CENTER,
 ITEM_MODEL_PROTOCOL_METHOD,
 ITEM_MODEL_PROTOCOL,
 ITEM_MODEL_PROTOCOL_PARAMS_LINE_1,
//Used with(MULTIMODULE) || (SPIMODULES)
 ITEM_MODEL_PROTOCOL_PARAMS_LINE_2,
 ITEM_MODEL_PROTOCOL_PARAMS_LINE_3,
 ITEM_MODEL_PROTOCOL_PARAMS_LINE_4,
 ITEM_MODEL_PROTOCOL_PARAMS_LINE_5,
//#endif
//Used with(SPIMODULES)
 ITEM_MODEL_PROTOCOL_PARAMS_LINE_6,
 ITEM_MODEL_PROTOCOL_PARAMS_LINE_7,
 ITEM_MODEL_PROTOCOL_PARAMS_LINE_8,
 ITEM_MODEL_SETUP_MAX

};



/*
 * ============================================================================
 * ELRS/CRSF MODEL MENU (ATmega2560)
 * ============================================================================
 * The displayed RF band and rate options come from CRSF_SERIAL.c; they are
 * cached, not hard-coded as 868/2.4 frequency-dependent lists.
 *
 * Important concurrency rule:
 *   CRSF_MenuTick() runs in THIS UI function, never in the RF callback.
 *   Calling it once per whole screen refresh gives CRSF_SERIAL.c a tiny
 *   8-bit heartbeat, so it does not inspect 16-bit menuHandlers[] pointers
 *   during timer ISR while the keys move between menus.
 *
 * CRSF diagnosis: one local DISPLAY/EEPROM-only RF Power selector is shown.
 * No ELRS parameter scan, RAM buffers, or RF-power commands are added.
 * On the target transmitter, the CRSF scroll limit must stay two rows
 * beyond the last visible CRSF item. LINE_5 is Switch Mode, so use LINE_7.
 * ============================================================================
 */
#define MODEL_SETUP_2ND_COLUMN        (LCD_W-11*FW-MENUS_SCROLLBAR_WIDTH)
#define MODEL_SETUP_BIND_OFS          2*FW+1
#define MODEL_SETUP_RANGE_OFS         4*FW+3
#define MODEL_SETUP_SET_FAILSAFE_OFS  7*FW-2

// Centralised SIMU power dispatcher for all RF protocols.
// CRSF uses its own menu row, but shares the same protocol switch as SPI.
#if defined(SIMU)
static void menuSimuManagePower(uint8_t protocol)
{
  switch (protocol)
  {
#if defined(SPIMODULES)
    case PROTOCOL_FRSKYD:
    case PROTOCOL_FRSKYV:
    case PROTOCOL_FRSKYX:
    case PROTOCOL_SKYARTEC:
    case PROTOCOL_CORONA:
    case PROTOCOL_HITEC:
      CC2500_ManagePower();
      break;

    case PROTOCOL_DEVO:
    case PROTOCOL_DSM:
    case PROTOCOL_J6PRO:
      CYRF_ManagePower();
      break;

    case PROTOCOL_FLYSKY:
    case PROTOCOL_AFHDS2A:
      A7105_ManagePower();
      break;

    case PROTOCOL_BAYANG:
    case PROTOCOL_CABELL:
    case PROTOCOL_STANEK:
      NRF24L01_ManagePower();
      break;
#endif

#if (SERIAL_PROTOCOL == CRSF)
    case PROTOCOL_CRSF:
      CRSF_ManagePower();
      break;
#endif
    default:
      break;
  }
}
#endif

void menuModelSetup(uint8_t event)
{
#define CURSOR_ON_CELL         (true)
#define MODEL_SETUP_MAX_LINES  (IS_PPM_PROTOCOL(protocol)) ? ITEM_MODEL_PROTOCOL_PARAMS_LINE_2 : \
 (IS_PCM_PROTOCOL(protocol)) ? ITEM_MODEL_PROTOCOL_PARAMS_LINE_3 : \
 (IS_DSM2_SERIAL_PROTOCOL(protocol)) ? ITEM_MODEL_PROTOCOL_PARAMS_LINE_3 : \
 (IS_MULTIMODULE_PROTOCOL(protocol)) ? ITEM_MODEL_PROTOCOL_PARAMS_LINE_7 :  \
 /* One extra CRSF row for Link Mode, before RF Power. */  (IS_CRSF_PROTOCOL(protocol)) ? ITEM_MODEL_PROTOCOL_PARAMS_LINE_8+1 :  \
 (IS_SBUS_PROTOCOL(protocol)) ? ITEM_MODEL_PROTOCOL_PARAMS_LINE_3 :  \
 (IS_SUMD_PROTOCOL(protocol)) ? ITEM_MODEL_PROTOCOL_PARAMS_LINE_2 :  \
 (IS_SPIMODULES_PROTOCOL(protocol)) ? ITEM_MODEL_PROTOCOL_PARAMS_LINE_8+2 :   \
 1

 uint8_t protocol = g_model.rfProtocol;
 MEMPROTO = protocol;

#define FIELD_PROTOCOL_METHOD_MAX 1
#define FIELD_PROTOCOL_MAX 2
// menuHorizontalPosition fields
MENU_TAB({ 0, 0, 2, CASE_PERSISTENT_TIMERS(0) 0, 0, 2, CASE_PERSISTENT_TIMERS(0) 0, 0, 0, 1, 0, 0, 0, 0, 0, NUM_SWITCHES-1, NUM_STICKS+NUM_POTS+NUM_ROTARY_ENCODERS-1,
  FIELD_PROTOCOL_METHOD_MAX,
  FIELD_PROTOCOL_MAX,
  // Horizontal navigation: LINE_1 is NumRx / Bind / Range for CRSF and SPI.
  // LINE_2 keeps its historical width for Multi/SPI; CRSF forces Hpos to zero there.
  2, 2, 0, 0, 0, 0, 0, 0, 0,
});

 MENU_CHECK(menuTabModel, e_ModelSetup, MODEL_SETUP_MAX_LINES+2);


 TITLE(STR_MENUSETUP);

// ELRS settings are synchronized once after CRSF initialization.
// Entering this menu only displays the values obtained from the module.

 uint8_t sub = menuVerticalPosition - 1;
 int8_t editMode = s_editMode;

 for (uint8_t i=0; i<NUM_BODY_LINES; ++i)
  {
   coord_t y = MENU_HEADER_HEIGHT + 1 + i*FH;
   uint8_t k = i+menuVerticalOffset;

   LcdFlags blink = ((editMode>0) ? BLINK|INVERS : INVERS);
   LcdFlags attr = (sub == k ? blink : 0);

#if (SERIAL_PROTOCOL==CRSF)
   // Insert Link Mode just after Switch Mode, without changing any existing
   // case block or the row numbering of other protocols.
   if (PROTO_IS_SYNC && IS_CRSF_PROTOCOL(protocol))
   {
     if (k==ITEM_MODEL_PROTOCOL_PARAMS_LINE_5)
     {
       menuHorizontalPosition = 0;
       lcdDrawTextAtt(INDENT_WIDTH, y, PSTR("Link Mode"), 0);
#if !defined(SIMU)
       if (CRSF_LinkModeField())
       {
         const uint8_t old=CRSF_LinkModeSelected();
         lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN, y, CRSF_LinkModeLabel(old), attr);
         if (crsf_pwr_state==CRSF_PWR_READY && !crsf_menu_link_pending &&
             attr && (editMode>0 || p1valdiff))
         {
           uint8_t mode=old;
           CHECK_INCDEC_MODELVAR_ZERO(event, mode, 1);
           if (mode!=old) CRSF_LinkModeEdited(mode);
         }
       }
       else lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN, y, STR_CRSF_WAIT_RATE, attr);
#else
       static uint8_t mode = 0;
       lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN, y,
                      mode ? PSTR("MAVLink") : PSTR("Normal"), attr);
       if (attr && (editMode>0 || p1valdiff))
       {
         CHECK_INCDEC_MODELVAR_ZERO(event, mode, 1);
       }
#endif
       continue;
     }
     // RF Power and Telemetry are displayed one row lower, using their
     // original code unchanged. Keep all other protocol rows untouched.
     if (k>ITEM_MODEL_PROTOCOL_PARAMS_LINE_5 && k<=ITEM_MODEL_PROTOCOL_PARAMS_LINE_7)
       --k;
   }
#endif

   switch(k)
    {
    case ITEM_MODEL_NAME:
     editSingleName(MODEL_SETUP_2ND_COLUMN, y, STR_NAME, g_model.name, sizeof(g_model.name), event, attr, EE_MODEL, RANGE_NONE);
#if defined(SIMU)
     if ((attr) && (editMode>0))
      {
       s_editMode = 0;
       simu_pinl |= 0x10; // Reset Menu key pin
       simu_EditModelName(); //lcd_simu_driver.cpp
      }
#endif
     break;

    case ITEM_MODEL_TIMER1:
    case ITEM_MODEL_TIMER2:
    case ITEM_MODEL_TIMER1_MINUTE_BEEP:
    case ITEM_MODEL_TIMER2_MINUTE_BEEP:
    case ITEM_MODEL_TIMER1_COUNTDOWN_BEEP:
    case ITEM_MODEL_TIMER2_COUNTDOWN_BEEP:
    {
     TimerData *timer = &g_model.timers[k>=ITEM_MODEL_TIMER2 ? 1 : 0];
     if (k==ITEM_MODEL_TIMER1_MINUTE_BEEP || k==ITEM_MODEL_TIMER2_MINUTE_BEEP)
      {
       timer->minuteBeep = onoffMenuItem(timer->minuteBeep, MODEL_SETUP_2ND_COLUMN, y, STR_MINUTEBEEP, attr, event);
      }
     else if (k==ITEM_MODEL_TIMER1_COUNTDOWN_BEEP || k==ITEM_MODEL_TIMER2_COUNTDOWN_BEEP)
      {
       timer->countdownBeep = onoffMenuItem(timer->countdownBeep, MODEL_SETUP_2ND_COLUMN, y, STR_BEEPCOUNTDOWN, attr, event);
      }
     else
      {
       lcdDrawStringWithIndex(0*FW, y, STR_TIMER, k>=ITEM_MODEL_TIMER2 ? 2 : 1);
       lcdPutsTimerMode(MODEL_SETUP_2ND_COLUMN, y, timer->mode, menuHorizontalPosition==0 ? attr : 0);
       putsTimer(MODEL_SETUP_2ND_COLUMN+5*FW-2+5*FWNUM+1, y, timer->start, menuHorizontalPosition==1 ? attr : 0, menuHorizontalPosition==2 ? attr : 0);
       if (attr && (editMode>0 || p1valdiff))
        {
         div_t qr = div(timer->start, 60);
         switch (menuHorizontalPosition)
          {
          case 0:
           CHECK_INCDEC_MODELVAR_CHECK(event, timer->mode, SWSRC_FIRST, TMRMODE_COUNT+SWSRC_LAST-1/*SWSRC_None removed*/, isSwitchAvailableInTimers);
           break;
          case 1:
           CHECK_INCDEC_MODELVAR_ZERO(event, qr.quot, 59);
           timer->start = qr.rem + qr.quot*60;
           break;
          case 2:
           qr.rem -= checkIncDecModel(event, qr.rem+2, 1, 62)-2;
           timer->start -= qr.rem ;
           if ((int16_t)timer->start < 0)
            timer->start=0;
           if ((int16_t)timer->start > 5999)
            timer->start=32399; // 8:59:59
           break;
          }
        }
      }
     break;
    }

    case ITEM_MODEL_TIMER1_PERSISTENT:
    case ITEM_MODEL_TIMER2_PERSISTENT:
    {
     TimerData &timer = g_model.timers[k==ITEM_MODEL_TIMER2_PERSISTENT];
     timer.persistent = selectMenuItem(MODEL_SETUP_2ND_COLUMN, y, STR_PERSISTENT, STR_VPERSISTENT, timer.persistent, 0, 2, attr, event);
     break;
    }

    case ITEM_MODEL_EXTENDED_LIMITS:
     ON_OFF_MENU_ITEM(g_model.extendedLimits, MODEL_SETUP_2ND_COLUMN, y, STR_ELIMITS, attr, event);
     break;

    case ITEM_MODEL_EXTENDED_TRIMS:
     ON_OFF_MENU_ITEM(g_model.extendedTrims, MODEL_SETUP_2ND_COLUMN, y, STR_ETRIMS, menuHorizontalPosition<=0 ? attr : 0, event==EVT_KEY_BREAK(KEY_ENTER) ? event : 0);
     lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN+3*FW, y, STR_RESET_BTN, (menuHorizontalPosition>0  && !NO_HIGHLIGHT()) ? attr : 0);
     if (attr && menuHorizontalPosition>0)
      {
       s_editMode = 0;
       if (event==EVT_KEY_LONG(KEY_ENTER))
        {
         START_NO_HIGHLIGHT();
         for (uint8_t i=0; i<MAX_FLIGHT_MODES; i++)
          {
           memclear(&g_model.flightModeData[i], TRIMS_ARRAY_SIZE);
          }
         eeDirty(EE_MODEL);
         AUDIO_WARNING1();
        }
      }
     break;

    case ITEM_MODEL_TRIM_INC:
     g_model.trimInc = selectMenuItem(MODEL_SETUP_2ND_COLUMN, y, STR_TRIMINC, STR_VTRIMINC, g_model.trimInc, -2, 2, attr, event);
     break;

    case ITEM_MODEL_THROTTLE_TRACE:
    {
     lcdDrawTextLeft(y, STR_TTRACE);
     if (attr)
      CHECK_INCDEC_MODELVAR_ZERO(event, g_model.thrTraceSrc, NUM_POTS+NUM_CHNOUT);
     setGazSource();
     putsMixerSource(MODEL_SETUP_2ND_COLUMN, y, gazSecurity.gazSource, attr);
     break;
    }

    case ITEM_MODEL_THROTTLE_SWITCH:
    {
     lcdDrawTextLeft(y, STR_TSWITCH);
     if (attr)
      CHECK_INCDEC_MODELVAR_ZERO(event, g_model.thrSwitch, NUM_SWITCHES-2);
     uint8_t idx = g_model.thrSwitch;
     if (idx)
      idx +=3;
     lcdPutsSwitches(MODEL_SETUP_2ND_COLUMN, y, idx, attr);
     break;
    }

    case ITEM_MODEL_THROTTLE_TRIM:
     ON_OFF_MENU_ITEM(g_model.thrTrim, MODEL_SETUP_2ND_COLUMN, y, STR_TTRIM, attr, event);
     break;

    case ITEM_MODEL_THROTTLE_WARNING:
     g_model.disableThrottleWarning = !onoffMenuItem(!g_model.disableThrottleWarning, MODEL_SETUP_2ND_COLUMN, y, STR_THROTTLEWARNING, attr, event);
     break;

    case ITEM_MODEL_SWITCHES_WARNING:
    {
     lcdDrawTextLeft(y, STR_SWITCHWARNING);
     swarnstate_t states = g_model.switchWarningState;
     char c;
     if (attr)
      {
       s_editMode = 0;
       if (!READ_ONLY())
        {
         switch (event)
          {
          case EVT_ROTARY_BREAK:
          case EVT_KEY_BREAK(KEY_ENTER):
           if (menuHorizontalPosition < NUM_SWITCHES-1)
            {
             g_model.switchWarningEnable ^= (1 << menuHorizontalPosition);
             eeDirty(EE_MODEL);
            }
           break;

          case EVT_KEY_LONG(KEY_ENTER):
           if (menuHorizontalPosition == NUM_SWITCHES-1)
            {
             START_NO_HIGHLIGHT();
             getMovedSwitch();
             g_model.switchWarningState = switches_states;
             AUDIO_WARNING1();
             eeDirty(EE_MODEL);
            }
           killEvents(event);
           break;
          }
        }
      }

     LcdFlags line = attr;

     for (uint8_t i=0; i<NUM_SWITCHES-1/*not on TRN switch*/; i++)
      {
       uint8_t swactive = !(g_model.switchWarningEnable & 1 << i);
       attr = 0;

       if (IS_3POS(i))
        {
         c = '0'+(states & 0x03);
         states >>= 2;
        }
       else
        {
         if ((states & 0x01) && swactive)
          attr = INVERS;
         c = pgm_read_byte_near(STR_VSWITCHES - 2 + 9 + (3*(i+1)));
         states >>= 1;
        }
       if (line && (menuHorizontalPosition == i))
        {
         attr = BLINK;
         if (swactive)
          attr |= INVERS;
        }
       lcdDrawCharAtt(MODEL_SETUP_2ND_COLUMN+i*FW, y, (swactive || (attr & BLINK)) ? c : '-', attr);
       lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN+(NUM_SWITCHES*FW), y, PSTR("<]"), (menuHorizontalPosition == NUM_SWITCHES-1 && !NO_HIGHLIGHT()) ? line : 0);
      }
     break;
    }

    case ITEM_MODEL_BEEP_CENTER:
     lcdDrawTextLeft(y, STR_BEEPCTR);
     for (uint8_t i=0; i<NUM_STICKS+NUM_POTS+NUM_ROTARY_ENCODERS; i++)
      {
       // TODO flash saving, \001 not needed in STR_RETA123
       coord_t x = MODEL_SETUP_2ND_COLUMN+i*FW;
       lcdDrawTextAtIndex(x, y, STR_RETA123, i, ((menuHorizontalPosition==i) && attr) ? BLINK|INVERS : (((g_model.beepANACenter & ((BeepANACenter)1<<i)) || (attr && CURSOR_ON_LINE())) ? INVERS : 0 ) );
      }
     if (attr && CURSOR_ON_CELL)
      {
       if (event==EVT_KEY_BREAK(KEY_ENTER) || p1valdiff)
        {
         if (READ_ONLY_UNLOCKED())
          {
           s_editMode = 0;
           g_model.beepANACenter ^= ((BeepANACenter)1<<menuHorizontalPosition);
           eeDirty(EE_MODEL);
          }
        }
      }
     break;

     int16_t tmp; // used for CHECK_INCDEC_MODELVAR_STARTPULSES_IF_CHANGE
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------

    case ITEM_MODEL_PROTOCOL_METHOD:

     lcdDrawTextLeft(y, STR_MODULE);

#if defined(SPIMODULES)
      if IS_SPIMODULES_PROTOCOL(protocol)
      {
        lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN, y, STR_SPIM, menuHorizontalPosition == 0 ? attr : 0);
      }
      else
#endif
      {
        #if (SERIAL_PROTOCOL==MULTIMODULE)
        if ((IS_MULTIMODULE_PROTOCOL(protocol)) && (DOUBLE_BLINK_ON_PHASE)) // toggle xmitter-version if multimodule link is ok
          {
            if (pulses2MHz.mm_st.heartbeat)
              {
                //v1.3.4.31
                char mpmVersion[10]; //v','0','.','0','.','0','.','0','0','\0'};
                mpmVersion[0] = 'v';
                mpmVersion[1] = mpmVersion[3] = mpmVersion[5] = mpmVersion[7] = mpmVersion[8] = '0';
                mpmVersion[2] = mpmVersion[4] = mpmVersion[6] = '.';
                mpmVersion[9] = '\0';
                mpmVersion[1] += mm_type1_packet_ptr->ver_major;
                mpmVersion[3] += mm_type1_packet_ptr->ver_minor;
                mpmVersion[5] += mm_type1_packet_ptr->ver_revision;
                uint8_t ver_patchlevel = mm_type1_packet_ptr->ver_patchlevel;
                mpmVersion[7] += ((ver_patchlevel/10));
                mpmVersion[8] += ((ver_patchlevel%10));

                lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN, y, mpmVersion, menuHorizontalPosition == 0 ? (attr|BSS) : (0|BSS));
              }
            else
              {
                lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN, y, STR_NODATA, menuHorizontalPosition == 0 ? attr : 0);
              }
          }
        else
        #endif
          lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN, y, Protos[g_model.rfProtocol].ProtoName, menuHorizontalPosition == 0 ? attr : 0);
      }
       if (IS_PPM_PROTOCOL(protocol))
       {
         lcdDrawTextAtIndex(MODEL_SETUP_2ND_COLUMN+7*FW, y, STR_NCHANNELS, g_model.PPMNCH, menuHorizontalPosition == 1 ? attr : 0);

         if (attr  && (editMode>0) && (menuHorizontalPosition == 1))
         {
           CHECK_INCDEC_MODELVAR_ZERO_STARTPULSES_IF_CHANGE(event, g_model.PPMNCH, protocol==PROTOCOL_PPM ? 6 : 2); //limit 8 channels for PPMSim and PPM16
           g_model.PPMFRAMELENGTH = (g_model.PPMNCH-2) * 8;
         }
       }
       else if (menuHorizontalPosition>0 && attr) {MOVE_CURSOR_FROM_HERE();}
#if (SERIAL_PROTOCOL==CRSF)
       if (IS_CRSF_PROTOCOL(protocol))
       {
         // The band label is read-only (868/915/2.4GHz or diagnostic text).
         // Its discovery/refresh is handled by CRSF_PowerMain().
#if !defined(SIMU)
         // Show the RF band only when decoded from the TX itself.
         // Until then preserve V1's useful transport status, including OK.
         if (crsf_pwr_band >= 1 && crsf_pwr_band <= 9)
           lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN+5*FW, y,
             STR_CRSF_TX_BAND_READ + 6*crsf_pwr_band,6,0);
         else
           lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN+5*FW, y,
             STR_CRSF_TX_SCAN_STATUS + 6*(crsf_pwr_diag<=9 ? crsf_pwr_diag : 9),6,0);
#else
         lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN+5*FW, y,
           STR_CRSF_BAND_VALUES + 6*crsf_menu_band, 6, 0);
#endif
       }
#endif

      if (attr && (editMode>0) && (menuHorizontalPosition == 0))
      {
#if defined(SPIMODULES)
         if IS_SPIMODULES_PROTOCOL(protocol)
         {
           uint8_t prototemp = LASTPROTOMENU1;
           CHECK_INCDEC_MODELVAR_ZERO(event, prototemp, LASTPROTOMENU1);
           if (prototemp < LASTPROTOMENU1)
           {
             protocol = prototemp;
           }

         }
         else
#endif
         {
           CHECK_INCDEC_MODELVAR_ZERO(event, protocol, LASTPROTOMENU1);
         }
      }
     break;
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------

    case ITEM_MODEL_PROTOCOL:

     if PROTO_IS_SYNC
     {
      if (IS_PPM_PROTOCOL(protocol))
        {
         lcdDrawTextLeft(y, STR_PPMFRAME);
         lcdDrawText(MODEL_SETUP_2ND_COLUMN+3*FW, y, STR_MS);
         lcdDrawNumberNAtt(MODEL_SETUP_2ND_COLUMN, y, (int16_t)g_model.PPMFRAMELENGTH*5 + 225, (menuHorizontalPosition<=0 ? attr : 0) | PREC1|LEFT);
         lcdDrawChar(MODEL_SETUP_2ND_COLUMN+8*FW+2, y, 'u');
         lcdDrawNumberNAtt(MODEL_SETUP_2ND_COLUMN+8*FW+2, y, (g_model.PPMDELAY*50)+300, (CURSOR_ON_LINE() || menuHorizontalPosition==1) ? attr : 0);
         lcdDrawCharAtt(MODEL_SETUP_2ND_COLUMN+10*FW, y, g_model.PULSEPOL ? '+' : '-', (CURSOR_ON_LINE() || menuHorizontalPosition==2) ? attr : 0);
         if (attr && (editMode>0 || p1valdiff))
          {
           switch (menuHorizontalPosition)
            {
            case 0:
             CHECK_INCDEC_MODELVAR_STARTPULSES_IF_CHANGE(event, g_model.PPMFRAMELENGTH, -20, protocol==PROTOCOL_PPM16 ? 0 : 35);
             break;
            case 1:
             CHECK_INCDEC_MODELVAR_STARTPULSES_IF_CHANGE(event, g_model.PPMDELAY, -4, 10);
             break;
            case 2:
             CHECK_INCDEC_MODELVAR_ZERO_STARTPULSES_IF_CHANGE(event, g_model.PULSEPOL, 1);
             break;
            }
          }
        } else if (menuHorizontalPosition>0 && attr) {MOVE_CURSOR_FROM_HERE();}
#if defined(PCM_PROTOCOL)
      if IS_PCM_PROTOCOL(protocol)
        {
         /*Type line*/
         lcdDrawTextLeft(y, STR_PROTO);
         lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN, y, RfOptionSettings.rfSubTypeNames+8*g_model.rfSubType, 8, menuHorizontalPosition == 0 ? attr : 0);
         if (attr && (editMode>0 || p1valdiff))
          {
           CHECK_INCDEC_MODELVAR_ZERO_STARTPULSES_IF_CHANGE(event, g_model.rfSubType, RfOptionSettings.rfSubTypeMax);
          }

         /*Frame line*/
         lcdDrawTextLeft(y+8, STR_PCMFRAME);
         lcdDrawText(MODEL_SETUP_2ND_COLUMN+3*FW, y+8, STR_MS);
         uint16_t PcmPeriod = CheckPCMPeriod();
         lcdDrawNumberNAtt(MODEL_SETUP_2ND_COLUMN, y+8, PcmPeriod/100, PREC1|LEFT, 4);
         lcdDrawTextAtIndex(MODEL_SETUP_2ND_COLUMN+7*FW+1, y+8, STR_NCHANNELS, FUT_PCM1024_PROP_CH_NB/4/*8CH*/, 0);
        }
#endif
#if (SERIAL_PROTOCOL==DSM)
      if (IS_DSM2_SERIAL_PROTOCOL(protocol))
        {
         lcdDrawTextLeft(y, STR_TYPE);
         lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN, y, RfOptionSettings.rfSubTypeNames+4*g_model.rfSubType, 4, menuHorizontalPosition == 0 ? attr : 0);
         if (attr && (editMode>0 || p1valdiff))
          {
           CHECK_INCDEC_MODELVAR_ZERO_STARTPULSES_IF_CHANGE(event, g_model.rfSubType, RfOptionSettings.rfSubTypeMax);
          }
        }
#elif (SERIAL_PROTOCOL==CRSF)
       if (IS_CRSF_PROTOCOL(protocol))
        {
         horzpos_t l_posHorz = menuHorizontalPosition;
         lcdDrawTextLeft(y, STR_RXNUM);
         coord_t xOffsetBind = MODEL_SETUP_BIND_OFS;
         lcdDrawNumberNAtt(MODEL_SETUP_2ND_COLUMN + 1 * FW, y, g_model.modelId,
                           (l_posHorz==0 ? attr : 0));

         if (attr && l_posHorz==0 && (editMode>0 || p1valdiff))
          {
           const uint8_t oldModelId=g_model.modelId;
           CHECK_INCDEC_MODELVAR_ZERO(event, g_model.modelId, MAX_MODELS);
#if !defined(SIMU)
           if (g_model.modelId!=oldModelId) CRSF_ModelEdited();
#endif
          }

         lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN+xOffsetBind, y, STR_MODULE_BIND,
                        l_posHorz==1 ? attr : 0);
         lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN+MODEL_SETUP_RANGE_OFS+xOffsetBind, y,
                        STR_MODULE_RANGE, l_posHorz==2 ? attr : 0);

#if !defined(SIMU)
         // Bind is a one-shot CRSF command, like the ELRS Lua Bind button.
         if (attr && l_posHorz==1 && s_editMode>0)
          {
           CRSF_BindEdited();
           s_editMode=0;
          }

         // Range is active only while this field remains in edit mode.
         if (attr && l_posHorz==2 && s_editMode>0)
          {
           systemBolls.rangeModeIsOn=true;
           CRSF_RangeSet(1);
          }
         else
          {
           systemBolls.rangeModeIsOn=false;
           CRSF_RangeSet(0);
          }
#else
         if (!(attr && l_posHorz==2 && s_editMode>0)) systemBolls.rangeModeIsOn=false;
#endif
        }
#elif (SERIAL_PROTOCOL==SBUS)
      if (IS_SBUS_PROTOCOL(protocol))
        {
         menuHorizontalPosition = 0; // force Hpos
         lcdDrawTextLeft(y, STR_PERIOD);
         lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN, y, RfOptionSettings.rfSubTypeNames+2*g_model.rfSubType, 2, menuHorizontalPosition == 0 ? attr : 0);
         lcdDrawText(MODEL_SETUP_2ND_COLUMN+2*FW, y, STR_MS);
         if (attr && (editMode>0 || p1valdiff))
          {
           CHECK_INCDEC_MODELVAR_ZERO(event, g_model.rfSubType, RfOptionSettings.rfSubTypeMax);
          }
        }
#elif (SERIAL_PROTOCOL==SUMD)
      if (IS_SUMD_PROTOCOL(protocol))
        {
         menuHorizontalPosition = 0; // force Hpos
         lcdDrawTextLeft(y, STR_PERIOD);
         lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN, y, RfOptionSettings.rfSubTypeNames+2*g_model.rfSubType, 2, menuHorizontalPosition == 0 ? attr : 0);
         lcdDrawText(MODEL_SETUP_2ND_COLUMN+2*FW, y, STR_MS);
         if (attr && (editMode>0 || p1valdiff))
          {
           CHECK_INCDEC_MODELVAR_ZERO(event, g_model.rfSubType, RfOptionSettings.rfSubTypeMax);
          }
        }
#elif (SERIAL_PROTOCOL==MULTIMODULE)
        else if IS_MULTIMODULE_PROTOCOL(protocol)
          {
            uint8_t multi_rfProto = (uint8_t)g_model.MULTIRFPROTOCOL;
            const mm_protocol_definition *pdef = getMultiProtocolDefinition(multi_rfProto);

            lcdDrawTextLeft(y, NO_INDENT(STR_PROTO));

            g_model.MULTIRFPROTOCOL = limit<int8_t>(MM_RF_PROTO_FIRST+1, g_model.MULTIRFPROTOCOL, MM_RF_PROTO_LAST);
            lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN, y, pdef->protoNameString, MM_PROTO_NAME_LEN, (menuHorizontalPosition <= 0 ? attr : 0 ));

            if (attr  && (editMode>0) && (menuHorizontalPosition == 0))
              {
                uint8_t multiRfProto = (uint8_t)g_model.MULTIRFPROTOCOL;
                CHECK_INCDEC_MODELVAR(event, multiRfProto, MM_RF_PROTO_FIRST+1, MM_RF_PROTO_LAST);
                if (checkIncDec_Ret)
                  {
                    g_model.MULTIRFPROTOCOL = (int8_t)multiRfProto;
                    g_model.rfSubType = 0;
                    g_model.rfOptionValue2 = 0;
                  }
              }
          }
#endif
#if defined(SPIMODULES)
       else if IS_SPIMODULES_PROTOCOL(protocol)
        {
         lcdDrawTextLeft(y, NO_INDENT(STR_PROTO));
         lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN, y, Protos[g_model.rfProtocol].ProtoName, menuHorizontalPosition == 0 ? attr : 0);

         if (attr  && (editMode>0) && (menuHorizontalPosition == 0))
         {
           CHECK_INCDEC_MODELVAR(event, protocol, LASTPROTOMENU1, PROTOCOL_COUNT-1);
         }
        }
#endif
     }
     break;
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------

    case ITEM_MODEL_PROTOCOL_PARAMS_LINE_1:
     if PROTO_IS_SYNC
     {
#if (SERIAL_PROTOCOL==DSM)
       if (IS_DSM2_SERIAL_PROTOCOL(protocol))
        {
         horzpos_t l_posHorz = menuHorizontalPosition;
         lcdDrawTextLeft(y, STR_RXNUM);
         coord_t xOffsetBind = MODEL_SETUP_BIND_OFS;
         if (xOffsetBind)
          lcdDrawNumberNAtt(MODEL_SETUP_2ND_COLUMN + 1 * FW, y, g_model.modelId, (l_posHorz==0 ? attr : 0));
         if (attr && l_posHorz==0)
          {
           if (editMode>0 || p1valdiff)
            {
             CHECK_INCDEC_MODELVAR_ZERO(event, g_model.modelId, MAX_MODELS);
            }
          }
         lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN+xOffsetBind, y, STR_MODULE_BIND, l_posHorz==1 ? attr : 0);
         lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN+MODEL_SETUP_RANGE_OFS+xOffsetBind, y, STR_MODULE_RANGE, l_posHorz==2 ? attr : 0);

         if (attr && l_posHorz>0 && s_editMode>0)
          {
           if (l_posHorz == 1)
            {
             if (systemBolls.protoMode != BIND_MODE)
             {
               PROTOCOL_SetBindState(10000); // 10 Sec
               s_editMode = 0; // reset bind button
             }
            }
           else if (l_posHorz == 2)
            {
             systemBolls.rangeModeIsOn = true;
            }
          }
        }
#elif (SERIAL_PROTOCOL==CRSF)
      if (IS_CRSF_PROTOCOL(protocol))
        {
         menuHorizontalPosition = 0; // force Hpos
         // Baudrate controls the physical USART0 link ONLY (115.2K/400K).
         // Editing it reinitializes CRSF: keep this independent from Pack Rate.
         lcdDrawTextAtt(INDENT_WIDTH, y, STR_CRSF_BAUDRATE, 0);
         lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN, y,
                             STR_CRSF_BAUD_VALUES + 6*(CRSF_MENU_FAST_BAUD ? 1 : 0),
                             6, attr);
         if (attr && (editMode>0 || p1valdiff))
          {
           uint8_t oldBaud = g_model.rfOptionBool3;
           CHECK_INCDEC_MODELVAR_ZERO(event, g_model.rfOptionBool3, 1);
           // Restart after saving the NEW choice, not before.
           if (g_model.rfOptionBool3 != oldBaud)
             startPulses(PROTOCMD_INIT);
          }
        }
#elif (SERIAL_PROTOCOL==SBUS)
       if (IS_SBUS_PROTOCOL(protocol))
        {
         menuHorizontalPosition = 0; // force Hpos
         uint8_t rfOB1 = g_model.rfOptionBool1;
         ON_OFF_MENU_ITEM(g_model.rfOptionBool1, MODEL_SETUP_2ND_COLUMN, y, STR_TELEMETRY, attr, event);
         if (g_model.rfOptionBool1 != rfOB1) { startPulses(PROTOCMD_INIT); }; // Re init if change
        }
#elif (SERIAL_PROTOCOL==MULTIMODULE)
        if IS_MULTIMODULE_PROTOCOL(protocol)
          {
            lcdDrawTextLeft(y, STR_SUBPROTO);

            if (mm_type1_packet_ptr->qty_sub_proto)
              {
                lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN+ 0 * FW, y, mm_type1_packet_ptr->sub_proto_name, MM_SUB_PROTO_NAME_LEN, (menuHorizontalPosition == 0 ? (attr|BSS) : (0|BSS) ) );
              }
            else
              {
                lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN,y,STR_DUMMY,attr);
              }

            if (attr && (editMode>0))
              {
                if (mm_type1_packet_ptr->qty_sub_proto)
                  CHECK_INCDEC_MODELVAR(event, g_model.rfSubType, 0, (mm_type1_packet_ptr->qty_sub_proto) -1);
              }
          }
#endif
#if defined(SPIMODULES)
      if IS_SPIMODULES_PROTOCOL(protocol)
        {
         lcdDrawTextLeft(y, STR_SUBPROTO);
         if (RfOptionSettings.rfSubTypeMax)   // Check if Subtype exist
          {
           lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN, y, RfOptionSettings.rfSubTypeNames+4*g_model.rfSubType, 4, menuHorizontalPosition == 0 ? attr : 0);
          }
         else
         {
           lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN,y,STR_DUMMY,attr);
         }

         if(menuHorizontalPosition > 0 && attr) REPEAT_LAST_CURSOR_MOVE(); // keep cursor in valid field

         if (attr  && (editMode>0) && menuHorizontalPosition == 0)
         {
            if (RfOptionSettings.rfSubTypeMax)
            {
              CHECK_INCDEC_MODELVAR_ZERO_STARTPULSES_IF_CHANGE(event, g_model.rfSubType, RfOptionSettings.rfSubTypeMax); // TODO SUBTYPE
            }
         }
        }
#endif
      }
     break;
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------

    case ITEM_MODEL_PROTOCOL_PARAMS_LINE_2:
     if PROTO_IS_SYNC
     {
#if (SERIAL_PROTOCOL==CRSF)
       if (IS_CRSF_PROTOCOL(protocol))
        {
         menuHorizontalPosition = 0;
         lcdDrawTextAtt(INDENT_WIDTH, y, STR_CRSF_PACKET_RATE, 0);
#if defined(CPUM2560) || defined(CPUXMEGA)
         if (crsf_menu_rate_field && crsf_menu_rate_selected < crsf_menu_rate_count)
         {
           lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN, y,
                          CRSF_RateLabel(crsf_menu_rate_selected), attr | BSS);
           if (crsf_pwr_state == CRSF_PWR_READY && attr && (editMode>0 || p1valdiff))
           {
             uint8_t old = crsf_menu_rate_selected;
             uint8_t idx = old;
             CHECK_INCDEC_MODELVAR_ZERO(event, idx, crsf_menu_rate_count-1);
             if (idx != old)
             {
               int8_t dir = (idx > old) ? 1 : -1;
               CRSF_RateEdited(CRSF_MenuNextRate(old, dir));
             }
           }
         }
         else lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN, y, STR_CRSF_WAIT_RATE, attr);
#else
         lcdDrawNumberNAtt(MODEL_SETUP_2ND_COLUMN, y, convertPktRateToPeriod(), attr);
         lcdDrawText(MODEL_SETUP_2ND_COLUMN+4*FW, y, STR_MS);
#endif
        }
#endif
#if (SERIAL_PROTOCOL==MULTIMODULE)
       if IS_MULTIMODULE_PROTOCOL(protocol)
        {
         horzpos_t l_posHorz = menuHorizontalPosition;
         lcdDrawTextLeft(y, STR_RXNUM);
         lcdDrawNumberNAtt(MODEL_SETUP_2ND_COLUMN + 1 * FW, y, g_model.modelId, (l_posHorz==0 ? attr : 0));
         if (attr && l_posHorz==0)
          {
           if (editMode>0 || p1valdiff)
            {
             CHECK_INCDEC_MODELVAR_ZERO(event, g_model.modelId, MULTI_RF_RXNUM_LAST);
            }
          }

            lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN+MODEL_SETUP_BIND_OFS, y, STR_MODULE_BIND, l_posHorz==1 ? attr : 0);
            if (attr && l_posHorz ==1)
            {
              if (systemBolls.protoMode == NORMAL_MODE && !mm_type1_packet_ptr->mm_is_binding && s_editMode >0)
              PROTOCOL_SetBindState(800); // 8 Seconds. Maximum bind time of MM is 10 seconds.

              s_editMode =0;

              if (mm_type1_packet_ptr->mm_is_binding) // Flash bind button. Gives feedback for MM hardcoded auto-binds.
              lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN+MODEL_SETUP_BIND_OFS, y, STR_MODULE_BIND, l_posHorz==1 ? attr | BLINK : 0);
            }

            lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN+MODEL_SETUP_RANGE_OFS+MODEL_SETUP_BIND_OFS, y, STR_MODULE_RANGE, l_posHorz==2 ? attr : 0);
            if (attr && l_posHorz ==2 && s_editMode>0)
            systemBolls.rangeModeIsOn = true;
            else
            systemBolls.rangeModeIsOn = false;
          }
#endif
#if defined(SPIMODULES)
       if IS_SPIMODULES_PROTOCOL(protocol)
        {
         horzpos_t l_posHorz = menuHorizontalPosition;
         lcdDrawTextLeft(y, STR_RXNUM);
         coord_t xOffsetBind = MODEL_SETUP_BIND_OFS;
         if (xOffsetBind)
          lcdDrawNumberNAtt(MODEL_SETUP_2ND_COLUMN + 1 * FW, y, g_model.modelId, (l_posHorz==0 ? attr : 0));
         if (attr && l_posHorz==0)
          {
           if (editMode>0 || p1valdiff)
            {
             CHECK_INCDEC_MODELVAR_ZERO(event, g_model.modelId, MAX_MODELS);
            }
          }
         lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN+xOffsetBind, y, STR_MODULE_BIND, l_posHorz==1 ? attr : 0);
         lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN+MODEL_SETUP_RANGE_OFS+xOffsetBind, y, STR_MODULE_RANGE, l_posHorz==2 ? attr : 0);

         if (attr && l_posHorz>0 && s_editMode>0)
          {
           if (l_posHorz == 1)
            {
             if (systemBolls.protoMode != BIND_MODE)
              {
               systemBolls.protoMode = BIND_MODE;
               startPulses(PROTOCMD_BIND);
              }
            }
           else if (l_posHorz == 2)
            {
             systemBolls.rangeModeIsOn = true;
            }
          }
         if (attr && l_posHorz == 1 && systemBolls.protoMode == BIND_MODE && s_editMode<1)
          {
           systemBolls.protoMode = NORMAL_MODE;
           startPulses(PROTOCMD_INIT);
          }
        }
#endif
      }
     break;
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------

    case ITEM_MODEL_PROTOCOL_PARAMS_LINE_3:
     if PROTO_IS_SYNC
     {
#if (SERIAL_PROTOCOL==CRSF)
       if (IS_CRSF_PROTOCOL(protocol))
        {
         menuHorizontalPosition = 0;
         lcdDrawTextAtt(INDENT_WIDTH, y, RfOptionSettings.rfOptionValue2Name, 0);
#if !defined(SIMU)
         if (crsf_pwr_tlm_display != 0xFF)
         {
           lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN, y,
                        STR_CRSF_TLM_VALUES + 5*crsf_pwr_tlm_display, 5, attr);
           if (crsf_pwr_state==CRSF_PWR_READY && attr && (editMode>0 || p1valdiff))
           {
             uint8_t ui=crsf_pwr_tlm_display;
             CHECK_INCDEC_MODELVAR_ZERO(event, ui, 9);
             if (ui!=crsf_pwr_tlm_display) CRSF_TlmEdited(ui);
           }
         }
         else lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN,y,STR_CRSF_WAIT_RATE,attr);
#else
         uint8_t ratio = g_model.rfOptionValue2 <= 9 ? g_model.rfOptionValue2 : 0;
         lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN,y,
                             STR_CRSF_TLM_VALUES+5*ratio,5,attr);
         if (attr && (editMode>0 || p1valdiff))
           CHECK_INCDEC_MODELVAR_ZERO(event,g_model.rfOptionValue2,9);
#endif
        }
#endif
#if (SERIAL_PROTOCOL==MULTIMODULE)
      if IS_MULTIMODULE_PROTOCOL(protocol)
        {
          ON_OFF_MENU_ITEM(g_model.AUTOBINDMODE, MODEL_SETUP_2ND_COLUMN, y, STR_AUTOBIND, attr, event);
        }
#endif
#if defined(SPIMODULES)
       if IS_SPIMODULES_PROTOCOL(protocol)
        {
         if (RfOptionSettings.rfOptionValue1Max != RfOptionSettings.rfOptionValue1Min)
          {
           lcdDrawTextLeft(y, RfOptionSettings.rfOptionValue1Name);
           lcdDrawNumberNAtt(MODEL_SETUP_2ND_COLUMN + 5 * FW, y, g_model.rfOptionValue1, attr);
           if (attr)
            {
             CHECK_INCDEC_MODELVAR(event, g_model.rfOptionValue1, RfOptionSettings.rfOptionValue1Min, RfOptionSettings.rfOptionValue1Max);
            }
          }
         else
          {
           lcdDrawTextAtt(0,y,STR_DUMMY,attr);
          }
        }
#endif
      }
     break;
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------

    case  ITEM_MODEL_PROTOCOL_PARAMS_LINE_4: //Option1 for SPIMOD
     if PROTO_IS_SYNC
     {
#if (SERIAL_PROTOCOL==CRSF)
       if (IS_CRSF_PROTOCOL(protocol))
       {
         menuHorizontalPosition = 0;
         lcdDrawTextAtt(INDENT_WIDTH, y, STR_CRSF_SWITCH_MODE, 0);
#if !defined(SIMU)
         if (crsf_menu_switch_field && CRSF_SwitchSelectable(crsf_menu_switch_selected))
         {
           lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN, y,
                          CRSF_SwitchLabel(crsf_menu_switch_selected), attr);
           if (crsf_pwr_state==CRSF_PWR_READY && attr && (editMode>0 || p1valdiff))
           {
             const uint8_t old=crsf_menu_switch_selected;
             uint8_t idx=old;
             CHECK_INCDEC_MODELVAR_ZERO(event,idx,CRSF_SwitchFullRate()?2:1);
             if (idx!=old)
             {
               const int8_t dir=(idx>old)?1:-1;
               CRSF_SwitchEdited(CRSF_MenuNextSwitch(old,dir));
             }
           }
         }
         else lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN,y,STR_CRSF_WAIT_RATE,attr);
#else
         lcdDrawTextAtt(MODEL_SETUP_2ND_COLUMN,y,PSTR("---"),attr);
#endif
       }
#endif
#if (SERIAL_PROTOCOL==MULTIMODULE)
      if IS_MULTIMODULE_PROTOCOL(protocol)
        {
         ON_OFF_MENU_ITEM(g_model.LOWPOWERMODE, MODEL_SETUP_2ND_COLUMN, y, STR_MULTI_LOWPOWER, attr, event);
        }
#endif
#if defined(SPIMODULES)
       if IS_SPIMODULES_PROTOCOL(protocol)
        {
         if (RfOptionSettings.rfOptionValue2Max != RfOptionSettings.rfOptionValue2Min)
          {
           lcdDrawTextLeft(y, RfOptionSettings.rfOptionValue2Name);
           lcdDrawNumberNAtt(MODEL_SETUP_2ND_COLUMN + 5 * FW, y, g_model.rfOptionValue2, attr);
           if (attr)
            {
             CHECK_INCDEC_MODELVAR(event, g_model.rfOptionValue2, RfOptionSettings.rfOptionValue2Min, RfOptionSettings.rfOptionValue2Max);
            }
          }
         else
          {
           lcdDrawTextAtt(0,y,STR_DUMMY,attr);
          }
        }
#endif
      }
     break;
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------

    case ITEM_MODEL_PROTOCOL_PARAMS_LINE_5:
     if PROTO_IS_SYNC
     {
#if (SERIAL_PROTOCOL==CRSF)
       if (IS_CRSF_PROTOCOL(protocol))
       {
         menuHorizontalPosition = 0;
#if defined(TRANSLATIONS_FR)
          lcdDrawTextAtt(INDENT_WIDTH, y, STR_CRSF_POWER, 0);
#elif defined(TRANSLATIONS_ES)
          lcdDrawTextAtt(INDENT_WIDTH, y, PSTR("Potencia"), 0);
#else
          lcdDrawTextAtt(INDENT_WIDTH, y, PSTR("RF Power"), 0);
#endif
#if !defined(SIMU)
         const uint8_t selection=crsf_pwr_display_power;
         lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN,y,
                    STR_CRSF_POWER_UI_TEST_VALUES+6*selection,6,attr);
         if (crsf_pwr_state==CRSF_PWR_READY && attr && (editMode>0 || p1valdiff))
         {
           uint8_t ui=selection;
           CHECK_INCDEC_MODELVAR_ZERO(event,ui,9);
           if (ui!=selection)
           {
             int8_t direction=ui>selection ? 1 : -1;
             CRSF_PowerEdited(CRSF_PwrSelectable(ui) ? ui :
                                     CRSF_PwrNextSelection(selection,direction));
           }
         }
#else
         const uint8_t selection=g_model.rfOptionValue3<=9 ? g_model.rfOptionValue3 : 0;
         lcdDrawSizedTextAtt(MODEL_SETUP_2ND_COLUMN,y,
                    STR_CRSF_POWER_UI_TEST_VALUES+6*selection,6,attr);
         if (attr && (editMode>0 || p1valdiff))
         {
#if defined(SIMU)
           const uint8_t old=g_model.rfOptionValue3;
#endif
           CHECK_INCDEC_MODELVAR_ZERO(event,g_model.rfOptionValue3,9);
#if defined(SIMU)
           if (old != g_model.rfOptionValue3) menuSimuManagePower(protocol);
#endif
         }
#endif
       }
#endif
#if (SERIAL_PROTOCOL==MULTIMODULE)
      if IS_MULTIMODULE_PROTOCOL(protocol)
        {
         int8_t optionValue =  g_model.rfOptionValue2;
#if defined (PCB_EVO)
         const uint8_t multi_proto = (uint8_t)g_model.MULTIRFPROTOCOL;
#endif
         if (mm_type1_packet_ptr->option_text_displayed)
          {
           lcdDrawTextLeft(y, (pm_char*)pgm_read_word_near(&optionsstr[mm_type1_packet_ptr->option_text_displayed]));
#if defined (PCB_EVO)
           if (multi_proto == MM_RF_PROTO_28_AFHDS2A)
           {
             //optionValue = 50 + 5 * optionValue; // Displayed value is overrange.
             lcdDrawNumberNAtt(MODEL_SETUP_2ND_COLUMN + 4 * FW, y, (50 + 5 * optionValue), attr);
           }
           else
#endif
             lcdDrawNumberNAtt(MODEL_SETUP_2ND_COLUMN + 4 * FW, y, optionValue, attr);

           if (attr  && (editMode>0) && (menuHorizontalPosition == 0))
            {
#if defined (PCB_EVO)
             if (multi_proto == MM_RF_PROTO_28_AFHDS2A)
              {
               CHECK_INCDEC_MODELVAR(event, g_model.rfOptionValue2, 0, 70);
             }
             else if (multi_proto == MM_RF_PROTO_27_OpnLrs)
             {
              CHECK_INCDEC_MODELVAR(event, g_model.rfOptionValue2, -1, 7);
             }
             else
#endif
              {
               CHECK_INCDEC_MODELVAR(event, g_model.rfOptionValue2, -128, 127);
              }
            }
          }
         else
         {
           lcdDrawTextLeft(y, STR_DUMMY);
         }
        }
#endif
#if defined(SPIMODULES)
       if IS_SPIMODULES_PROTOCOL(protocol)
        {
         if (RfOptionSettings.rfOptionValue3Max)
          {
           lcdDrawTextLeft(y, RfOptionSettings.rfOptionValue3Name);
           lcdDrawNumberNAtt(MODEL_SETUP_2ND_COLUMN + 5 * FW, y, g_model.rfOptionValue3, attr);
           if (attr)
            {
             CHECK_INCDEC_MODELVAR_ZERO(event, g_model.rfOptionValue3, RfOptionSettings.rfOptionValue3Max);
#if defined(SIMU)
             menuSimuManagePower(protocol);
#endif
            }
          }
         else
          {
           lcdDrawTextAtt(0,y,STR_DUMMY,attr);
          }
        }
#endif
      }
     break;
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------

    case ITEM_MODEL_PROTOCOL_PARAMS_LINE_6:
     if PROTO_IS_SYNC
     {
#if (SERIAL_PROTOCOL==CRSF)
       if (IS_CRSF_PROTOCOL(protocol))
       {
         menuHorizontalPosition = 0;
         lcdDrawTextLeft(y, STR_TELEMETRY);
         g_model.rfOptionBool1 = !onoffMenuItem(!g_model.rfOptionBool1,
                            MODEL_SETUP_2ND_COLUMN, y, PSTR(""),
                            attr, event);
       }
#endif
#if defined(SPIMODULES)
      if IS_SPIMODULES_PROTOCOL(protocol)
        {
         if (RfOptionSettings.rfOptionBool1Used)
          {
           ON_OFF_MENU_ITEM(g_model.rfOptionBool1, MODEL_SETUP_2ND_COLUMN, y, RfOptionSettings.rfOptionBool1Name, attr, event);
          }
         else
          {
           lcdDrawTextAtt(0,y,STR_DUMMY,attr);
          }
        }
#endif
      }
     break;

#if defined(SPIMODULES)
    case ITEM_MODEL_PROTOCOL_PARAMS_LINE_7:
     if PROTO_IS_SYNC
     {
      if IS_SPIMODULES_PROTOCOL(protocol)
        {
         if (RfOptionSettings.rfOptionBool2Used)
          {
           ON_OFF_MENU_ITEM(g_model.rfOptionBool2, MODEL_SETUP_2ND_COLUMN, y, RfOptionSettings.rfOptionBool2Name, attr, event);
          }
         else
          {
           lcdDrawTextAtt(0,y,STR_DUMMY,attr);
          }
        }
      }
     break;

    case ITEM_MODEL_PROTOCOL_PARAMS_LINE_8:
     if PROTO_IS_SYNC
     {
      if IS_SPIMODULES_PROTOCOL(protocol)
        {
         if (RfOptionSettings.rfOptionBool3Used)
          {
           ON_OFF_MENU_ITEM(g_model.rfOptionBool3, MODEL_SETUP_2ND_COLUMN, y, RfOptionSettings.rfOptionBool3Name, attr, event);
#ifdef PROTO_HAS_CC2500
           if ((protocol == PROTOCOL_HOTT) && (g_model.rfOptionBool3)) pushMenu(menuHottTextMode);
#endif
          }
         else
          {
           lcdDrawTextAtt(0,y,STR_DUMMY,attr);
          }
        }
      }
     break;

#endif
    }
  }

 if (!PROTO_IS_SYNC)
  {
   flightReset();
   systemBolls.rangeModeIsOn = false;

#if (SERIAL_PROTOCOL==CRSF)
   // Initialisation uniquement lors du passage d'un AUTRE protocole vers
   // CRSF (typiquement apres la creation d'un nouveau modele).
   // 0 = Telemetrie ON, 1 = Telemetrie OFF dans notre menu CRSF.
   // Ne pas forcer ce bit au chargement ou lors de la reouverture du menu :
   // les modeles CRSF deja enregistres doivent conserver leur choix ON/OFF.
   if (IS_CRSF_PROTOCOL(protocol) && !IS_CRSF_PROTOCOL(g_model.rfProtocol))
     {
       g_model.rfOptionBool1 = 1;  // Nouveau choix CRSF : OFF par defaut
       g_model.rfOptionValue3 = 0;  // RF Power local UI test: no selection
       // Le changement de protocole a deja marque EE_MODEL via checkIncDecModel().
     }
#endif

   g_model.rfProtocol = protocol;
   systemBolls.protoMode = NORMAL_MODE;
   startPulses(PROTOCMD_INIT);
  }
}
