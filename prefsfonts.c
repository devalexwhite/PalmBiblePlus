/*
 *   $Id: prefsfonts.c,v 1.17 2008/12/27 01:22:58 rramirez Exp $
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
#include "prefsfonts.h"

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

static ColorBoxType bookColorBox;
static ColorBoxType descColorBox;
static ColorBoxType chapterColorBox;
static ColorBoxType verseColorBox;
static ColorBoxType textColorBox;
static ColorBoxType bookNColorBox;
static ColorBoxType descNColorBox;
static ColorBoxType chapterNColorBox;
static ColorBoxType verseNColorBox;
static ColorBoxType textNColorBox;
static ColorBoxType cmdRColorBox;
static ColorBoxType cmdGColorBox;
static ColorBoxType cmdBColorBox;
static ColorBoxType splitLineColorBox;
static ColorBoxType splitLineSelectedColorBox;
static ColorBoxPtr updateColorBox;

// Split CbxInitColorBox from CbxDrawColorBox, since switching sections doesn't require redraw.
static FRMPREF_SECTION void prefsfonts_RedrawColorBoxes(void)
{
    // This stuff has to be done somewhere when things are drawn initially
    CbxDrawColorBox(&bookColorBox);
    CbxDrawColorBox(&descColorBox);
    CbxDrawColorBox(&chapterColorBox);
    CbxDrawColorBox(&verseColorBox);
    CbxDrawColorBox(&textColorBox);
    CbxDrawColorBox(&bookNColorBox);
    CbxDrawColorBox(&descNColorBox);
    CbxDrawColorBox(&chapterNColorBox);
    CbxDrawColorBox(&verseNColorBox);
    CbxDrawColorBox(&textNColorBox);
    CbxDrawColorBox(&cmdRColorBox);
    CbxDrawColorBox(&cmdGColorBox);
    CbxDrawColorBox(&cmdBColorBox);
    CbxDrawColorBox(&splitLineColorBox);
    CbxDrawColorBox(&splitLineSelectedColorBox);
}

// Split CbxInitColorBox from CbxDrawColorBox, since switching sections doesn't require redraw.
static FRMPREF_SECTION void prefsfonts_EraseColorBoxes(void)
{
    // This stuff has to be done somewhere when things are drawn initially
    CbxEraseColorBox(&bookColorBox);
    CbxEraseColorBox(&descColorBox);
    CbxEraseColorBox(&chapterColorBox);
    CbxEraseColorBox(&verseColorBox);
    CbxEraseColorBox(&textColorBox);
    CbxEraseColorBox(&bookNColorBox);
    CbxEraseColorBox(&descNColorBox);
    CbxEraseColorBox(&chapterNColorBox);
    CbxEraseColorBox(&verseNColorBox);
    CbxEraseColorBox(&textNColorBox);
    CbxEraseColorBox(&cmdRColorBox);
    CbxEraseColorBox(&cmdGColorBox);
    CbxEraseColorBox(&cmdBColorBox);
    CbxEraseColorBox(&splitLineColorBox);
    CbxEraseColorBox(&splitLineSelectedColorBox);
}

// I guess this sets color boxes of a the popped up dialog.
static FRMPREF_SECTION Boolean frmPref_OnUpdate(EventPtr event) {
    switch (event->data.frmUpdate.updateCode) {
        case colorboxUpdateCode:
            CbxSetColorBox(updateColorBox, returnColorIndex);
            // The PickColor can fire an event of this type.

        case viewUpdateCode:
            FrmDrawForm(currentForm);
            prefsfonts_RedrawColorBoxes();
            return true;
        default:
            return false;
    }
}

// arpruss 04/25/04
static FRMPREF_SECTION void PickColor(void)
{
    returnColorIndex = updateColorBox->color;
    UIPickColor(&returnColorIndex, NULL, UIPickColorStartRGB, NULL, NULL);
	NightModeForceUpdate();
    FrmUpdateForm(frmPref, colorboxUpdateCode);
}


static FRMPREF_SECTION Boolean frmPref_OnPenUp(EventPtr event) {
    if (CbxReleaseColorBox(&bookColorBox, event)) {
        updateColorBox = &bookColorBox;
        PickColor();
    } else if (CbxReleaseColorBox(&descColorBox, event)) {
        updateColorBox = &descColorBox;
        PickColor();
    } else if (CbxReleaseColorBox(&chapterColorBox, event)) {
        updateColorBox = &chapterColorBox;
        PickColor();
    } else if (CbxReleaseColorBox(&verseColorBox, event)) {
        updateColorBox = &verseColorBox;
        PickColor();
    } else if (CbxReleaseColorBox(&textColorBox, event)) {
        updateColorBox = &textColorBox;
        PickColor();
    } else if (CbxReleaseColorBox(&bookNColorBox, event)) {
        updateColorBox = &bookNColorBox;
        PickColor();
    } else if (CbxReleaseColorBox(&descNColorBox, event)) {
        updateColorBox = &descNColorBox;
        PickColor();
    } else if (CbxReleaseColorBox(&chapterNColorBox, event)) {
        updateColorBox = &chapterNColorBox;
        PickColor();
    } else if (CbxReleaseColorBox(&verseNColorBox, event)) {
        updateColorBox = &verseNColorBox;
        PickColor();
    } else if (CbxReleaseColorBox(&textNColorBox, event)) {
        updateColorBox = &textNColorBox;
        PickColor();
    } else if (CbxReleaseColorBox(&cmdRColorBox, event)) {
        updateColorBox = &cmdRColorBox;
        PickColor();
    } else if (CbxReleaseColorBox(&cmdGColorBox, event)) {
        updateColorBox = &cmdGColorBox;
        PickColor();
    } else if (CbxReleaseColorBox(&cmdBColorBox, event)) {
        updateColorBox = &cmdBColorBox;
        PickColor();
    } else if (CbxReleaseColorBox(&splitLineColorBox, event)) {
        updateColorBox = &splitLineColorBox;
        PickColor();
    } else if (CbxReleaseColorBox(&splitLineSelectedColorBox, event)) {
        updateColorBox = &splitLineSelectedColorBox;
        PickColor();
    } else {
        return false;
    }

    return true;
}

static FRMPREF_SECTION Boolean frmPref_OnPenDown(EventPtr event) {
    UInt16 objIndex;

    objIndex = FrmGetControlGroupSelection(currentForm, 3);

    CbxReset();

    CbxHitColorBox(&bookColorBox, event);
    CbxHitColorBox(&descColorBox, event);
    CbxHitColorBox(&chapterColorBox, event);
    CbxHitColorBox(&verseColorBox, event);
    CbxHitColorBox(&textColorBox, event);
    CbxHitColorBox(&bookNColorBox, event);
    CbxHitColorBox(&descNColorBox, event);
    CbxHitColorBox(&chapterNColorBox, event);
    CbxHitColorBox(&verseNColorBox, event);
    CbxHitColorBox(&textNColorBox, event);
    CbxHitColorBox(&cmdRColorBox, event);
    CbxHitColorBox(&cmdGColorBox, event);
    CbxHitColorBox(&cmdBColorBox, event);
    CbxHitColorBox(&splitLineColorBox, event);
    CbxHitColorBox(&splitLineSelectedColorBox, event);
    if (CbxIsSet()) {
        return true;
    } else {
        return false;
    }
}

/* Handle the Hardcopy preferences */
Boolean PrefsFontsPreferenceEvent(ActionType action) {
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

        case LOAD:
            currentForm = FrmGetActiveForm();

			NightMode(RESTORE_DAY_COLORS);

            // The inits of color boxes
            CbxInitColorBox(&bookColorBox, ggtBook, bookColorIndex);
            CbxInitColorBox(&descColorBox, ggtDesc, descColorIndex);
            CbxInitColorBox(&chapterColorBox, ggtChapter, chapterColorIndex);
            CbxInitColorBox(&verseColorBox, ggtVerse, verseColorIndex);
            CbxInitColorBox(&textColorBox, ggtText, textColorIndex);

			NightModeForceUpdate();

            CbxInitColorBox(&bookNColorBox, ggtBookN, bookNColorIndex);
            CbxInitColorBox(&descNColorBox, ggtDescN, descNColorIndex);
            CbxInitColorBox(&chapterNColorBox, ggtChapterN, chapterColorIndex);
            CbxInitColorBox(&verseNColorBox, ggtVerseN, verseNColorIndex);
            CbxInitColorBox(&textNColorBox, ggtTextN, textNColorIndex);
            CbxInitColorBox(&cmdRColorBox, ggtColor10, cmdColorsIndex[COMMAND_INDEX_R]);
            CbxInitColorBox(&cmdGColorBox, ggtColor11, cmdColorsIndex[COMMAND_INDEX_G]);
            CbxInitColorBox(&cmdBColorBox, ggtColor12, cmdColorsIndex[COMMAND_INDEX_B]);
            CbxInitColorBox(&splitLineColorBox, ggtSplitLine,
                splitLineColorIndex);
            CbxInitColorBox(&splitLineSelectedColorBox, ggtSplitLineSelected,
                splitLineSelectedColorIndex);

            // Initialize other controls
            setControlValue(chkBoldBook, boldBook);
            setControlValue(chkBoldChapter, boldChapter);
            setControlValue(chkBoldDesc, boldDesc);
            setControlValue(chkBoldVerse, boldVerse);
            setControlValue(chkBoldText, boldText);
            //setControlValue(chkSmallFont, useSmallFont);
            setControlValue(chkVBold, useVBold);

            FrmSetControlGroupSelection(currentForm, 4, pbtFontNormal);
            if (GET_FLAG_LARGE_FONT())
                FrmSetControlGroupSelection(currentForm, 4, pbtFontLarge);
            if (GET_FLAG_TINY_FONT())
                FrmSetControlGroupSelection(currentForm, 4, pbtFontTiny);
            handled = true;
            break;

        case DISPLAY:
            // Redraw the color boxes everytime the font section is reselected.
            prefsfonts_RedrawColorBoxes();
            handled = true;
            break;

            // The prefsfonts has a CLEAR event as there is cruft remaining from drawing
            // rectangles around the color boxes. Those rectangles need to be manually
            // erased, as they won't hide when the rest of the color gadget is hidden.
        case CLEAR:
            // Using handled=false, not true, so that will fall through to parent
            // event handler and do the rest of the usual clear stuff, like hiding the
            // normal controls.
            prefsfonts_EraseColorBoxes();
            frmPref_EraseBox();
            handled = false;
            break;

        case SAVE:
            currentForm = FrmGetActiveForm();
            // Colors
            bookColorIndex = bookColorBox.color;
            descColorIndex = descColorBox.color;
            chapterColorIndex = chapterColorBox.color;
            verseColorIndex = verseColorBox.color;
            textColorIndex = textColorBox.color;

			NightMode(UPDATE_DAY_COLORS);
			NightMode(UPDATE_NIGHT_MODE);

            bookNColorIndex = bookNColorBox.color;
            descNColorIndex = descNColorBox.color;
            chapterNColorIndex = chapterNColorBox.color;
            verseNColorIndex = verseNColorBox.color;
            textNColorIndex = textNColorBox.color;

			cmdColorsIndex[COMMAND_INDEX_R] = cmdRColorBox.color;
            cmdColorsIndex[COMMAND_INDEX_G] = cmdGColorBox.color;
            cmdColorsIndex[COMMAND_INDEX_B] = cmdBColorBox.color;
            splitLineColorIndex = splitLineColorBox.color;
            splitLineSelectedColorIndex = splitLineSelectedColorBox.color;
            // Bolding
            boldBook = getControlValue(chkBoldBook);
            boldChapter = getControlValue(chkBoldChapter);
            boldDesc = getControlValue(chkBoldDesc);
            boldVerse = getControlValue(chkBoldVerse);
            boldText = getControlValue(chkBoldText);
            // Font size selector
            objIndex = FrmGetControlGroupSelection(currentForm, 4);
            DEACTIVATE_FLAG_LARGE_FONT();
            DEACTIVATE_FLAG_TINY_FONT();
            switch (FrmGetObjectId(currentForm, objIndex)) {
                case pbtFontLarge:
                    ACTIVATE_FLAG_LARGE_FONT();
                    break;
                case pbtFontNormal:
                    break;
                case pbtFontTiny:
                    ACTIVATE_FLAG_TINY_FONT();
                    break;
            }
            // Virtual bold
            useVBold = getControlValue(chkVBold);
            handled = true;
            break;

        default:
            handled = false;
            break;
    }
    return handled;
}

/* Nominate the Hardcopy section to be shown first when the prefsform loads */
void PrefsFontsShowFirst(void)
{
    showFirst = true;
}

/* Event handler for the Hardcopy preference */
Boolean PrefsFontsPalmEvent(EventType * event   /* pointer to an EventType structure */
    ) {
    Boolean handled;

    handled = false;

    switch (event->eType) {
        case penUpEvent:
            handled = frmPref_OnPenUp(event);
            break;
        case penDownEvent:
            handled = frmPref_OnPenDown(event);
            break;
        case frmUpdateEvent:
            handled = frmPref_OnUpdate(event);
            break;
        default:
            handled = false;
    }

    return handled;
}
