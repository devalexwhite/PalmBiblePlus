/*
 *   $Id: prefsdisplay.c,v 1.8 2005/08/16 12:35:39 arpruss Exp $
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
#include "prefsdisplay.h"

/***********************************************************************
 *
 *      Private variables
 *
 ***********************************************************************/
// arpruss: 04/06/04
static UInt16 windowRatios[] = {
    DIVIDER_RATIO_MAX / 5,      // 1:4
    DIVIDER_RATIO_MAX / 4,      // 1:3
    DIVIDER_RATIO_MAX / 3,      // 1:2
    DIVIDER_RATIO_MAX * 2l / 5, // 2:3
    DIVIDER_RATIO_MAX / 2,      // 1:1
    DIVIDER_RATIO_MAX - DIVIDER_RATIO_MAX * 2l / 5,     // 3:2
    DIVIDER_RATIO_MAX - DIVIDER_RATIO_MAX / 3,  // 2:1
    DIVIDER_RATIO_MAX - DIVIDER_RATIO_MAX / 4,  // 3:1
    DIVIDER_RATIO_MAX - DIVIDER_RATIO_MAX / 5   // 4:1
};

#define NUM_WINDOW_RATIOS ( sizeof( windowRatios ) / sizeof( *windowRatios ) )
#define DEFAULT_RATIO_INDEX   4 // 1:1

static Boolean showFirst = false;

void ChangeWindowSize(Int16 direction)
{
    UInt16 value;
    Int16 i;

    value = myconfig->dividerRatio;
    if (value == 0)
        value = DIVIDER_RATIO_MAX / 2;
    if (0 < direction) {
        for (i = 0; i < NUM_WINDOW_RATIOS; i++) {
            if (value < windowRatios[i])
                break;
        }
        if (i == NUM_WINDOW_RATIOS)
            i = 0;
    } else {
        for (i = NUM_WINDOW_RATIOS - 1; 0 <= i; i--) {
            if (windowRatios[i] < value)
                break;
        }
        if (i < 0)
            i = NUM_WINDOW_RATIOS - 1;
    }
    myconfig->dividerRatio = windowRatios[i];
}

/* Handle the Hardcopy preferences */
Boolean PrefsDisplayPreferenceEvent(ActionType action) {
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
        case LOAD:{
                UInt16 i;

                currentForm = FrmGetActiveForm();
                setControlValue(chkSmoothScroll, GET_FLAG_SMOOTH_SCROLL());
                setControlValue(chkEntireScreen, GET_FLAG_SCROLL_SCREEN());
                setControlValue(chkSwitchTitle, GET_FLAG_TITLE_SWITCHES());
                setControlValue(chkHiresTitle, GET_FLAG_HIRES_TITLE());
                setControlValue(chkBusyTitle, GET_FLAG_BUSY_TITLE());
                setControlValue(chkSmartQuote, GET_FLAG_SMART_QUOTE_SPACING());
                setControlValue(chkSplitHorizontally,
                    GET_FLAG_SPLIT_HORIZONTALLY());
                setControlValue(chkForceMaxDepth,
                    GET_FLAG_FORCE_MAXIMUM_DEPTH());
#ifdef OPT_ROTATE
                LstSetSelection(getObjectPtr(lstRotateType), myconfig->rotate);
                setPopUp(trgRotateType, lstRotateType);
#endif
                for (i = 0; i < NUM_WINDOW_RATIOS; i++) {
                    if (windowRatios[i] == myconfig->dividerRatio)
                        break;
                }
                if (i == NUM_WINDOW_RATIOS)
                    i = DEFAULT_RATIO_INDEX;
                LstSetSelection(getObjectPtr(lstRatio), i);
                setPopUp(trgRatio, lstRatio);
                handled = true;
                break;
            }
        case SAVE:
            currentForm = FrmGetActiveForm();
            SET_FLAG_SMOOTH_SCROLL(getControlValue(chkSmoothScroll));
            SET_FLAG_SCROLL_SCREEN(getControlValue(chkEntireScreen));
            SET_FLAG_TITLE_SWITCHES(getControlValue(chkSwitchTitle));
            SET_FLAG_HIRES_TITLE(getControlValue(chkHiresTitle));
            SET_FLAG_BUSY_TITLE(getControlValue(chkBusyTitle));
            SET_FLAG_SMART_QUOTE_SPACING(getControlValue(chkSmartQuote));
            SET_FLAG_SPLIT_HORIZONTALLY(getControlValue(chkSplitHorizontally));
            if (GET_BFLAG_FORCE_MAXIMUM_DEPTH() !=
                getControlValue(chkForceMaxDepth))
                prefsNeedRestart = true;
            SET_FLAG_FORCE_MAXIMUM_DEPTH(getControlValue(chkForceMaxDepth));
#ifdef OPT_ROTATE
            myconfig->rotate = LstGetSelection(getObjectPtr(lstRotateType));
#endif
            myconfig->dividerRatio =
                windowRatios[LstGetSelection(getObjectPtr(lstRatio))];
            handled = true;
            break;
        default:
            handled = false;
            break;
    }
    return handled;
}

/* Nominate the Hardcopy section to be shown first when the prefsform loads */
void PrefsDisplayShowFirst(void)
{
    showFirst = true;
}



/* Event handler for the Hardcopy preference */
Boolean PrefsDisplayPalmEvent(EventType * event /* pointer to an EventType structure */
    ) {
    Boolean handled;

    handled = false;

    switch (event->eType) {
        default:
            handled = false;
    }

    return handled;
}
