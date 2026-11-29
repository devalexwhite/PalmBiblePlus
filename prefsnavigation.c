/*
 *   $Id: prefsnavigation.c,v 1.11 2005/08/16 12:35:40 arpruss Exp $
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
#include "PalmBible_res.h"
#include "prefsnavigation.h"

/***********************************************************************
 *
 *      Private variables
 *
 ***********************************************************************/
static Boolean showFirst = false;

/* PLUCKER
static FontsActionType    	fontsAction;
static FontsRangeType  	  	fontsRange;
static FontsLinkType      	fontsLink;
*/

/* Handle the Hardcopy preferences */
Boolean PrefsNavigationPreferenceEvent(ActionType action) {
    Boolean handled;
    UInt16 objIndex;            // For saving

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
        case CLEAR:
            frmPref_EraseBox();
            handled = false;
            break;
        case LOAD:
            currentForm = FrmGetActiveForm();

            if (GET_FLAG_SORT_BOOKNAMES())
                FrmSetControlGroupSelection(currentForm, 3,
                    pbtSortBooksAlphabetical);
            else
                FrmSetControlGroupSelection(currentForm, 3,
                    pbtSortBooksCanonical);
            setControlValue(chkGotoAfterJump, GET_FLAG_DUAL_GOTO());
            setControlValue(chkOldGoto, GET_FLAG_OLD_GOTO());
            setControlValue(chkSaveHistory, GET_FLAG_SAVE_HISTORY());
// arpruss: 04/05/04
//            setControlValue( chkVerseIncrement, GET_FLAG_VERSE_INCREMENT() );
//                      setControlValue( chkTapAutoScroll, GET_FLAG_TAP_AUTOSCROLL() );
            setControlValue(chkEnableXrefs, !GET_FLAG_NO_XREF());
            handled = true;
            break;
        case SAVE:
            currentForm = FrmGetActiveForm();

            objIndex = FrmGetControlGroupSelection(currentForm, 3);
            switch (FrmGetObjectId(currentForm, objIndex)) {
                case pbtSortBooksAlphabetical:
                    ACTIVATE_FLAG_SORT_BOOKNAMES();
                    break;
                case pbtSortBooksCanonical:
                    DEACTIVATE_FLAG_SORT_BOOKNAMES();
                    break;
            }
            SET_FLAG_DUAL_GOTO(getControlValue(chkGotoAfterJump));
            SET_FLAG_OLD_GOTO(getControlValue(chkOldGoto));
// arpruss: 03/31/04
//                      if (getControlValue(chkHardKeys))
//                              ACTIVATE_FLAG_ENABLE_HARDKEYS();
//                      else
//                              DEACTIVATE_FLAG_ENABLE_HARDKEYS();

            SET_FLAG_SAVE_HISTORY(getControlValue(chkSaveHistory));
// arpruss: 04/05/04
//                      SET_FLAG_VERSE_INCREMENT(getControlValue(chkVerseIncrement));
//                      SET_FLAG_TAP_AUTOSCROLL(getControlValue(chkTapAutoScroll));
            // Schedule a restart if xrefs have changed.
            if (!getControlValue(chkEnableXrefs) != GET_BFLAG_NO_XREF()) {
                prefsNeedRestart = true;
            }

            SET_FLAG_NO_XREF(!getControlValue(chkEnableXrefs));
            handled = true;

            break;
        default:
            handled = false;
            break;
    }
    return handled;
}



/* Nominate the Hardcopy section to be shown first when the prefsform loads */
void PrefsNavigationShowFirst(void)
{
    showFirst = true;
}



/* Event handler for the Hardcopy preference */
Boolean PrefsNavigationPalmEvent(EventType * event      /* pointer to an EventType structure */
    ) {
    Boolean handled;

    handled = false;

    switch (event->eType) {
        default:
            handled = false;
    }

    return handled;
}
