/*
 *   $Id: prefsinterface.c,v 1.10 2009/01/01 00:02:16 rramirez Exp $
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
#include "prefsinterface.h"
#include "flite.h"

/***********************************************************************
 *
 *      Private variables
 *
 ***********************************************************************/
static Boolean showFirst = false;

#ifdef OPT_SPEAK
static const UInt32 volumeValues[] = {
    512,
    1024,
    2048,
    4096,
    8192,
    16384,
    32768
};

#define NUM_VOLUME_VALUES ( sizeof volumeValues / sizeof *volumeValues )
#endif

/* Handle the Hardcopy preferences */
Boolean PrefsInterfacePreferenceEvent(ActionType action) {
    Boolean handled;

    handled = false;

    switch (action) {
        case SPEAK_VOLUME:{
                UInt16 oldVolume;
                Int16 selection;

                currentForm = FrmGetActiveForm();

                selection = LstGetSelection(getObjectPtr(lstVolume));

                if (selection < 0)
                    break;

                oldVolume = myconfig->speechVolume;
                myconfig->speechVolume =
                    volumeValues[LstGetSelection(getObjectPtr(lstVolume))];
                Speak(LstGetSelectionText(getObjectPtr(lstVolume), selection));
                myconfig->speechVolume = oldVolume;
                break;
            }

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

#ifdef OPT_SPEAK
            if (haveFlite) {
                UInt16 i;

                for (i = 0; i < NUM_VOLUME_VALUES - 1; i++) {
                    if (myconfig->speechVolume <=
                        (volumeValues[i] + volumeValues[i + 1]) / 2)
                        break;
                }
                LstSetSelection(getObjectPtr(lstVolume), i);
                setPopUp(trgVolume, lstVolume);
            }
#endif
            setControlValue(chkShowChapterVerseInSearch,
                !!GET_FLAG_SHOW_CHAPTER_VERSE_IN_SEARCH());
            setControlValue(chkLookupInPPI, !!GET_FLAG_PPI());
            setControlValue(chkXlitPPI, !!GET_FLAG_XLIT_PPI());
            setControlValue(chkShowPopupOptionInViewer,
                !!GET_FLAG_SHOW_POPUP_LIST_IN_VIEWER());
            setControlValue(chkPopupXref, !!GET_FLAG_LONG_TAP_POPUP_XREF());
            handled = true;
            break;
        case SAVE:

            currentForm = FrmGetActiveForm();

#ifdef OPT_SPEAK
            if (haveFlite)
                myconfig->speechVolume =
                    volumeValues[LstGetSelection(getObjectPtr(lstVolume))];
#endif
            SET_FLAG_PPI(getControlValue(chkLookupInPPI));
            SET_FLAG_LONG_TAP_POPUP_XREF(getControlValue(chkPopupXref));
            SET_FLAG_XLIT_PPI(getControlValue(chkXlitPPI));
            SET_FLAG_SHOW_CHAPTER_VERSE_IN_SEARCH(getControlValue
                (chkShowChapterVerseInSearch));
            SET_FLAG_SHOW_POPUP_LIST_IN_VIEWER(getControlValue
                (chkShowPopupOptionInViewer));
            handled = true;

            break;
        default:
            handled = false;
            break;
    }
    return handled;
}



/* Nominate the Hardcopy section to be shown first when the prefsform loads */
void PrefsInterfaceShowFirst(void)
{
    showFirst = true;
}



/* Event handler for the Hardcopy preference */
Boolean PrefsInterfacePalmEvent(EventType * event       /* pointer to an EventType structure */
    ) {
    Boolean handled;

    handled = false;

    switch (event->eType) {
        default:
            handled = false;
    }

    return handled;
}
