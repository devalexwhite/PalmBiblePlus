/*
 *   $Id: prefslayout.c,v 1.6 2005/08/16 12:35:40 arpruss Exp $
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
#include "prefslayout.h"

/***********************************************************************
 *
 *      Private variables
 *
 ***********************************************************************/
static Boolean showFirst = false;

/* Handle the Hardcopy preferences */
Boolean PrefsLayoutPreferenceEvent(ActionType action) {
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
            // Line spacing
            switch (lineSpace) {
                case minLineSpace:
                    FrmSetControlGroupSelection(currentForm, 1, pbtLineLow);
                    break;
                case midLineSpace:
                    FrmSetControlGroupSelection(currentForm, 1, pbtLineMid);
                    break;
                case highLineSpace:
                    FrmSetControlGroupSelection(currentForm, 1, pbtLineHigh);
            }
            // Word spacing
            switch (wordSpace) {
                case 0:
                    FrmSetControlGroupSelection(currentForm, 2, pbtWordLow);
                    break;
                case 1:
                    FrmSetControlGroupSelection(currentForm, 2, pbtWordMid);
                    break;
                case 2:
                    FrmSetControlGroupSelection(currentForm, 2, pbtWordHigh);
            }
            // Blank lines
            setControlValue(chkNoBlankNormal, noBlankNormal);
            setControlValue(chkNoBlankDual, noBlankDual);
            // Make verse numbers equal width
            setControlValue(chkEquiwdVsNum, GET_FLAG_EQUIWD_VSNUM());
            // Justification
            setControlValue(chkJustify, GET_FLAG_JUSTIFY());
            // Minmize space after numbers
            setControlValue(chkMinimizeAfterNum,
                GET_FLAG_MINIMIZE_SPACE_AFTER_NUMBERS());
            // Footnotes
            FrmSetControlGroupSelection(currentForm, 5, pbtStdFootnotes);
            if (GET_FLAG_ALT_FOOTNOTES())
                FrmSetControlGroupSelection(currentForm, 5, pbtAltFootnotes);
            if (GET_FLAG_NO_FOOTNOTES())
                FrmSetControlGroupSelection(currentForm, 5, pbtNoFootnotes);
            handled = true;
            break;

        case SAVE:
            currentForm = FrmGetActiveForm();
            // Line spacing
            objIndex = FrmGetControlGroupSelection(currentForm, 1);
            switch (FrmGetObjectId(currentForm, objIndex)) {
                case pbtLineLow:
                    lineSpace = minLineSpace;
                    break;
                case pbtLineMid:
                    lineSpace = midLineSpace;
                    break;
                case pbtLineHigh:
                    lineSpace = highLineSpace;
                    break;
            }
            // Word spacing
            objIndex = FrmGetControlGroupSelection(currentForm, 2);
            switch (FrmGetObjectId(currentForm, objIndex)) {
                case pbtWordLow:
                    wordSpace = 0;
                    break;
                case pbtWordMid:
                    wordSpace = 1;
                    break;
                case pbtWordHigh:
                    wordSpace = 2;
                    break;
            }
            // Blank lines
            noBlankNormal = getControlValue(chkNoBlankNormal);
            noBlankDual = getControlValue(chkNoBlankDual);
            // Make verse numbers equal width
            SET_FLAG_EQUIWD_VSNUM(getControlValue(chkEquiwdVsNum));
            // Justification
            SET_FLAG_JUSTIFY(getControlValue(chkJustify));
            SET_FLAG_MINIMIZE_SPACE_AFTER_NUMBERS(getControlValue
                (chkMinimizeAfterNum));
            // Footnotes
            objIndex = FrmGetControlGroupSelection(currentForm, 5);
            DEACTIVATE_FLAG_ALT_FOOTNOTES();
            DEACTIVATE_FLAG_NO_FOOTNOTES();
            switch (FrmGetObjectId(currentForm, objIndex)) {
                case pbtNoFootnotes:
                    ACTIVATE_FLAG_NO_FOOTNOTES();
                    break;
                case pbtAltFootnotes:
                    ACTIVATE_FLAG_ALT_FOOTNOTES();
                    break;
                case pbtStdFootnotes:
                    break;
            }
            handled = true;
            break;
        default:
            handled = false;
            break;
    }
    return handled;
}



/* Nominate the Hardcopy section to be shown first when the prefsform loads */
void PrefsLayoutShowFirst(void)
{
    showFirst = true;
}



/* Event handler for the Hardcopy preference */
Boolean PrefsLayoutPalmEvent(EventType * event  /* pointer to an EventType structure */
    ) {
    Boolean handled;

    handled = false;

    switch (event->eType) {
        default:
            handled = false;
    }

    return handled;
}
