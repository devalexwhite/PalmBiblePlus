/*
 *   $Id: prefsperformance.c,v 1.12 2005/09/16 12:16:14 arpruss Exp $
 *
 *   Bible Reader for Palm
 *   Copyright (C) 2001  Ho Chuen Poon
 *   Modifications (C) 2003 Yih-Chun Hu
 *
 *   This program is free software; you can redistribute it and/or
 *   modify it under the terms of the GNU General Public License
 *   as published by the Free Software Foundation; either version 2
 *   of the License, or (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, write to the Free Software
 *   Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
 *
 *   You may contact Ho Chuen Poon at poetry@hongkong.com
 *
 *   These work have been taken from the initial work of Rober O'Connor
 *
 */

#include <PalmOS.h>
#include "PalmBible.h"
#include "Palmbible_Res.h"
#include "prefsperformance.h"

UInt16 versionLimits[] = { 12, 24, 48, 100, 150, 200, 500 };
UInt16 autoffTypes[] = { DEFAULT_AUTOOFF_TIME, 0, 60, 120, 300, 600 };

/***********************************************************************
 *
 *      Private variables
 *
 ***********************************************************************/
static Boolean showFirst = false;

static UInt16 GetVersionLimitIndex(UInt16 limit)
{
    UInt16 i;

    for (i = 0; i < NUM_VERSION_LIMITS; i++) {
        if (versionLimits[i] == limit)
            return i;
    }
    return 0;                   // should never happen
}

static UInt16 GetAutoOffTypesIndex(UInt16 limit)
{
    UInt16 i;

    for (i = 0; i < NUM_AUTOOFF_TYPES; i++) {
        if (autoffTypes[i] == limit)
            return i;
    }
    return 0;                   // should never happen
}

/* Handle the Hardcopy preferences */
Boolean PrefsPerformancePreferenceEvent(ActionType action) {
    Boolean handled;

    handled = false;

    switch (action) {
        case AVAILABLE:
            /*
             * Always available 
             */
            handled = true;
            break;
        case SHOWFIRST:
            handled = showFirst;
            showFirst = false;
            break;
        case LOAD:
            currentForm = FrmGetActiveForm();

            setControlValue(chkAutoOffInAutoScroll,
                GET_FLAG_AUTOOFF_IN_AUTOSCROLL());
            setControlValue(chkFastSearch, GET_FLAG_FAST_SEARCH());
            setControlValue(chkCtnRedraw, GET_FLAG_CTN_REDRAW());
            setControlValue(chkNoFontHack, GET_FLAG_NO_FONTHACK());
            setControlValue(chkAlwaysSearchLauncherDir,
                Limits()->searchLauncher);
            LstSetSelection(getObjectPtr(lstDmxVersionLimit),
                GetVersionLimitIndex(limits.dmxVersionLimit));
            setPopUp(trgDmxVersionLimit, lstDmxVersionLimit);
            LstSetSelection(getObjectPtr(lstAutoOffType),
                GetAutoOffTypesIndex(limits.AutoOffTime));
            setPopUp(trgAutoOffType, lstAutoOffType);
            handled = true;
            break;
        case SAVE:{
                UInt16 dmxVersionLimit;

                currentForm = FrmGetActiveForm();

                SET_FLAG_AUTOOFF_IN_AUTOSCROLL(getControlValue
                    (chkAutoOffInAutoScroll));
                SET_FLAG_FAST_SEARCH(getControlValue(chkFastSearch));
                SET_FLAG_CTN_REDRAW(getControlValue(chkCtnRedraw));

                // Schedule a restart if it has changed.
                if (getControlValue(chkNoFontHack) != GET_BFLAG_NO_FONTHACK()) {
                    prefsNeedRestart = true;
                }

                if (getControlValue(chkAlwaysSearchLauncherDir) !=
                     Limits()->searchLauncher) {
                    prefsNeedRestart = true;
                }

                dmxVersionLimit =
                    versionLimits[LstGetSelection(getObjectPtr
                        (lstDmxVersionLimit))];
                if (dmxVersionLimit != limits.dmxVersionLimit) {
                    prefsNeedRestart = true;
                    limits.dmxVersionLimit = dmxVersionLimit;
                    SaveLimits();
                }
                dmxVersionLimit =
                    autoffTypes[LstGetSelection(getObjectPtr(lstAutoOffType))];
                if (dmxVersionLimit != limits.AutoOffTime) {
                    limits.AutoOffTime = dmxVersionLimit;
                    SaveLimits();
                    UnSetAutoOff();
                    SetAutoOff();
                }
                SET_FLAG_NO_FONTHACK(getControlValue(chkNoFontHack));
                Limits()->searchLauncher = getControlValue(chkAlwaysSearchLauncherDir);
                handled = true;
                break;
            }
        default:
            handled = false;
            break;
    }
    return handled;
}



/* Nominate the Hardcopy section to be shown first when the prefsform loads */
void PrefsPerformanceShowFirst(void)
{
    showFirst = true;
}



/* Event handler for the Hardcopy preference */
Boolean PrefsPerformancePalmEvent(EventType * event     /* pointer to an EventType structure */
    ) {
    Boolean handled;

    handled = false;

    switch (event->eType) {
        default:
            handled = false;
    }

    return handled;
}
